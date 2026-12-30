# Small functions and assert

In June 1949, a small group of people met in Cambridge to talk about the new computers. One of them was Alan Turing. He asked a question that every programmer knows: *how can one check a large program, in the sense of making sure that it is right?*

His answer, in short: do not check it as a whole. Let the programmer write down, at certain places, what has to be true there. Then a person can check each of these statements one by one. If each one is right, the whole program is right.

You know half of this idea already, from [the chapter on loop invariants](03-08-loops-you-can-trust.md). This chapter gives you the other half: the program checks such statements by itself, while it runs. (So it checks them only for the values that really occur. That is less than a proof, but it finds many mistakes.) And it shows you how to cut a problem into pieces that are small enough to be checked.

::: goals
- Divide a problem into functions, beginning at the top
- Write functions that can be tested, and test them
- Let `assert` stop a program as soon as something is wrong
- Know what `assert` is not for
:::

## From the top down [Core]

Here is a task: *read a date, and print which day of the year it is.* The 1st of February is day 32.

Where do you begin? Do not begin with the details. Begin with `main`, and write it as if you already had all the functions you wish for:

```c
/* read day, month and year */

if (!is_valid_date(day, month, year)) {
    printf("There is no such date.\n");
    return 1;
}
printf("day %d of the year\n", day_of_year(day, month, year));
```

Now two smaller problems are left: `is_valid_date` and `day_of_year`. Each of them can be treated in the same way. To check a date, you must know how long the month is. To count the days, you must add up the lengths of all the months before. Both need the same helper, `days_in_month`. And that one needs to know whether the year is a leap year.

```flow tree alt="main uses is_valid_date and day_of_year. Both use days_in_month, and that uses is_leap."
`main` -> `is_valid_date`: is there such a date -> `days_in_month`: how long is the month -> `is_leap`: is it a leap year
`main` -> `day_of_year`: count the days -> `days_in_month`: how long is the month
```

A line that goes to the right or down means "uses".

`is_leap` is so simple that you can write it down at once. Then you go back up, step by step. This way of working is called **top-down design**: divide a problem into smaller ones, until each of them is easy.

A year is a leap year if it can be divided by 4. The full hundreds are an exception: 1900 was not a leap year. And they have an exception, too: if the year can be divided by 400, it is one, such as 2000.

Here is the finished program:

```c file=day-of-year.c input="1 3 2024\n"
#include <stdbool.h>
#include <stdio.h>

bool is_leap(int year)
{
    return (year % 4 == 0 && year % 100 != 0) || year % 400 == 0;
}

int days_in_month(int month, int year)
{
    switch (month) {
    case 2:
        return is_leap(year) ? 29 : 28;
    case 4:
    case 6:
    case 9:
    case 11:
        return 30;
    default:
        return 31;
    }
}

bool is_valid_date(int day, int month, int year)
{
    if (year < 1 || month < 1 || month > 12) {
        return false;
    }
    return day >= 1 && day <= days_in_month(month, year);
}

int day_of_year(int day, int month, int year)
{
    int total = day;

    for (int m = 1; m < month; m++) {
        total += days_in_month(m, year);
    }
    return total;
}

int main(void)
{
    int day = 0;
    int month = 0;
    int year = 0;

    printf("Day, month, year: ");
    if (scanf("%d %d %d", &day, &month, &year) != 3 || !is_valid_date(day, month, year)) {
        printf("There is no such date.\n");
        return 1;
    }
    printf("day %d of the year\n", day_of_year(day, month, year));
    return 0;
}
```

```output for=day-of-year.c
Day, month, year: 1 3 2024
day 61 of the year
```

Look at each function on its own. None is longer than 15 lines, each has one job, and you can say in one sentence what it does. Four of the five functions do not print and do not read. They only get values and hand back a value. This is no accident, as you will see in a moment.

::: mental-model A kitchen with several cooks
In [the kitchen from Part 1](01-04-how-computers-run-programs.md), one cook followed one recipe. In a large kitchen, the chef says "I need a sauce", and somebody makes it. The chef does not say how. If the sauce tastes wrong, everybody knows whose pot to look into.

**Where this breaks down:** cooks talk to each other while they work. Functions cannot. They have only what they were given at the beginning.
:::

## Functions that can be tested [Core]

