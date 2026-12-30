# Nested loops, break and continue

With one loop, you can print a row of stars. How do you get a chessboard?

A chessboard has eight rows, and each row has eight squares. So you need something like "do this eight times: do that eight times". That is a loop inside a loop, and it is the first topic of this chapter:

```c file=chess.c
#include <stdio.h>

int main(void)
{
    for (int row = 1; row <= 8; row++) {
        for (int column = 1; column <= 8; column++) {
            printf("%s", (row + column) % 2 == 0 ? ". " : "# ");
        }
        printf("\n");
    }
    return 0;
}
```

```output for=chess.c
. # . # . # . #
# . # . # . # .
. # . # . # . #
# . # . # . # .
. # . # . # . #
# . # . # . # .
. # . # . # . #
# . # . # . # .
```

Why does `(row + column) % 2` make a pattern of squares? One step to the right makes the sum larger by 1, and so does one step down. So the sum changes between even and odd with every step, in both directions.

The second topic of this chapter is how to get out of a loop before it is finished.

::: goals
- Write a loop inside another loop, and say how often the inner body runs
- Leave a loop early with `break`
- Skip the rest of one iteration with `continue`
- Avoid the trap that `continue` sets in a `while` loop
:::

## A loop in a loop [Core]

The body of a loop may contain any statement, so it may also contain another loop. These are called **nested loops**. Here is a small example that shows both counters:

```c file=nested.c
#include <stdio.h>

int main(void)
{
    for (int row = 1; row <= 3; row++) {
        for (int column = 1; column <= 4; column++) {
            printf("%d%d ", row, column);
        }
        printf("\n");
    }
    return 0;
}
```

```output for=nested.c
11 12 13 14
21 22 23 24
31 32 33 34
```

The first digit is the row, and the second one is the column. Read the output like a text, from left to right and from top to bottom. That is exactly the order in which the program worked:

- The **outer** loop sets `row` to 1.
- The **inner** loop runs *completely*, from 1 to 4.
- Then comes the `printf("\n")`. It belongs to the outer loop, so it runs once for each row.
- Only then does the outer loop take its next step, and the inner loop begins again at 1.

```flow alt="row starts with 1. Is row at most 3? No: finished. Yes: column starts with 1. Is column at most 4? Yes: print one pair, column goes up by 1, and back to the question about column. No: new line, row goes up by 1, and back to the question about row."
`row = 1` -> `row <= 3`? -no-> Finished
`row <= 3`? -yes-> `column = 1` -> `column <= 4`? -yes-> Print the pair, `column++` -> `column <= 4`?
`column <= 4`? -no-> Print a new line, `row++` -> `row <= 3`?
```

::: mental-model The hands of a clock
The minute hand has to go all the way round before the hour hand moves on by one. The hour is the outer loop, and the minute is the inner one. In a whole day, the hour changes 24 times, and the minute 24 x 60 = 1440 times.

**Where this breaks down:** on a clock, both hands move all the time. In a program, the outer counter stands completely still while the inner loop runs.
:::

**The number of iterations is multiplied.** Here, the inner `printf` runs 3 x 4 = 12 times. Keep that in mind when the numbers get larger: two loops of 10,000 make 100 million iterations, and if there is a `printf` in the inner one, you will wait for a long time.

Choose names that mean something. `row` and `column` are much safer than `i` and `j`, because you see at once if you mixed them up.

### When the inner loop depends on the outer one

The condition of the inner loop may use the counter of the outer one. Then each row has a different length:

```c file=stairs.c
#include <stdio.h>

int main(void)
{
    for (int row = 1; row <= 4; row++) {
        for (int star = 1; star <= row; star++) {
            printf("*");
        }
        printf("\n");
    }
    return 0;
}
```

```output for=stairs.c
*
**
***
****
```

If you want to draw something, make a table first. For each row, write down how many of each sign you need:

| Row | Stars |
|---|---|
| 1 | 1 |
| 2 | 2 |
| 3 | 3 |
| 4 | 4 |

The rule for the inner loop is in this table: the number of stars is equal to the row.

```quiz
Q: How often does "x" appear? `for (int i = 0; i < 3; i++) { for (int j = 0; j < 5; j++) { printf("x"); } }`
- [x] 15 times :: Yes. 3 times 5.
- [ ] 8 times :: The numbers are not added. For each of the 3 iterations outside, there are 5 inside.
- [ ] 5 times :: Then the inner loop would run only once.
why: The inner loop runs completely for each iteration of the outer one.
```

