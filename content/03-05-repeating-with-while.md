# Repeating with while

In the first chapter, you wrote a countdown with four `printf` lines. How would you count down from 1000?

Nobody wants to type a thousand lines, and nobody has to. A computer never gets bored. You only have to tell it *what* to repeat, and *until when*. This program counts down from 1000. (To save paper, it does not print the numbers. It only counts how many lines it would print.)

```c file=big-countdown.c
#include <stdio.h>

int main(void)
{
    int n = 1000;
    int lines = 0;

    while (n > 0) {
        lines++;
        n--;
    }
    printf("I would have printed %d lines.\n", lines);
    return 0;
}
```

```output for=big-countdown.c
I would have printed 1000 lines.
```

With this chapter, your programs get their real power. And they get a new way to go wrong: some of them will never stop.

::: goals
- Repeat a block for as long as a condition is true
- Trace a loop on paper
- Ask a user again until the input is right
- Say why a loop does not end, and prevent it
:::

## As long as [Core]

`while` looks like an `if`. The difference is what happens at the closing brace:

```c file=countdown.c
#include <stdio.h>

int main(void)
{
    int n = 3;

    while (n > 0) {
        printf("%d\n", n);
        n--;
    }

    printf("Go!\n");
    return 0;
}
```

```output for=countdown.c
3
2
1
Go!
```

Read it as: *as long as `n` is greater than 0, do this.* At the closing brace, the program goes **back to the condition** and asks again. If the answer is still yes, the block runs once more. If it is no, the program goes on after the block.

Such a repetition is called a **loop**. The block is its *body*, and one run through it is an **iteration**.

```flow alt="n starts with 3. Is n greater than 0? If yes, print n, subtract 1, and go back to the question. If no, print Go."
`int n = 3` -> `n > 0`? -yes-> Print `n` -> `n--` -> `n > 0`?
`n > 0`? -no-> Print "Go!"
```

Follow every step. Notice how often line 7 comes up:

```step-through for=countdown.c vars="n"
7 | 3 > 0 is true. | n = 3
8 | Prints 3. | n = 3
9 | Now `n` gets smaller. | n = 3
7 | Back to the condition: 2 > 0. | n = 2
8 | Prints 2. | n = 2
9 |  | n = 2
7 | 1 > 0 | n = 1
8 | Prints 1. | n = 1
9 |  | n = 1
7 | 0 > 0 is false. The loop ends. | n = 0
12 | The program goes on here. | n = 0
```

The body ran three times, but the condition was tested four times. The last test is the one that says no.

Nearly every loop has three parts. Look for them in each loop you read, and think of them for each loop you write:

| Part | In `countdown.c` | If it is missing |
|---|---|---|
| **start**: a value before the loop | `int n = 3;` | the condition reads a variable without a value |
| **condition**: go on, or stop? | `n > 0` | without it, there is no loop: `while ()` is an error |
| **step**: something changes in the body | `n--;` | the loop never ends |

::: mental-model Rounds in a park
You walk round a lake in a park, and you have a coin in your hand for each round. At the gate, you look: do I still have a coin? If yes, you walk one round, drop one coin, and come back to the same gate. If no, you go home.

**Where this breaks down:** a person who gets tired stops anyway. A program does not get tired. If you forget to drop the coin, it walks for ever.
:::

A condition can also be false from the beginning. If `n` starts at 0, the body does not run at all, and only "Go!" is printed. That is often exactly right: zero things to do, zero iterations.

```quiz
Q: `int i = 0; while (i < 4) { printf("%d ", i); i += 2; }` What is printed?
- [x] `0 2` :: Yes. After 2, `i` becomes 4, and the loop ends.
- [ ] `0 2 4` :: When `i` is 4, the condition `4 < 4` is false.
- [ ] `2 4` :: The value is printed before it is changed.
why: Trace it: 0 is printed, then 2, and then the condition says no.
```

## Loops that calculate [Core]