How do you test `day_of_year`? You could start the program, type a date, and compare. For one date, that is fine. For twenty dates, after every change, nobody will do it.

But `day_of_year` is a function that only depends on its arguments. So the *program* can call it with values for which you know the answer. The same is true for `is_leap`, and we begin with that one, because it is the shortest. For such tests, there is `assert`:

```c file=test.c
#include <assert.h>
#include <stdbool.h>
#include <stdio.h>

bool is_leap(int year)
{
    return (year % 4 == 0 && year % 100 != 0) || year % 400 == 0;
}

void test_is_leap(void)
{
    assert(is_leap(2024));
    assert(!is_leap(2023));
    assert(!is_leap(1900));
    assert(is_leap(2000));
}

int main(void)
{
    test_is_leap();
    printf("All tests passed.\n");
    return 0;
}
```

```output for=test.c
All tests passed.
```

`assert` comes from the header `assert.h`. "To assert" means "to state firmly". You give it a condition that *has to be true*:

- If it is true, nothing happens. The program goes on.
- If it is false, the program prints where it happened and **stops at once**.

Here is what that looks like. In this program, somebody has made a mistake in the rule for leap years, and the tests are the same:

```c file=test-fails.c broken exit=SIGABRT
#include <assert.h>
#include <stdbool.h>
#include <stdio.h>

bool is_leap(int year)
{
    return year % 4 == 0;
}

void test_is_leap(void)
{
    assert(is_leap(2024));
    assert(!is_leap(2023));
    assert(!is_leap(1900));
    assert(is_leap(2000));
}

int main(void)
{
    test_is_leap();
    printf("All tests passed.\n");
    return 0;
}
```

```output for=test-fails.c match="Assertion"
prog: test-fails.c:14: test_is_leap: Assertion `!is_leap(1900)' failed.
```

At the beginning stands the name of the program. Here it is `prog`. On your computer, it is the name that you gave after `-o`. After it, the message contains everything you need: the file, the line, the function, and the condition that was false. (In a terminal, the word `Aborted` follows. It means that the program was stopped in the middle.) The year 1900 has revealed the mistake.

A function whose name begins with `test_` and that contains such statements is called a **test**, or more exactly a *unit test*, because it tests one unit on its own. "Unit" is another word for such a piece.

In a real program, the tests stand in the same file as the functions, and `main` calls them at the very beginning. So for the date program, you would add `test_is_leap` and, for example, a function `test_day_of_year` with the line `assert(day_of_year(1, 3, 2024) == 61);`. Then the tests run at each start. That takes less than a second, and it also finds mistakes in places where you thought you had changed nothing.

### Which functions can be tested so easily?

| | Easy to test | Hard to test |
|---|---|---|
| gets its values | through parameters | with `scanf`, or from global variables |
| gives its result | with `return` | with `printf` |

So the rule from [the first chapter of this part](04-01-writing-functions.md) has one more reason. **Keep the calculating apart from the reading and printing.** Let a few functions, often only `main`, talk to the user, and let all the others calculate.

```quiz
Q: Which of these functions can you test best with `assert`?
- [ ] `void print_average(void)`, which reads three numbers and prints their average :: You would have to type the numbers and read the result yourself.
- [ ] `int main(void)` :: `main` is where everything comes together. Test the parts before.
- [x] `double average(int total, int count)` :: Yes. You call it with values and compare the result.
why: Values in, result out: such a function can be checked by the program itself.
```

## Checking your own assumptions [Core]

`assert` is useful not only in tests. Look at `days_in_month` once more. What does it hand back for month 13? 31, because of `default`. That is nonsense, but it looks like a normal answer, and the caller goes on calculating with it. The mistake will show itself much later, in a completely different place.

The function *assumes* that the month is between 1 and 12. You can write this assumption down. (Here, `days_in_month` is written with `if` in place of `switch`. It does the same.)

```c file=precondition.c broken exit=SIGABRT
#include <assert.h>
#include <stdbool.h>
#include <stdio.h>

bool is_leap(int year)
{
    return (year % 4 == 0 && year % 100 != 0) || year % 400 == 0;
}

int days_in_month(int month, int year)
{
    assert(month >= 1 && month <= 12);

    if (month == 2) {
        return is_leap(year) ? 29 : 28;
    }
    if (month == 4 || month == 6 || month == 9 || month == 11) {
        return 30;
    }
    return 31;
}