## Leaving early: break [Core]

You know `break` from [`switch`](03-04-choosing-with-switch.md). In a loop, it does the same: **it ends the loop at once**, and the program goes on after its closing brace.

This is useful when you are searching. As soon as you have found something, there is no need to go on:

```c file=divisor.c
#include <stdio.h>

int main(void)
{
    int number = 91;
    int divisor = 0;

    for (int i = 2; i < number; i++) {
        if (number % i == 0) {
            divisor = i;
            break;
        }
    }

    if (divisor == 0) {
        printf("%d is a prime number.\n", number);
    } else {
        printf("%d can be divided by %d.\n", number, divisor);
    }
    return 0;
}
```

```output for=divisor.c
91 can be divided by 7.
```

A *prime number* is a number above 1 that can be divided only by 1 and by itself. The loop tries 2, 3, 4, 5, 6 and 7, and there it stops. Without the `break`, it would go on to 90. At 13, it would find another divisor and store it in `divisor`, so the 7 would be lost.

After such a loop, the program must know *why* it ended: did it find something, or did it get to the end? Here `divisor` answers that. It begins with 0, and it is changed only if something was found.

```flow alt="Take the next number. Does it divide? If yes, note it and break: the loop ends. If no, is there another one? If yes, go on. If no, nothing was found."
Take the next `i` -> Does `i` divide the number? -yes-> Store it in `divisor`, `break`: a divisor was found
Does `i` divide the number? -no-> Is there another `i`? -no-> The loop ends: nothing was found
Is there another `i`? -yes-> Take the next `i`
```

Two things about `break` are easy to forget:

- **It ends only one loop**, the innermost one in which it stands. In nested loops, the outer one goes on.
- **It knows nothing about `if`.** The `break` above stands in an `if`, but it ends the `for`. And inside a `switch` that stands in a loop, `break` ends the `switch`, not the loop.

When a program asks the user again and again, a common form is an endless loop with a `break` at the right place. In each iteration, the next program first asks for a number, then tests whether it should stop, and only then prints the result. So the test stands in the middle of the body:

```c file=doubler.c input="5\n21\n0\n"
#include <stdbool.h>
#include <stdio.h>

int main(void)
{
    while (true) {
        int number = 0;

        printf("Number (0 to stop): ");
        if (scanf("%d", &number) != 1 || number == 0) {
            break;
        }
        printf("Doubled: %d\n", number * 2);
    }

    printf("Goodbye.\n");
    return 0;
}
```

```output for=doubler.c
Number (0 to stop): 5
Doubled: 10
Number (0 to stop): 21
Doubled: 42
Number (0 to stop): 0
Goodbye.
```

## Skipping one iteration: continue [Core]

`continue` ends only the *current iteration*. The rest of the body is skipped, and the loop goes on with the next one:

```c file=skip.c
#include <stdio.h>

int main(void)
{
    for (int day = 1; day <= 7; day++) {
        if (day == 3 || day == 6) {
            continue;
        }
        printf("day %d: training\n", day);
    }
    return 0;
}
```

```output for=skip.c
day 1: training
day 2: training
day 4: training
day 5: training
day 7: training
```

On the days 3 and 6, the `printf` is skipped. In a `for` loop, `continue` jumps to the step. So `day++` still happens, and all is well.

| | What ends? | Where does the program go on? |
|---|---|---|
| `continue` | this iteration | with the step and the condition of the loop |
| `break` | the loop | after the closing brace of the loop |
| `return` in `main` | the program | nowhere: you are back in the terminal |

`continue` is good for getting special cases out of the way at the beginning of the body: "not this one, not that one, and now the real work". For a single short condition, an `if` around the rest is just as good.

## Mistakes everyone makes [Core]

::: mistake continue in a while loop
**BROKEN - do not copy:**

```c file=while-continue.c build-only
#include <stdio.h>

int main(void)
{
    int day = 1;

    while (day <= 7) {
        if (day == 3) {
            continue;
        }
        printf("day %d\n", day);
        day++;
    }
    return 0;
}
```

```console setup="gcc while-continue.c -o while-continue" match="day 2"
$ timeout 1 ./while-continue
day 1
day 2
```