A loop becomes useful when each iteration builds on the one before. This program adds up numbers until the user types 0. Nobody has to know in advance how many there will be:

```c file=total.c input="20\n5\n17\n0\n"
#include <stdio.h>

int main(void)
{
    int total = 0;
    int number = 1;

    while (number != 0) {
        printf("Number (0 to stop): ");
        if (scanf("%d", &number) != 1) {
            printf("That is not a number.\n");
            return 1;
        }
        total += number;
    }

    printf("Total: %d\n", total);
    return 0;
}
```

```output for=total.c
Number (0 to stop): 20
Number (0 to stop): 5
Number (0 to stop): 17
Number (0 to stop): 0
Total: 42
```

`total` collects the result. Such a variable starts *before* the loop, and for a sum it starts with 0. If you declared it inside, it would begin at 0 again in each iteration, and after the closing brace it would no longer exist. (A variable lives only in the block in which it is declared.)

`number` begins with 1 only so that the condition is true at the first test. Any value except 0 would do. When the user types 0, the rest of the body still runs, and the 0 is added. That does no harm.

To begin with a 1 that nobody has typed is a little trick. The loop in the next section does not need it.

## At least once: do and while [Core]

Sometimes the body has to run once before the condition makes sense. In `total.c`, for example, the condition asks for a number that is only read in the body. For this, C has a second form, with the condition at the end:

```c file=digits.c
#include <stdio.h>

int main(void)
{
    int number = 2047;
    int digits = 0;

    do {
        number /= 10;
        digits++;
    } while (number != 0);

    printf("%d digits\n", digits);
    return 0;
}
```

```output for=digits.c
4 digits
```

*Do this, and repeat it as long as the condition is true.* The program cuts off the last digit in each iteration, 2047, 204, 20, 2, 0, and counts how often it can do that.

Why not `while`? Think of the number 0. It has one digit. A `while` loop would test first, find a 0, and count no digit at all. With `do`, the body runs once in any case, and the result is right.

In the same way, you can write `total.c` with `do { ... } while (number != 0);`. Then `number` needs no trick at the beginning.

Look at the last line of the loop. After this `while (...)`, there **is** a semicolon. It is the only place where a semicolon after a condition is right.

| | `while` | `do ... while` |
|---|---|---|
| tests the condition | before each iteration | after each iteration |
| the body runs | zero times or more | once or more |
| typical use | nearly everything | menus and questions to the user |

## Ask until it is right [Core]

In [the chapter on input](03-03-reading-input-with-scanf.md), your programs gave up after the first wrong input. Now you can do better. But there is a trap, and you know it already: a wrong input stays in the queue. If the user types `cat`, the next `scanf` finds the same `cat` again, and again, and again.

So you first have to throw away the rest of the line. For that, there is the function `getchar`. It takes the next single character out of the queue, whatever it is, and hands it back. You repeat this until you get the `'\n'`, which is the end of the line that the user has typed:

```c file=ask.c input="cat\n36\n"
#include <stdio.h>

int main(void)
{
    int age = 0;

    printf("Your age: ");
    while (scanf("%d", &age) != 1) {
        int c = getchar();
        while (c != '\n' && c != EOF) {
            c = getchar();
        }
        if (c == EOF) {
            return 1;
        }
        printf("Please type a number: ");
    }

    printf("Next year: %d\n", age + 1);
    return 0;
}
```

```output for=ask.c
Your age: cat
Please type a number: 36
Next year: 37
```

This is the longest program so far. First look at the way it takes:

```flow alt="Try to read a number with scanf. Did it work? Yes: go on with the program. No: throw away the rest of the line. Has the input ended? Yes: give up. No: ask again, and go back to reading."
Try to read a number: `scanf` -> Did it work? -yes-> Go on with the program [good]
Did it work? -no-> Throw away the rest of the line -> Has the input ended? -yes-> Give up: `return 1` [bad]
Has the input ended? -no-> Print "Please type a number" -> Try to read a number: `scanf`
```