int main(void)
{
    int total = 0;

    for (int month = 0; month <= 12; month++) {
        total += days_in_month(month, 2023);
    }
    printf("%d days\n", total);
    return 0;
}
```

```output for=precondition.c match="Assertion"
prog: precondition.c:12: days_in_month: Assertion `month >= 1 && month <= 12' failed.
```

The loop in `main` begins at 0, where it should begin at 1. Without the `assert`, the program would print 396 days, and you would have to search. With it, the program stops in the very moment in which something impossible happens.

A condition that has to be true when a function begins is called a **precondition**. A statement about the result, "what I hand back is between 28 and 31", is a *postcondition*. Turing's idea was to write down exactly such statements.

`assert` is also better than a comment. If a comment says "the month is from 1 to 12", and one day that is no longer true, nobody notices. With `assert(month >= 1 && month <= 12);`, the program itself tells you.

### What assert is not for

A wrong month typed by a *user* is something quite different. Users type wrong things every day. That is normal, and the program must react to it politely, with a message. Then it asks again, or it ends in an orderly way, as our date program does. It must not crash.

| Situation | Whose mistake? | What to do |
|---|---|---|
| the user types 13 | nobody's, it is normal | `if`, a message, ask again |
| a file does not exist | nobody's, it happens | `if`, a message |
| my own loop calls the function with 0 | mine, the programmer's | `assert` |

**`assert` is for mistakes in the program, never for mistakes in the input.** If an `assert` fails, somebody has to change the source code.

There is also a technical reason. All `assert`s can be switched off, with the option `-DNDEBUG`. Then they disappear from the program completely. So never write anything into an `assert` that the program needs:

```c file=side-effect.c broken
#include <assert.h>
#include <stdio.h>

int main(void)
{
    int number = 0;

    assert(++number == 1);
    printf("%d\n", number);
    return 0;
}
```

```output for=side-effect.c
1
```

```console
$ gcc -std=c17 -Wall -Wextra -Wpedantic -DNDEBUG side-effect.c -o side-effect
$ ./side-effect
0
```

Without its `assert`s, the program calculates something else. In the same way, a `scanf` in an `assert` would no longer read anything.

::: fun-fact More than seventy years old
At that meeting in 1949, Turing gave a talk about his idea. It was printed on only three pages, and it was full of typing errors, so that hardly anybody took notice of it. Eighteen years later, in 1967, Robert Floyd had the same idea independently and worked it out, and Tony Hoare made a complete method of it soon after. Only in the 1980s was Turing's text discovered again, and people were surprised how much was already in it.

Turing compared it with adding up long numbers on paper. If somebody writes down only the final sum, the whole must be checked at once. If they also write down the small numbers that they carry over to the next column, each column can be checked on its own.
:::

::: in-firmware What should a device do?
On your PC, a failed `assert` prints a message and ends the program. A pacemaker cannot do that, and it has no screen either. In firmware, programmers write their own form of `assert`: it stores the file and the line in a safe place, brings the device into a safe state, for example "motor off", and then restarts it. At the next service, somebody reads out the place. The conditions stay in the finished product, because a mistake that is noticed is better than one that goes on.
:::

## Mistakes everyone makes [Core]

::: mistake Testing only what works
```c file=weak-test.c broken
#include <assert.h>
#include <stdio.h>

/* Hands back the largest of three numbers. */
int largest(int a, int b, int c)
{
    if (a > b && a > c) {
        return a;
    }
    if (b > a && b > c) {
        return b;
    }
    return c;
}

int main(void)
{
    assert(largest(9, 2, 3) == 9);
    assert(largest(1, 8, 3) == 8);
    assert(largest(1, 2, 7) == 7);
    printf("All tests passed.\n");
    printf("%d\n", largest(5, 5, 1));
    return 0;
}
```

```output for=weak-test.c
All tests passed.
1
```

**What you see:** all tests pass, and the largest of 5, 5 and 1 is 1.

**Why:** the tests contain only different numbers. For equal ones, neither `a > b` nor `b > a` is true, and so `c` is left over.

**Fixed:** `>=` in place of `>`, and one more test: `assert(largest(5, 5, 1) == 5);`