(The command `timeout 1` stops a program after one second. Without it, you would have to press Ctrl+C.)

**What you see:** two lines, and then the program hangs.

**Why:** in a `while` loop, the step is a normal statement in the body. `continue` skips it as well. So `day` stays 3 for ever.

**Fixed:** use a `for` loop. There, the step cannot be skipped:

```c file=for-continue.c
#include <stdio.h>

int main(void)
{
    for (int day = 1; day <= 7; day++) {
        if (day == 3) {
            continue;
        }
        printf("day %d\n", day);
    }
    return 0;
}
```

```output for=for-continue.c
day 1
day 2
day 4
day 5
day 6
day 7
```

**How to avoid it:** if a loop has a counter and a `continue`, it should be a `for`.
:::

::: mistake Mixing up the counters
```c file=mixed.c broken
#include <stdio.h>

int main(void)
{
    for (int i = 1; i <= 3; i++) {
        for (int j = 1; j <= 4; j++) {
            printf("%d%d ", i, j);
        }
        printf("\n");
        i++;
    }
    return 0;
}
```

```output for=mixed.c
11 12 13 14
31 32 33 34
```

**What you see:** the second row is missing.

**Why:** somebody wrote `i++` in the body of the outer loop. Another popular version is `i++` in the head of the *inner* loop, where `j++` belongs. Then the inner loop never ends.

**Fixed:** remove the line. The head does the counting.

**How to avoid it:** real names. In `for (int column = 1; column <= 4; row++)`, the mistake jumps out at you.
:::

::: mistake Expecting break to end both loops
```c file=one-level.c broken
#include <stdio.h>

int main(void)
{
    for (int row = 1; row <= 3; row++) {
        for (int column = 1; column <= 3; column++) {
            if (row * column == 2) {
                printf("found: %d x %d\n", row, column);
                break;
            }
        }
    }
    return 0;
}
```

```output for=one-level.c
found: 1 x 2
found: 2 x 1
```

**What you see:** two results, although the program should stop at the first one.

**Why:** `break` ends the inner loop. The outer one goes on with the next row.

**Fixed:** use a `bool` variable, `found`, in place of the `break`. Both loops go on only as long as nothing has been found:

```c file=both-levels.c
#include <stdbool.h>
#include <stdio.h>

int main(void)
{
    bool found = false;

    for (int row = 1; row <= 3 && !found; row++) {
        for (int column = 1; column <= 3 && !found; column++) {
            if (row * column == 2) {
                printf("found: %d x %d\n", row, column);
                found = true;
            }
        }
    }
    return 0;
}
```

```output for=both-levels.c
found: 1 x 2
```

**How to avoid it:** at each `break`, ask which loop it stands in.
:::

Some shorter ones:

- **The `\n` in the wrong loop.** If it stands in the inner one, each sign gets a line of its own. If it stands after both loops, everything is on one line.
- **A total that is not set to 0 again.** If each row has its own sum, the variable must be set to 0 in the body of the *outer* loop, before the inner one.
- **Statements directly after `break` or `continue`, in the same block.** They never run.
- **Too many levels.** Three nested loops are hard to read. In Part 4, you will put the inner ones into functions of their own.

::: wondering
**Is `break` bad style?** Some teachers say that a loop should have only one exit, its condition. In practice, a `break` that stands in a clear place makes many loops simpler. But if you need three of them in one loop, think again.

**Can I say `break 2` to end two loops?** Not in C. Use a variable, as above, or a function with `return`, which you will learn in Part 4. There is also `goto`, and [the next chapter](03-08-loops-you-can-trust.md) shows when it is a good idea.

**How many iterations are too many?** A PC manages roughly a billion simple iterations in a second. So two nested loops of 1,000 are no problem at all, and two of 100,000 take several seconds.
:::

::: tip Draw first
For everything with rows and columns, draw the result on squared paper, and number the rows and columns. Then look at one single square. What is in it, and how can you work that out from the number of its row and the number of its column? If you know that, the program is nearly written.
:::

::: fun-fact A very long search
People have looked for large prime numbers for centuries. The largest one known at the end of 2024 is built like this: write down the number 2 exactly 136,279,841 times, multiply them all, and subtract 1. The result has more than 41 million digits. If you printed it with 5,000 digits on a page, you would need over 8,000 pages.