Now take the code in pieces:

1. **Line 8** reads *and* tests. As long as `scanf` does not get a number, the body runs.
2. **Lines 9 to 12** throw away characters up to and including the new line. This is a loop inside a loop.
3. **Lines 13 to 15** test for `EOF`: the input has ended, for example because the user pressed Ctrl+D. Then no more characters will ever come, so the program must not ask again. Without this test, it would run for ever.
4. **Line 16** asks again, and the program returns to line 8.

This is what happens if the user first types `cat` and then `36`:

| Line | What happens | Still in the queue |
|---|---|---|
| 8 | `scanf` finds a `c`. That is no number, so it takes nothing. | `c` `a` `t` `\n` |
| 9 | `getchar` takes the `c`. | `a` `t` `\n` |
| 11 | `getchar` takes the `a`. | `t` `\n` |
| 11 | `getchar` takes the `t`. | `\n` |
| 11 | `getchar` takes the `\n`. The inner loop ends. | nothing |
| 16 | The program asks again. The user types `36` and Enter. | `3` `6` `\n` |
| 8 | `scanf` stores 36 in `age` and hands back 1. The outer loop ends. | `\n` |

Why is `c` an `int` and not a `char`? `getchar` hands back the number of a character, such as 99 for `c`. But it must also be able to say "there is nothing more", and for that, it hands back `EOF`, a number that no character has. A `char` has room only for the numbers of the characters. If you store `EOF` in it, it can look like a character, or a certain character can look like `EOF`. So
always use `int` here.

You will need this piece of code often. It is called an *input validation loop*. In Part 4, you will put it into a function of its own, and then you will never have to write it again.

```quiz
Q: What happens in `ask.c` if you leave out lines 9 to 15 and the user types `cat`?
- [x] It prints "Please type a number: " without end :: Yes. Each `scanf` finds the same `cat` again.
- [ ] The program asks again and waits :: It would like to. But `cat` is still in the queue, so there is nothing to wait for.
- [ ] The program ends :: Nothing in the loop would end it.
why: `scanf` leaves what it cannot use. Somebody has to take it away.
```

## Loops that never end [Core]

If the condition never becomes false, you have an **endless loop**. Here the step is missing. **BROKEN - do not copy:**

```c file=endless.c build-only
#include <stdio.h>

int main(void)
{
    int n = 3;

    while (n > 0) {
        printf("%d\n", n);
    }
    printf("Go!\n");
    return 0;
}
```

The program prints 3, and 3, and 3. To look at it safely, compile it with `-o endless`, and let the shell show only the first lines. The sign `|` sends the output of our program to another command, `head -n 4`. This command prints the first four lines that it gets and ends, and then Linux stops our program as well, because nobody reads its output any more:

```console setup="gcc endless.c -o endless"
$ ./endless | head -n 4
3
3
3
3
```

GCC gives no warning. **If your program does not stop, press Ctrl+C.** Then look for the reason. There are only a few:

1. The step is missing, or it stands after the closing brace.
2. The step goes in the wrong direction: `n++` where the condition waits for `n` to become smaller.
3. The step jumps over the end: `while (n != 10)` with `n += 3` goes 0, 3, 6, 9, 12, and never meets 10. `while (n < 10)` would stop.
4. There is a semicolon after the condition.

A loop that prints nothing just seems to hang. First check that there is no semicolon after the condition. Then put a `printf` with the most important variables into the body. After one look at the output, you usually know the reason.

::: bug-story The day the music players stood still
On 31 December 2008, thousands of music players of the type Zune 30, made by Microsoft, stopped working in the same night. They showed their start screen and nothing else. A day later, they worked again, as if nothing had happened.

The player had a clock that only counted days: how many days have passed since 1980? When it was switched on, it had to work out the year from this number. The idea is easy: take away 365 days for each year, or 366 for a leap year, until less than a year is left. In simplified form, it did this. (`is_leap(year)` stands for the question whether this year is a leap year.)