**How to avoid it:** write tests for the limits: equal values, zero, negative values, the first and the last. When you find a mistake, first write the test that shows it, and *then* repair it. Then it can never come back unnoticed.
:::

::: mistake assert for the input
```c
if (scanf("%d", &month) == 1) {
    assert(month >= 1 && month <= 12);    /* wrong: the user may type 13 */
}
```

**What the user sees:** `Assertion ... failed. Aborted`. Nobody understands that. And with `-DNDEBUG`, the check is gone completely.

**Fixed:** `if (month < 1 || month > 12) { printf("Please type a number from 1 to 12.\n"); ... }`

**How to avoid it:** ask who can make the condition false. If it is a person at the keyboard, use `if`.
:::

Some shorter ones:

- **`assert(x = 5)`.** One `=` here stores 5 in `x`. The value of the whole is 5, and everything except 0 counts as true, so this `assert` never fails. In an `if`, GCC warns you about this, but not in an `assert`. So look twice.
- **Several unrelated conditions in one `assert`.** If `assert(width > 0 && height > 0)` fails, you do not know which one it was. Write two. (For the two limits of *one* variable, as with the month, one is fine.)
- **Comparing a `double` with `==`.** Suppose that `average(1, 3)` divides a total of 1 by a count of 3. Then `assert(average(1, 3) == 0.333)` will fail, because the result has many more digits. Test whether the result lies in a small range around the right one: `assert(a > 0.333 && a < 0.334)`.
- **Functions that are too small.** `int add_one(int n)` helps nobody. A function is useful if its name is easier to understand than its body.

::: wondering
**Do I leave the `assert`s in the finished program?** Opinions differ. They cost very little time, and many people leave them in. For programs in which every nanosecond counts, they are switched off with `-DNDEBUG`.

**How many tests are enough?** There is no number. Test each way through the function, and each limit. If you would be surprised by a mistake in a certain case, write a test for it.

**Is there something better than `assert` for tests?** Yes. An `assert` stops at the first failure, and you do not see the others. In [Part 12](12-05-unit-testing.md), you will build a small tool that runs all tests and counts. For now, `assert` is exactly right.
:::

::: tip Write the test first
Before you write the body of a function, write two or three `assert`s for it. Then you know what the function has to do, and you notice at once when it is ready.
:::

## __func__, the name of the function [Deeper]

In the message of `assert`, you saw the name of the function. You can use it yourself. In each function, there is a ready-made text called `__func__`:

```c file=func.c
#include <stdio.h>

int area(int width, int height)
{
    printf("[%s] width %d, height %d\n", __func__, width, height);
    return width * height;
}

int main(void)
{
    printf("[%s] %d\n", __func__, area(3, 4));
    return 0;
}
```

```output for=func.c
[area] width 3, height 4
[main] 12
```

The function `area` has to run first, because its result is needed for the `printf` in `main`. That is why its line comes first.

This is handy when you are searching for a mistake and want to see which functions are called, and with what. If you copy the line into another function, it prints the name of that function by itself.

There are also `__FILE__` and `__LINE__`, the name of the file and the number of the line. `assert` uses all three.

## _Noreturn, a function that never comes back [Expert]

Some functions never return to their caller, because they end the program. The library function `exit` is one: `exit(1);` ends the program with the status 1, from any function, not only from `main`. It needs the header `stdlib.h`.

If you write such a function yourself, you can tell the compiler with the word `_Noreturn`:

```c file=noreturn.c exit=1
#include <stdio.h>
#include <stdlib.h>

_Noreturn void fail(int code)
{
    printf("Error %d. The program ends.\n", code);
    exit(1);
}

int divide(int a, int b)
{
    if (b != 0) {
        return a / b;
    }
    fail(7);
}

int main(void)
{
    printf("%d\n", divide(8, 2));
    printf("%d\n", divide(8, 0));
    return 0;
}
```

```output for=noreturn.c
4
Error 7. The program ends.
```

Without `_Noreturn`, GCC would warn that `divide` can reach its end without a `return`. With it, GCC knows that this never happens. If such a function does come back after all, the behaviour is undefined. The header `stdnoreturn.h` offers the nicer spelling `noreturn`. In C23, there is a new spelling for it, `[[noreturn]]`. The old word `_Noreturn` still works there, but it should not be used in new programs.