It was found in October 2024 by an amateur, Luke Durant, with a project in which thousands of people let their computers search together. The test for such numbers is much cleverer than the one in `divisor.c`. But the basic idea is the same: a loop, a remainder, and a decision.
:::

::: in-firmware Reading a keyboard
A small keypad, as on a door lock, has 16 keys in four rows and four columns. But it has only eight wires: one for each row and one for each column. A pressed key connects the wire of its row with the wire of its column. The chip switches on the wire of one row, and looks at the wires of all four columns. If a key in this row is pressed, the wire of its column is on, too. Then the chip takes the next row. This is a nested loop: for each row, for each column, is this key pressed? A computer keyboard works in the same way, only with more wires, and it goes through all keys many times in a second.
:::

## Fewer steps [Deeper]

The search for a divisor tries every number up to 90. That is more than necessary. Divisors always come in pairs: 91 is 7 x 13. Can both numbers of a pair be 10 or more? No, because 10 x 10 is already 100, and that is more than 91. So in each pair, at least one number is 9 or less. If you have tried 2 to 9 and found nothing, there is no pair at all, and the number is prime. In general: you can stop as soon as `i * i` is larger than the number.

This program counts how many steps each way needs for 1,000,003, which is a prime number:

```c file=faster.c
#include <stdio.h>

int main(void)
{
    int number = 1000003;
    int slow = 0;
    int fast = 0;

    for (int i = 2; i < number; i++) {
        slow++;
        if (number % i == 0) {
            break;
        }
    }
    for (int i = 2; i * i <= number; i++) {
        fast++;
        if (number % i == 0) {
            break;
        }
    }

    printf("slow: %d steps\n", slow);
    printf("fast: %d steps\n", fast);
    return 0;
}
```

```output for=faster.c
slow: 1000001 steps
fast: 999 steps
```

Neither loop finds a divisor, so both go on to their end. But the second one needs a thousand times fewer steps. A computer that is a thousand times faster would be hard to find. (For numbers near the limit of an `int`, `i * i` can overflow. Then write `i <= number / i`. It asks the same question, but the numbers in it stay small.)

## break, continue and the order of things [Expert]

A `continue` in a `do ... while` loop jumps to the condition at the end, not to the beginning of the body. So the condition is tested, and the loop may end there.

`continue` belongs only to loops. If it stands in a `switch` that stands in a loop, it leaves the `switch` and starts the next iteration of the loop. `break` in the same place ends only the `switch`. This difference is a frequent reason for an endless menu loop: the `break` in `case 'q':` does not end the loop.

C2y, the version of the standard that will follow C23, is planned to have names for loops, so that `break` can say which loop it means. When this book was written, that was not yet finished.

## Exercises [Core]

Save your answers in `my-work/03-07/`, and check them from there with
`python3 ../../tools/try.py 03-07 1`.

::: exercise 1 Predict, then change
Draw the output on squared paper before you run this program.

```c file=ex1-start.c
#include <stdio.h>

int main(void)
{
    for (int row = 1; row <= 4; row++) {
        for (int column = 1; column <= 5; column++) {
            if (column == row) {
                printf("O");
            } else {
                printf(".");
            }
        }
        printf("\n");
    }
    return 0;
}
```

```output for=ex1-start.c predict
O....
.O...
..O..
...O.
```

Save it as `ex1.c`, and change only the condition of the `if`, so that the `O`s run from the top right to the bottom left: in row 1, the `O` is in column 5, in row 2 in column 4, and so on.

::: hint
Make a table with the row and the column of each `O`. What do you get if you add the two numbers?
:::

::: hint
The sum is the same in every row.
:::

::: solution
```c file=ex1.c
#include <stdio.h>

int main(void)
{
    for (int row = 1; row <= 4; row++) {
        for (int column = 1; column <= 5; column++) {
            if (column + row == 6) {
                printf("O");
            } else {
                printf(".");
            }
        }
        printf("\n");
    }
    return 0;
}
```

```output for=ex1.c
....O
...O.
..O..
.O...
```
:::
:::

::: exercise 2 Complete the big times table
This program should print the results of 1 x 1 up to 5 x 5, with 4 places for each number. The first line has the results of 1 x 1, 1 x 2 and so on:

```
   1   2   3   4   5
   2   4   6   8  10
```

Three more lines follow. Save it as `ex2.c`. The outer loop is there. At the moment, it prints only one number on each line. Add the inner loop, and change the `printf` so that it prints the product.