```c
while (days > 365) {
    if (is_leap(year)) {
        if (days > 366) {
            days -= 366;
            year++;
        }
    } else {
        days -= 365;
        year++;
    }
}
```

2008 was a leap year, and 31 December was its day number 366. So after all the years before 2008 had been taken away, `days` was 366. Trace the next iteration:

| Question | Answer | What follows |
|---|---|---|
| `366 > 365`? | yes | the body runs |
| `is_leap(year)`? | yes, 2008 | go to the inner question |
| `366 > 366`? | **no** | `days` and `year` stay as they are |
| back to `366 > 365`? | yes | the same again, for ever |

The loop never got to an end, so the player hung until its battery was empty. On the next day, 1 January 2009, people switched it on again. It read its clock and calculated from the beginning. Now `days` was 367 when the loop came to 2008. `366` was taken away, 1 was left, and the loop ended.

The mistake had been there from the beginning, and it waited for one single day. Test your loops at the limits, and ask for each way through the body: *does something change here?*
:::

::: in-firmware The endless loop that is right
On your PC, an endless loop is nearly always a mistake. In a device, it is the opposite. A thermostat has no "end of program". It measures, decides, switches, and starts again, until somebody cuts the power. So nearly every firmware has this form:

```c
while (true) {
    /* measure, decide, switch */
}
```

(As always, `true` needs `#include <stdbool.h>`. Many programmers write `while (1)`, which means the same.)

What must *not* happen is that an inner loop hangs, for example while it waits for a sensor that is broken. That is why devices have a *watchdog*, a small clock that runs by itself. In each round, the main loop sets it back to the beginning. If the loop hangs, nobody does that, the clock runs out, and it restarts the chip. You will use one in [Part 18](18-12-staying-alive.md).
:::

## Mistakes everyone makes [Core]

::: mistake A semicolon after while
```c file=semicolon.c broken build-only
#include <stdio.h>

int main(void)
{
    int n = 3;

    while (n > 0); {
        printf("%d\n", n);
        n--;
    }
    return 0;
}
```

```output for=semicolon.c tool=compiler
semicolon.c: In function ‘main’:
semicolon.c:7:5: warning: this ‘while’ clause does not guard... [-Wmisleading-indentation]
    7 |     while (n > 0); {
      |     ^~~~~
semicolon.c:7:20: note: ...this statement, but the latter is misleadingly indented as if it were guarded by the ‘while’
    7 |     while (n > 0); {
      |                    ^
```

**What you see:** the program hangs and prints nothing.

**Why:** the `;` is the whole body of the loop. It does nothing, so `n` stays 3 for ever, and the block below is never reached. GCC's words mean: "this block does not depend on the `while`, although it looks like that".

**Fixed:** `while (n > 0) {`

**How to avoid it:** only the `while` at the end of a `do` has a semicolon.
:::

::: mistake One too many or one too few
You want to print the numbers from 1 to 5:

```c file=one-too-few.c broken
#include <stdio.h>

int main(void)
{
    int i = 1;

    while (i < 5) {
        printf("%d ", i);
        i++;
    }
    printf("\n");
    return 0;
}
```

```output for=one-too-few.c
1 2 3 4
```

**Why:** when `i` is 5, `5 < 5` is false, and the 5 is missing. It is the fence with the missing post again.

**Fixed:** `while (i <= 5)`

**How to avoid it:** ask two questions about each loop. Which value has the variable in the *first* iteration, and which one in the *last*?
:::

Some shorter ones:

- **`total` declared inside the body.** It starts again at 0 in each iteration. What has to survive the loop belongs in front of it.
- **A wrong idea of the last value.** After `while (n > 0)` with steps of 1, `n` is 0, not 1. The loop ends only when the condition is false.
- **`while (x = 5)`.** One `=` stores 5, and 5 is true, so the loop is endless. GCC warns you.
- **`while (sum != 1.0)` with `double`s.** Because of the rounding, the sum may never be exactly 1.0. Use `<`.