`assert(condition)` is not a function, by the way, but a *macro*: at the beginning of compiling, it is replaced by a piece of code. That is why it can show the text of your condition. You will write macros yourself in [Part 9](09-10-macros.md).

## Exercises [Core]

Save your answers in `my-work/04-04/`, and check them from there with
`python3 ../../tools/try.py 04-04 1`.

::: exercise 1 Predict, then change
Which of the `assert`s in this program would fail if it were *not* a comment? Decide for each one before you try it.

```c file=ex1-start.c
#include <assert.h>
#include <stdio.h>

int middle(int a, int b)
{
    return (a + b) / 2;
}

int main(void)
{
    assert(middle(2, 6) == 4);
    /* assert(middle(3, 8) == 5.5); */
    assert(middle(3, 6) == 4);
    /* assert(middle(-3, 0) == -2); */
    assert(middle(5, 5) == 5);
    printf("ok\n");
    return 0;
}
```

```output for=ex1-start.c predict
ok
```

Save it as `ex1.c`. Remove the `/*` and `*/` around the two `assert`s, so that they are active, and correct the *expected values*, so that they describe what the function really does. Then the program prints `ok` again. (`middle` stays as it is.)

::: hint
Both numbers are `int`. What happens to the half?
:::

::: hint
-3 / 2 is -1.5. A division of whole numbers cuts [towards zero](02-04-arithmetic.md).
:::

::: solution
```c file=ex1.c
#include <assert.h>
#include <stdio.h>

int middle(int a, int b)
{
    return (a + b) / 2;
}

int main(void)
{
    assert(middle(2, 6) == 4);
    assert(middle(3, 8) == 5);
    assert(middle(3, 6) == 4);
    assert(middle(-3, 0) == -1);
    assert(middle(5, 5) == 5);
    printf("ok\n");
    return 0;
}
```

```output for=ex1.c
ok
```

Whether the function *should* do this is another question. A test shows you what it does, and then you can decide.
:::
:::

::: exercise 2 Complete the function
The tests are there, but the function is not finished. `grade` hands back a letter: `'A'` for 90 points or more, `'B'` for 70 to 89, `'C'` for 50 to 69, and `'F'` for less than 50. Points below 0 or above 100 must not occur. That is a precondition, so check it with `assert`. Save the program as `ex2.c`.

```c file=ex2-starter.c starter
#include <assert.h>
#include <stdio.h>

char grade(int points)
{
    return 'F';
}

int main(void)
{
    assert(grade(100) == 'A');
    assert(grade(90) == 'A');
    assert(grade(89) == 'B');
    assert(grade(70) == 'B');
    assert(grade(69) == 'C');
    assert(grade(50) == 'C');
    assert(grade(49) == 'F');
    assert(grade(0) == 'F');
    printf("All tests passed.\n");
    return 0;
}
```

::: hint
Look at the numbers in the tests. Why did somebody choose exactly these?
:::

::: hint
A chain of `if`s with a `return` in each is enough. Begin with the highest limit.
:::

::: solution
```c file=ex2.c
#include <assert.h>
#include <stdio.h>

char grade(int points)
{
    assert(points >= 0);
    assert(points <= 100);

    if (points >= 90) {
        return 'A';
    }
    if (points >= 70) {
        return 'B';
    }
    if (points >= 50) {
        return 'C';
    }
    return 'F';
}

int main(void)
{
    assert(grade(100) == 'A');
    assert(grade(90) == 'A');
    assert(grade(89) == 'B');
    assert(grade(70) == 'B');
    assert(grade(69) == 'C');
    assert(grade(50) == 'C');
    assert(grade(49) == 'F');
    assert(grade(0) == 'F');
    printf("All tests passed.\n");
    return 0;
}
```

```output for=ex2.c
All tests passed.
```

The tests take the values on both sides of each limit.
:::
:::

::: exercise 3 Repair the function, not the tests
The tests in this program are correct, but one of them fails, and after your repair, perhaps another one. `count_digits` has two mistakes. Save it as `ex3.c`, and do not change `main`.