```c file=ex2-starter.c starter
#include <stdio.h>

int main(void)
{
    for (int row = 1; row <= 5; row++) {
        printf("%4d", row);
        printf("\n");
    }
    return 0;
}
```

::: hint
What stands in row 3 and column 4? How do you calculate it?
:::

::: hint
The `printf("%4d", ...)` belongs into the inner loop, and the `\n` stays outside.
:::

::: solution
```c file=ex2.c
#include <stdio.h>

int main(void)
{
    for (int row = 1; row <= 5; row++) {
        for (int column = 1; column <= 5; column++) {
            printf("%4d", row * column);
        }
        printf("\n");
    }
    return 0;
}
```

```output for=ex2.c
   1   2   3   4   5
   2   4   6   8  10
   3   6   9  12  15
   4   8  12  16  20
   5  10  15  20  25
```
:::
:::

::: exercise 3 Repair the sums
For each week, this program should add up the kilometres of three runs, and print the sum. It has three mistakes. In week `w`, run number `r` is `w * r` kilometres long, so the correct output is:

```
week 1: 6 km
week 2: 12 km
week 3: 18 km
```

Save it as `ex3.c`.

```c file=ex3-starter.c starter
#include <stdio.h>

int main(void)
{
    int sum = 0;

    for (int week = 1; week <= 3; week++) {
        for (int run = 1; run < 3; run++) {
            sum += week * run;
            printf("week %d: %d km\n", week, sum);
        }
    }
    return 0;
}
```

::: hint
How many lines should there be, and how many are there? In which loop does the `printf` belong?
:::

::: hint
Each week begins with a new sum. And how many runs are counted?
:::

::: solution
```c file=ex3.c
#include <stdio.h>

int main(void)
{
    for (int week = 1; week <= 3; week++) {
        int sum = 0;

        for (int run = 1; run <= 3; run++) {
            sum += week * run;
        }
        printf("week %d: %d km\n", week, sum);
    }
    return 0;
}
```

```output for=ex3.c
week 1: 6 km
week 2: 12 km
week 3: 18 km
```

The mistakes: the `printf` stood in the inner loop, `<` left out the third run, and `sum` was never set back to 0.
:::
:::

::: exercise 4 From an empty file
Write a program `ex4.c` that prints all prime numbers from 2 to 50 on one line, with a space after each of them, and then how many there are:

```
2 3 5 7 11 13 17 19 23 29 31 37 41 43 47
15 primes
```

::: hint
The outer loop goes through the candidates. For each of them, the inner loop looks for a divisor, as in `divisor.c`.
:::

::: hint
A `bool` variable `is_prime` begins with `true` for each candidate. If a divisor is found, it becomes `false`, and the inner loop can stop.
:::

::: solution
```c file=ex4.c
#include <stdbool.h>
#include <stdio.h>

int main(void)
{
    int count = 0;

    for (int candidate = 2; candidate <= 50; candidate++) {
        bool is_prime = true;

        for (int i = 2; i < candidate; i++) {
            if (candidate % i == 0) {
                is_prime = false;
                break;
            }
        }

        if (is_prime) {
            printf("%d ", candidate);
            count++;
        }
    }

    printf("\n%d primes\n", count);
    return 0;
}
```

```output for=ex4.c
2 3 5 7 11 13 17 19 23 29 31 37 41 43 47
15 primes
```

For the candidate 2, the inner loop runs zero times, and `is_prime` stays true. That is right.
:::
:::

::: challenge 5 A page of a calendar
The program reads the number of days in a month, 28 to 31, and the weekday of the first day, where 1 is Monday and 7 is Sunday. Then it prints the month. Each entry takes 3 places, and each line ends directly after its last entry:

```
Days and first weekday: 30 3
 Mo Tu We Th Fr Sa Su
        1  2  3  4  5
  6  7  8  9 10 11 12
 13 14 15 16 17 18 19
 20 21 22 23 24 25 26
 27 28 29 30
```

If the input makes no sense, it prints `Wrong input.` and returns 1. The last line ends with a new line. But there must be no empty line at the end if the month ends on a Sunday. Use [the remainder](02-04-arithmetic.md) to find out where a line ends.

::: hint
First print the empty places in front of day 1. How many are there if the first day is a Wednesday, number 3?
:::