::: wondering
**How often can a loop run?** As often as you like. A billion iterations of a simple loop take a second or so.

**Is the condition also tested in the middle of the body?** No, only at the beginning (or at the end, with `do`). If `n` becomes 0 in the middle of the body, the rest of the body still runs.

**Is `do` necessary at all?** You could always use `while` with a little trick, as in `total.c`. But `do` says clearly: "at least once". It is much rarer than `while`.
:::

::: tip Trace three iterations
You do not have to trace a long loop completely. Trace the first two iterations. Then ask: with which value does the last iteration begin? Trace this one, too. Nearly all mistakes in loops are at the beginning or at the end.
:::

## Reading until the input ends [Deeper]

You can also let the user, or a file, decide when it ends, without a special number such as 0. `scanf` hands back 1 as long as it gets numbers:

```c file=sum-all.c input="3\n4\n5\n"
#include <stdio.h>

int main(void)
{
    int number = 0;
    int count = 0;
    int total = 0;

    while (scanf("%d", &number) == 1) {
        total += number;
        count++;
    }

    printf("%d numbers, total %d\n", count, total);
    return 0;
}
```

```output for=sum-all.c
3
4
5
3 numbers, total 12
```

The loop ends at the end of the input, or at the first thing that is not a number. In a terminal, you press Ctrl+D at the beginning of a line to end the input. Many programs on Linux work like this, because then the input can also come from a file or from another program: `./sum-all < numbers.txt`.

## Loops without an effect [Expert]

May a compiler remove an endless loop? The standard has a surprising rule. If the condition of a loop is *not* a fixed value such as `1` or `true`, and the loop only calculates, without printing or reading anything, the compiler may assume that it ends at some point. Suppose that such a loop calculates something, and the rest of the program never uses the result. Then the compiler may leave out the whole loop, even if it would really run for ever.

A loop whose condition is a fixed value, such as `while (1)`, is excluded. It stays. That is important for firmware, where `while (1)` with an empty body is often used to make the chip wait at this place for ever, for example after a serious error. In the related language C++, the rules were different for a long time, and there compilers have indeed removed such loops.

## Exercises [Core]

Save your answers in `my-work/03-05/`, and check them from there with
`python3 ../../tools/try.py 03-05 1`. If a program does not stop, press Ctrl+C.

::: exercise 1 Predict, then change
Trace this program with a table for `n` and `steps`. How many lines does it print?

```c file=ex1-start.c
#include <stdio.h>

int main(void)
{
    int n = 1;
    int steps = 0;

    while (n < 50) {
        printf("%d\n", n);
        n *= 3;
        steps++;
    }
    printf("steps: %d, n: %d\n", steps, n);
    return 0;
}
```

```output for=ex1-start.c predict
1
3
9
27
steps: 4, n: 81
```

Save it as `ex1.c`. In this program, each number is three times the one before. Change it so that each number is twice the one before: 1, 2, 4 and so on, up to and including 64. The last line with `steps` and `n` stays in the program.

::: hint
Two things have to change: the step and the condition.
:::

::: hint
"Up to and including 64": is it `< 64` or `<= 64`?
:::

::: solution
```c file=ex1.c
#include <stdio.h>

int main(void)
{
    int n = 1;
    int steps = 0;

    while (n <= 64) {
        printf("%d\n", n);
        n *= 2;
        steps++;
    }
    printf("steps: %d, n: %d\n", steps, n);
    return 0;
}
```

```output for=ex1.c
1
2
4
8
16
32
64
steps: 7, n: 128
```

After the loop, `n` is 128, the first value for which the condition was false.
:::
:::

::: exercise 2 Complete the savings plan
Somebody has 1000 and wants 1500. Each year, 4 per cent are added. This program should count the years until the goal is reached. Save it as `ex2.c`, and complete it with a loop.