```c file=ex3-starter.c starter
#include <assert.h>
#include <stdio.h>

/* Hands back how many digits a number has. The sign does not count. */
int count_digits(int number)
{
    int digits = 0;

    while (number > 0) {
        number /= 10;
        digits++;
    }
    return digits;
}

int main(void)
{
    assert(count_digits(7) == 1);
    assert(count_digits(10) == 2);
    assert(count_digits(2047) == 4);
    assert(count_digits(0) == 1);
    assert(count_digits(-305) == 3);
    printf("All tests passed.\n");
    return 0;
}
```

::: hint
The message tells you which test fails. How often does the loop run for 0?
:::

::: hint
Which kind of loop runs at least once? And which value has a negative number at the end, when all its digits are gone?
:::

::: solution
```c file=ex3.c
#include <assert.h>
#include <stdio.h>

/* Hands back how many digits a number has. The sign does not count. */
int count_digits(int number)
{
    int digits = 0;

    do {
        number /= 10;
        digits++;
    } while (number != 0);
    return digits;
}

int main(void)
{
    assert(count_digits(7) == 1);
    assert(count_digits(10) == 2);
    assert(count_digits(2047) == 4);
    assert(count_digits(0) == 1);
    assert(count_digits(-305) == 3);
    printf("All tests passed.\n");
    return 0;
}
```

```output for=ex3.c
All tests passed.
```
:::
:::

::: exercise 4 From an empty file
Write a program `ex4.c` with a function `int clamp(int value, int low, int high)`. It hands back `value` if it is between `low` and `high`. If it is too small, it hands back `low`, and if it is too large, `high`. The function has one precondition: `low` must not be larger than `high`.

Write at least six tests in a function of its own, `test_clamp`. After the tests, `main` prints `All tests passed.`, and then the results for the values 3, 21 and 40 with the limits 5 and 30, on one line: `5 21 30`.

::: hint
Which six cases are interesting? Below, inside, above, exactly at both limits, and what if both limits are equal?
:::

::: hint
Begin with the tests. The function itself needs only a few lines.
:::

::: solution
```c file=ex4.c
#include <assert.h>
#include <stdio.h>

int clamp(int value, int low, int high)
{
    assert(low <= high);

    if (value < low) {
        return low;
    }
    if (value > high) {
        return high;
    }
    return value;
}

void test_clamp(void)
{
    assert(clamp(3, 5, 30) == 5);
    assert(clamp(21, 5, 30) == 21);
    assert(clamp(40, 5, 30) == 30);
    assert(clamp(5, 5, 30) == 5);
    assert(clamp(30, 5, 30) == 30);
    assert(clamp(-7, -10, -5) == -7);
    assert(clamp(99, 8, 8) == 8);
}

int main(void)
{
    test_clamp();
    printf("All tests passed.\n");
    printf("%d %d %d\n", clamp(3, 5, 30), clamp(21, 5, 30), clamp(40, 5, 30));
    return 0;
}
```

```output for=ex4.c
All tests passed.
5 21 30
```
:::
:::

::: challenge 5 The day of the week
On which day of the week was a certain date? Divide this problem from the top down, and write a program that reads a date and prints a number from 1 (Monday) to 7 (Sunday). One fact is enough to begin with: **1 January 2001 was a Monday.**

```
Day, month, year: 20 7 2024
weekday 6
```

- `days_since_2001(day, month, year)` hands back how many days have passed since 1 January 2001. For that day itself, it is 0.
- `weekday(day, month, year)` makes a number from 1 to 7 of it.
- You may take `is_leap`, `days_in_month`, `is_valid_date` and `day_of_year` from this chapter.

Dates before 2001 and wrong dates give `Not possible.` and the exit status 1. Before `main` asks for the date, it runs a few tests with dates whose weekday you know. (Look at a calendar.)

::: hint
For all full years since 2001, add 365 or 366. Then add the day of the year, minus 1.
:::

::: hint
After 7 days, the weekday is the same again. So the rest of a division by 7 is what you need. Rest 0 is a Monday, number 1.
:::