::: hint
Print a `\n` directly after each day that is a Sunday. Which days are Sundays? If the month begins on a Monday, they are 7, 14, 21 and 28, so `d % 7 == 0`. If it begins later in the week, everything moves: `(d + first - 1) % 7 == 0`.
:::

::: hint
At the end, print a `\n` only if the last day was not a Sunday.
:::

::: solution
```c file=ex5.c input="30 3\n"
#include <stdio.h>

int main(void)
{
    int days = 0;
    int first = 0;

    printf("Days and first weekday: ");
    if (scanf("%d %d", &days, &first) != 2 || days < 28 || days > 31 || first < 1 || first > 7) {
        printf("Wrong input.\n");
        return 1;
    }

    printf(" Mo Tu We Th Fr Sa Su\n");
    for (int i = 1; i < first; i++) {
        printf("   ");
    }
    for (int day = 1; day <= days; day++) {
        printf("%3d", day);
        if ((day + first - 1) % 7 == 0) {
            printf("\n");
        }
    }
    if ((days + first - 1) % 7 != 0) {
        printf("\n");
    }
    return 0;
}
```

```output for=ex5.c
Days and first weekday: 30 3
 Mo Tu We Th Fr Sa Su
        1  2  3  4  5
  6  7  8  9 10 11 12
 13 14 15 16 17 18 19
 20 21 22 23 24 25 26
 27 28 29 30
```

```output for=ex5.c input="28 1\n"
Days and first weekday: 28 1
 Mo Tu We Th Fr Sa Su
  1  2  3  4  5  6  7
  8  9 10 11 12 13 14
 15 16 17 18 19 20 21
 22 23 24 25 26 27 28
```

```output for=ex5.c input="31 8\n" exit=1
Days and first weekday: 31 8
Wrong input.
```

One loop is enough for the days. Not everything that looks like a table needs nested loops.
:::
:::

## Quiz [Core]

```quiz
Q: A `break` stands in an `if`, the `if` stands in a `for`, and this `for` stands in another `for`. What does the `break` end?
- [x] The inner `for` :: Yes, the nearest loop around it.
- [ ] The `if` :: `break` knows nothing about `if`.
- [ ] Both loops :: Only one. The outer loop goes on.
why: `break` ends the nearest loop or `switch` around it, and nothing else.

Q: What does `for (int i = 1; i <= 5; i++) { if (i == 4) { continue; } printf("%d", i); }` print?
- [x] `1235` :: Yes. Only the 4 is missing.
- [ ] `123` :: That would be `break`. `continue` skips only one iteration.
- [ ] `12345` :: For the 4, the `printf` is skipped.
why: `continue` goes on with the next iteration.

Q: The outer loop runs 10 times, and the inner one 20 times. The `printf("\n")` stands in the outer body, after the inner loop. How often does it run?
- [ ] 200 times :: That is the number for the inner body.
- [ ] 20 times :: Then it would have to stand in the inner loop, and the outer one would have to run once.
- [x] 10 times :: Yes, once for each iteration of the outer loop.
why: A statement runs as often as the loop in whose body it stands directly.

Q: Why is `continue` dangerous in a `while` loop with a counter?
- [ ] It ends the loop :: That is `break`.
- [ ] It is not allowed there :: It is allowed, and that is the problem.
- [x] It can skip the step, so the counter stands still :: Yes. In a `for` loop, the step runs anyway.
why: In a `while` loop, the step is one of the statements that `continue` skips.
```

## Summary [Core]

::: summary
- In nested loops, the inner one runs completely for each iteration of the outer one. The numbers of iterations are multiplied.
- `break` ends the nearest loop or `switch`. `continue` ends only the current iteration.
- After a search with `break`, a variable must tell you whether something was found.
- With a counter and a `continue`, use `for`, not `while`.
- Draw tables and pictures on paper first, with numbers for rows and columns.

| To do this | Write this |
|---|---|
| a table | `for (row ...) { for (column ...) { ... } printf("\n"); }` |
| stop as soon as something is found | `if (n % i == 0) { divisor = i; break; }` |
| leave out some values | `if (day == 3) { continue; }` |
| test in the middle | `while (true) { ask; if (enough) { break; } work; }` |
| end two loops | a `bool` in both conditions |
:::

You now know all the loops of C. The last chapter of this part is about trust: how can you be *sure* that a loop does what you want?