```c file=ex2-starter.c starter
#include <stdio.h>

int main(void)
{
    double money = 1000.0;
    int years = 0;


    printf("%d years, %.2f\n", years, money);
    return 0;
}
```

::: hint
How long does it go on? As long as the money is *less* than the goal.
:::

::: hint
In each iteration, two things change: the money is multiplied by 1.04, and one more year has passed.
:::

::: solution
```c file=ex2.c
#include <stdio.h>

int main(void)
{
    double money = 1000.0;
    int years = 0;

    while (money < 1500.0) {
        money *= 1.04;
        years++;
    }

    printf("%d years, %.2f\n", years, money);
    return 0;
}
```

```output for=ex2.c
11 years, 1539.45
```
:::
:::

::: exercise 3 Repair the sum
This program should add up the numbers from 1 to 10 and print `Sum: 55`. It has three mistakes. GCC reports only one of them. If you repair just that one, the program never ends. So find the others by *reading* and tracing before you run it. Save it as `ex3.c`.

```c file=ex3-starter.c starter
#include <stdio.h>

int main(void)
{
    int i = 1;

    while (i < 10) {
        int sum = 0;
        sum += i;
    }
    i++;

    printf("Sum: %d\n", sum);
    return 0;
}
```

::: hint
Does `i` ever change inside the loop?
:::

::: hint
Which value of `i` is the last one that is added? And where does `sum` have to be declared, so that it survives all iterations?
:::

::: solution
```c file=ex3.c
#include <stdio.h>

int main(void)
{
    int i = 1;
    int sum = 0;

    while (i <= 10) {
        sum += i;
        i++;
    }

    printf("Sum: %d\n", sum);
    return 0;
}
```

```output for=ex3.c
Sum: 55
```

The three mistakes: the step stood after the loop; `sum` was declared inside, so it began again each time and did not exist after the loop; and `<` left out the 10.
:::
:::

::: exercise 4 From an empty file
Write a guessing game, `ex4.c`. The secret number is 42, fixed in the program. The user guesses until the number is found. After each guess, the program says `Too small.` or `Too large.` At the end, it prints the number of guesses:

```
Guess: 50
Too large.
Guess: 30
Too small.
Guess: 42
Found after 3 guesses.
```

If the input is not a number, the program ends with `Goodbye.` and returns 1.

::: hint
The question must come at least once. Which kind of loop fits?
:::

::: hint
Inside the loop: ask, read with a check, count, and compare. The loop goes on as long as the guess is not the secret number.
:::

::: solution
```c file=ex4.c input="50\n30\n42\n"
#include <stdio.h>

int main(void)
{
    int secret = 42;
    int guess = 0;
    int count = 0;

    do {
        printf("Guess: ");
        if (scanf("%d", &guess) != 1) {
            printf("Goodbye.\n");
            return 1;
        }
        count++;

        if (guess < secret) {
            printf("Too small.\n");
        } else if (guess > secret) {
            printf("Too large.\n");
        }
    } while (guess != secret);

    printf("Found after %d guesses.\n", count);
    return 0;
}
```

```output for=ex4.c
Guess: 50
Too large.
Guess: 30
Too small.
Guess: 42
Found after 3 guesses.
```

```output for=ex4.c input="7\nstop\n" exit=1
Guess: 7
Too small.
Guess: stop
Goodbye.
```

If you play it yourself, always guess the middle of what is still possible. For numbers from 1 to 100, you never need more than 7 guesses.
:::
:::

::: challenge 5 An algorithm that is 2300 years old
What is the largest number that divides both 1071 and 462 exactly? The Greek mathematician Euclid described a way to find it, and it is still used today:

1. Divide the first number by the second one, and take the remainder.
2. Now the second number takes the place of the first one, and the remainder takes the place of the second one.
3. Repeat this until the second number is 0. Then the first number is the answer.

Write a program that reads two positive numbers, prints each step, and then the result. [Trace the steps](01-07-how-to-think-through-a-problem.md) with 1071 and 462 on paper first.