::: solution
```c file=ex5.c input="20 7 2024\n"
#include <assert.h>
#include <stdbool.h>
#include <stdio.h>

bool is_leap(int year)
{
    return (year % 4 == 0 && year % 100 != 0) || year % 400 == 0;
}

int days_in_month(int month, int year)
{
    assert(month >= 1 && month <= 12);

    if (month == 2) {
        return is_leap(year) ? 29 : 28;
    }
    if (month == 4 || month == 6 || month == 9 || month == 11) {
        return 30;
    }
    return 31;
}

bool is_valid_date(int day, int month, int year)
{
    if (month < 1 || month > 12) {
        return false;
    }
    return day >= 1 && day <= days_in_month(month, year);
}

int day_of_year(int day, int month, int year)
{
    int total = day;

    for (int m = 1; m < month; m++) {
        total += days_in_month(m, year);
    }
    return total;
}

int days_since_2001(int day, int month, int year)
{
    int days = 0;

    assert(year >= 2001);
    for (int y = 2001; y < year; y++) {
        days += is_leap(y) ? 366 : 365;
    }
    return days + day_of_year(day, month, year) - 1;
}

int weekday(int day, int month, int year)
{
    return days_since_2001(day, month, year) % 7 + 1;
}

void test_weekday(void)
{
    assert(days_since_2001(1, 1, 2001) == 0);
    assert(days_since_2001(1, 1, 2002) == 365);
    assert(weekday(1, 1, 2001) == 1);
    assert(weekday(7, 1, 2001) == 7);
    assert(weekday(29, 2, 2024) == 4);
    assert(weekday(31, 12, 2026) == 4);
}

int main(void)
{
    int day = 0;
    int month = 0;
    int year = 0;

    test_weekday();

    printf("Day, month, year: ");
    if (scanf("%d %d %d", &day, &month, &year) != 3 || year < 2001 || year > 9999
        || !is_valid_date(day, month, year)) {
        printf("Not possible.\n");
        return 1;
    }
    printf("weekday %d\n", weekday(day, month, year));
    return 0;
}
```

```output for=ex5.c
Day, month, year: 20 7 2024
weekday 6
```

```output for=ex5.c input="1 1 2001\n"
Day, month, year: 1 1 2001
weekday 1
```

```output for=ex5.c input="29 2 2023\n" exit=1
Day, month, year: 29 2 2023
Not possible.
```

The user's mistakes are caught with `if`, and the programmer's with `assert`.
:::
:::

## Quiz [Core]

```quiz
Q: What does `assert(n > 0);` do if `n` is 5?
- [x] Nothing. The program goes on :: Yes.
- [ ] It prints `n > 0` :: It prints something only if the condition is false.
- [ ] It sets `n` to a value above 0 :: It only checks. It changes nothing.
why: As long as everything is right, `assert` is silent.

Q: The user types a letter where a number is expected. What do you use?
- [ ] `assert` :: Then the program would stop with a message for programmers.
- [ ] Nothing. The user should read the question :: Every program must expect wrong input.
- [x] `if`, with a message for the user :: Yes. Wrong input is normal, not a mistake in the program.
why: `assert` finds *your* mistakes. Users are allowed to make theirs.

Q: Why should you keep calculating apart from printing?
- [ ] `printf` is slow :: It is, compared with a calculation, but that is not the reason.
- [x] A function that hands back its result can be tested by the program, and used in more places :: Yes.
- [ ] C does not allow both in one function :: It allows it. It is only unwise.
why: Values in, result out. The caller decides what happens with it.

Q: A test fails after you have changed something. What does that tell you?
- [ ] The test is out of date, and you should delete it :: Perhaps the test is wrong, but find out first.
- [x] Your change has broken something, or the test expects something wrong :: Yes. In both cases, you know it now, and not in three months.
- [ ] The compiler has made a mistake :: That is the least likely reason.
why: That is exactly what the test is for.
```

## Summary [Core]

::: summary
- Divide a problem from the top down: write `main` with the functions you wish for, and then write those.
- A function should get its values through parameters and hand back its result. Then it can be tested.
- `assert(condition)` stops the program if the condition is false, and says where.
- Use `assert` for mistakes in the program, and `if` for wrong input.
- Never write anything into an `assert` that the program needs.

| To do this | Write this |
|---|---|
| use `assert` | `#include <assert.h>` |
| check an assumption | `assert(month >= 1 && month <= 12);` |
| test a function | `assert(is_leap(2024));` |
| switch all of them off | `-DNDEBUG` |
| print the name of the function | `printf("%s\n", __func__);` |
:::

A function may call other functions. May it also call *itself*? It may, and it is not as strange as it sounds. That is the next chapter.