```
Two numbers: 1071 462
1071 462
462 147
147 21
21 0
Result: 21
```

If the input is wrong, or if one of the numbers is less than 1, print `Two positive numbers, please.` and return 1.

::: hint
In each iteration, you need a third variable for the remainder. Print `a` and `b` at the beginning of the body, and once more after the loop. (Two numbers at once: `scanf("%d %d", &a, &b)` hands back 2 if both could be read.)
:::

::: hint
`int rest = a % b;`, then `a = b;`, and then `b = rest;`. The loop runs as long as `b` is not 0, so you never divide by 0.
:::

::: solution
```c file=ex5.c input="1071 462\n"
#include <stdio.h>

int main(void)
{
    int a = 0;
    int b = 0;

    printf("Two numbers: ");
    if (scanf("%d %d", &a, &b) != 2 || a < 1 || b < 1) {
        printf("Two positive numbers, please.\n");
        return 1;
    }

    printf("%d %d\n", a, b);
    while (b != 0) {
        int rest = a % b;
        a = b;
        b = rest;
        printf("%d %d\n", a, b);
    }

    printf("Result: %d\n", a);
    return 0;
}
```

```output for=ex5.c
Two numbers: 1071 462
1071 462
462 147
147 21
21 0
Result: 21
```

```output for=ex5.c input="12 0\n" exit=1
Two numbers: 12 0
Two positive numbers, please.
```
:::
:::

## Quiz [Core]

```quiz
Q: What is the difference between `while` and `do ... while`?
- [ ] `do` is for numbers, and `while` for texts :: Both work with any condition.
- [x] With `do`, the body runs at least once :: Yes. The condition is tested only at the end.
- [ ] `do` is faster :: Speed is not the point.
why: `while` asks first and `do` acts first.

Q: `int n = 10; while (n > 0) { n -= 3; } printf("%d\n", n);` What is printed?
- [ ] 1 :: 1 is still greater than 0, so there is one more iteration.
- [ ] 0 :: The values are 10, 7, 4, 1, -2. There is no 0.
- [x] -2 :: Yes. It is the first value for which the condition is false.
why: After the loop, the condition is false. That tells you something about `n`, but trace it to be sure.

Q: A loop does not end. What is the first thing you look for?
- [ ] Whether the program has enough memory :: That has nothing to do with it.
- [x] Whether something in the body changes a variable of the condition :: Yes. If nothing changes, the answer never changes.
- [ ] Whether there are too many `printf`s :: They make it slower, but not endless.
why: Start, condition, step. In endless loops, the step is usually missing or wrong.

Q: Why must a program throw away the rest of the line after a wrong input?
- [ ] To save memory :: A few characters do not matter.
- [x] Because the next `scanf` would find the same wrong characters again :: Yes. They wait at the front of the queue.
- [ ] Because `scanf` prints them again :: `scanf` prints nothing.
why: `scanf` takes only what fits and leaves the rest.
```

## Summary [Core]

::: summary
- `while (condition) { ... }` repeats the block as long as the condition is true. It may run zero times.
- `do { ... } while (condition);` runs at least once. Here the semicolon is needed.
- Every loop needs a start, a condition and a step. Without a step, it never ends.
- After a wrong input, throw away the rest of the line before you ask again.
- Ctrl+C stops a program that hangs.

| To do this | Write this |
|---|---|
| repeat while something is true | `while (n > 0) { ... n--; }` |
| at least once | `do { ... } while (n != 0);` |
| add up | `total = 0` before the loop, `total += x;` in it |
| read one character | `int c = getchar();` |
| skip the rest of the line | `while (c != '\n' && c != EOF) { c = getchar(); }` |
| repeat for ever | `while (true) { ... }` |
:::

In many loops, you simply count: start at 1, go up to 10, add 1 each time. The three parts of such a loop are spread over three places. C has a loop that brings them together in one line, and it is the topic of the next chapter.
