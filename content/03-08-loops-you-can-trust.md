# Loops you can trust

Here is a puzzle. This program multiplies 13 by 24, but nowhere in it stands `13 * 24` or `a * b`. It only doubles, halves and adds:

```c file=egypt.c
#include <stdio.h>

int main(void)
{
    int a = 13;
    int b = 24;
    int result = 0;

    while (a > 0) {
        if (a % 2 == 1) {
            result += b;
        }
        a /= 2;
        b *= 2;
    }

    printf("%d\n", result);
    return 0;
}
```

```output for=egypt.c
312
```

13 x 24 is 312, so it is right this time. But is it right for *all* numbers? You could try a hundred examples, and the next one could still be wrong. Is there a way to be sure?

There is. It takes one good question, and it works for every loop. This chapter teaches you to ask it.

::: goals
- Find out what stays true in a loop, although the values change
- Show that a loop ends
- Test a loop with a few well-chosen values instead of many
- Read a `goto`, and know the few cases in which it helps
:::

## What stays the same? [Core]

Trace the program and watch all three variables. They change all the time:

```step-through for=egypt.c vars="a, b, result"
9 | Before the first iteration. | a = 13 ; b = 24 ; result = 0
9 | 13 was odd, so 24 was added. | a = 6 ; b = 48 ; result = 24
9 | 6 was even. | a = 3 ; b = 96 ; result = 24
9 | 3 was odd, so 96 was added. | a = 1 ; b = 192 ; result = 120
9 | 1 was odd. `a` is 0, and the loop ends. | a = 0 ; b = 384 ; result = 312
```

The product of `a` and `b` gets smaller in some rows, and `result` gets larger. Is there a connection? Calculate `a * b + result` for each row:

| `a` | `b` | `result` | `a * b + result` |
|---|---|---|---|
| 13 | 24 | 0 | 312 + 0 = 312 |
| 6 | 48 | 24 | 288 + 24 = 312 |
| 3 | 96 | 24 | 288 + 24 = 312 |
| 1 | 192 | 120 | 192 + 120 = 312 |
| 0 | 384 | 312 | 0 + 312 = **312** |

The single values change, but one sentence is true in every row: **`a * b + result` is 312.** Such a sentence, *one that is true before the first iteration and after every iteration*, is called a **loop invariant**. "Invariant" means "not changing". ("After every iteration" is the moment at which the condition is tested again.)

With it, the puzzle is solved. At the end, `a` is 0. So `0 * b + result` is still 312, and `result` must be the product. That does not depend on the numbers 13 and 24. It is true for all numbers, as long as `a` does not begin below 0 and no value becomes too large for an `int`.

::: mental-model Moving water between buckets
You pour water from one bucket into another, cup by cup. The amount in each bucket changes with every cup. But the water in both buckets *together* is always the same. When the first one is empty, you know what is in the second one, without measuring.

The invariant is the sentence "together, it is always the same". The loop is the pouring.

**Where this breaks down:** water cannot disappear by itself. A value in a program can, if somebody makes a mistake in the body. That is exactly why you check the invariant.
:::

### How to check it

You do not need higher mathematics. Three questions are enough:

1. **Start:** is it true before the first iteration?
2. **Keep:** if it is true at the beginning of an iteration, is it still true at the end?
3. **End:** when the condition is false, does it tell you what you want to know?

For `egypt.c`, the second question is the interesting one. There are two cases:

- **`a` is even**, for example 6 x 48. Half of `a` and twice `b` give 3 x 96. Both are 288. The product stays the same, and `result` does not change.
- **`a` is odd**, for example 13 x 24 = 312. Half of 13 is 6.5, but with whole numbers, it is 6. So 6 x 48 is only 288, and 24 are missing. That is exactly one old `b`. But before that, the `if` has added this `b` to `result`. So nothing is lost: 288 + 24 = 312.

How does one find such a sentence? Ask what the finished result consists of. In most loops, it is "the part that is done" and "the part that is still to do", and together they are always the whole. Here, `result` is done, and `a * b` is still to do.

## An invariant for everyday loops [Core]

Most loops are simpler, and so are their invariants. Here is the sum from [the chapter on `for`](03-06-counting-with-for.md), with the invariant as a comment:

```c file=sum.c
#include <stdio.h>

int main(void)
{
    int n = 100;
    int total = 0;

    for (int i = 1; i <= n; i++) {
        /* total is the sum of all numbers before i */
        total += i;
    }

    printf("%d\n", total);
    return 0;
}
```

```output for=sum.c
5050
```

- **Start:** `i` is 1. There are no numbers before it, and `total` is 0. True.
- **Keep:** the body adds `i`, and then `i` moves on by one. So `total` again has everything before `i`. True.
- **End:** the loop ends when `i` is `n + 1`. So `total` is the sum of all numbers up to `n`. That is what we wanted.

Now see how the invariant finds mistakes. What if somebody starts with `total = 1`? Then the first question gives "no". What if they write `i < n`? Then the loop ends when `i` is `n`, and `total` has only the numbers *before* `n`. The third question gives "no".

You do not have to write a proof for each loop. But when a loop does not work, or when you are not sure about `<` and `<=`, ask: **"What is true each time I arrive at the top of the loop?"** If you can say it in one sentence, you have understood your loop. If you cannot, that is where the mistake is.

These sentences come up again and again:

| Loop | Invariant |
|---|---|
| sum | `total` is the sum of everything I have seen so far |
| count | `count` says how many fitting values I have seen so far |
| largest value | `largest` is the largest value I have seen so far |
| search | what I am looking for is not among the ones I have seen so far |

```quiz
Q: A loop looks for the largest of ten numbers, which may be negative. Its invariant is "`largest` is the largest number so far". Somebody starts with `largest = 0`. What goes wrong?
- [x] The invariant is not true at the start :: Yes. No number has been seen, and 0 may not be among them at all. Start with the first number.
- [ ] Nothing. 0 is the smallest number :: There are negative numbers. For -5, -3 and -8, the result would be 0.
- [ ] The loop never ends :: The start value of `largest` has nothing to do with that.
why: For a sum, 0 is right, because the sum of no numbers is 0. But no numbers have no largest one. You found this mistake by tracing in Part 1, and the invariant shows it at the first question.
```

## Does it end? [Core]

A loop may do the right thing and still run for ever. So there is a fourth question: **what gets smaller in each iteration and cannot get smaller for ever?**

- In `egypt.c`, it is `a`. It is a whole number, it gets smaller each time because it is halved, and at 0 the loop ends.
- In a loop that counts up to `n`, it is the distance `n - i`.
- In [the algorithm of Euclid](03-05-repeating-with-while.md), it is the second number. In each iteration, it is replaced by the remainder, and a remainder is always smaller than the number you divide by.

If you find such a number, the loop ends. If you do not find one, look closely. The music player from the chapter on `while` hung because in one single case, nothing got smaller.

There is a famous loop for which nobody knows the answer:

```c file=collatz.c input="27\n"
#include <stdio.h>

int main(void)
{
    int n = 0;
    int steps = 0;

    printf("Start: ");
    if (scanf("%d", &n) != 1 || n < 1 || n > 1000) {
        return 1;
    }

    while (n != 1) {
        if (n % 2 == 0) {
            n /= 2;
        } else {
            n = 3 * n + 1;
        }
        steps++;
    }
    printf("%d steps\n", steps);
    return 0;
}
```

```output for=collatz.c
Start: 27
111 steps
```

If the number is even, halve it. If it is odd, multiply it by 3 and add 1. The value goes up and down many times, and for every number that anybody has ever tried, it arrives at 1 in the end. But since the 1930s, no one has been able to prove that this is so for *all* numbers. It is called the Collatz problem. The loop has only a few lines, and mathematics has no answer.

## Zero, one, many [Core]

You cannot test everything, but you can choose well. For nearly every loop, these cases find most of the mistakes:

| Case | Question |
|---|---|
| **zero** iterations | what if there is nothing to do? |
| **one** iteration | do start and end fit together? |
| **many** iterations | does the normal case work? |
| the **limit** | the last value for which the loop still has to work, and the first one after it |

For `egypt.c`: `a` equal to 0 gives 0, and that is right. `a` equal to 1 gives `b`. Then two or three normal cases, with an even and an odd `a`. And the limit? `b` is doubled in each iteration, also in the last one, where nobody needs it any more. So for large numbers, `b` can overflow, even if the result itself would still fit into an `int`.

So this is the whole way to a loop that you can trust:

```flow alt="Say the invariant in one sentence. Is it true at the start, is it kept, and does it give the result at the end? No: repair the loop, and begin again. Yes: does something get smaller each time? No: repair the loop. Yes: test it with zero, one, many and the limit."
Say the invariant in one sentence -> Start, keep and end: all right? -no-> Repair the loop -> Say the invariant in one sentence
Start, keep and end: all right? -yes-> Does something get smaller each time? -no-> It may never end: repair it [bad]
Does something get smaller each time? -yes-> Test it with zero, one, many and the limit [good]
```

::: bug-story Nine years in a library
How do you find a name in a long sorted list? Look in the middle. If the name you want comes earlier, throw away the second half, otherwise the first half. Then look in the middle of what is left, and so on. This is called *binary search*, and it is a loop of about ten lines.

Java is another programming language. It has a standard library, too, and binary search is in it, so countless programs use it. Joshua Bloch had written it. In 2006, he reported a mistake in his own loop. It had been there for about nine years. The same mistake was in a well-known book about programming, and the author of that book had even *proved* with an invariant that the loop is correct.

The mistake is in the calculation of the middle, `(low + high) / 2`. The entries of the list are numbered. `low` and `high` are the numbers of the first and the last entry that are left. If the list has more than a billion entries, both can be larger than a billion, and their sum does not fit into an `int`. The "middle" becomes a negative number, and the program looks for an entry that does not exist, and crashes. You know this from [the exercise about the middle](02-08-when-c-makes-no-promise.md).

How can a proof be wrong? The proof used the numbers of mathematics, which have no limit. An `int` has one. So check the invariant, *and* think about the limits of the types.
:::

::: in-firmware Loops with a time limit
"Wait until the sensor is ready" is a loop that may never end, because a sensor can be broken. Nothing in it gets smaller. So firmware adds something that does. Here, `tries` starts, for example, with 1000, and in each iteration, the program asks the sensor and stores the answer in the `bool` variable `ready`:

`while (!ready && tries > 0) { ready = ask_sensor(); tries--; }`

After the loop, the program must find out *why* it ended. Did the sensor answer, or did the tries run out? Such a limit is called a *timeout*. In safety rules for cars, every loop needs a limit that can be named in advance.
:::

## Mistakes everyone makes [Core]

::: mistake Every second value is lost
```c file=last-lost.c broken input="4 9 7 0\n"
#include <stdio.h>

int main(void)
{
    int number = 0;
    int largest = 0;

    printf("Positive numbers, 0 to stop: ");
    while (scanf("%d", &number) == 1 && number != 0) {
        if (number > largest) {
            largest = number;
        }
        number = 0;
        if (scanf("%d", &number) != 1 || number == 0) {
            break;
        }
    }
    printf("largest: %d\n", largest);
    return 0;
}
```

```output for=last-lost.c
Positive numbers, 0 to stop: 4 9 7 0
largest: 7
```

**What you see:** 7, although 9 was among the numbers.

**Why:** the loop reads at two places. The second number of each pair is read, but nobody looks at it. The invariant "`largest` is the largest number I have seen so far" is broken by the second `scanf`.

**Fixed:** read at exactly one place, here in the condition, and remove the lines from `number = 0;` to the end of the second `if`.

**How to avoid it:** say the invariant, and then go through the body statement by statement. After which one is it no longer true, and which one makes it true again?
:::

::: mistake Testing only the middle
```c file=stars.c broken
#include <stdio.h>

int main(void)
{
    int n = 0;

    do {
        printf("*");
        n--;
    } while (n > 0);
    printf("|\n");
    return 0;
}
```

```output for=stars.c
*|
```

**What you see:** one star, although `n` is 0. If you change the first line to `int n = 5;`, the program is right, and also for 1 and 2.

**Why:** a `do` loop always runs once. Nobody tried zero.

**Fixed:** a `while` loop in place of the `do` loop: `while (n > 0) { printf("*"); n--; }`

**How to avoid it:** always test zero first. It is the quickest test, and it finds the most.
:::

Some shorter ones:

- **Explaining the loop by repeating the code.** "It adds `i` to `total`" is not an invariant. "`total` is the sum of the numbers before `i`" is one.
- **Repairing by trial and error.** Changing `<` to `<=` until the test is right often breaks another case. First say what should be true.
- **Changing the variable of the condition in many places.** The fewer places there are, the easier it is to see that the loop ends.

::: wondering
**Do professional programmers really think about invariants?** Not for each simple loop, and most do not use the word. But nearly all of them ask themselves "what do I know at this point?" For difficult loops, such as sorting and searching, the invariant is the best tool there is.

**Should I write the invariant as a comment?** For a loop that is not obvious, yes. It is one of the most useful comments you can write, because it says what the code cannot say.

**Can the computer check the invariant?** Yes, while the program runs. In [Part 4](04-04-small-functions-and-assert.md), you will learn `assert`, which stops the program as soon as a statement is not true.
:::

::: tip One sentence before the loop
Before you write a loop, complete this sentence: "Each time I arrive at the top, it is true that ..." Then the start values, the condition and the body nearly write themselves.
:::

::: fun-fact More than 3,000 years old
The method from the beginning of this chapter was used in ancient Egypt. It is found on the Rhind papyrus, which is about 3,500 years old and is kept in the British Museum in London. The Egyptian writers did not have to learn by heart what 7 x 8 is. They wrote down 1, 2, 4, 8 and so on, and beside it the doubled numbers. Then they added the right ones. It is the same method, only written in another way.

Today, small processors without a circuit for multiplication do it in nearly the same way. Halving and doubling is easy for them: in binary, it only moves all the bits by one place.
:::

## goto [Deeper]

C has one more way to jump: `goto`. It jumps to a *label* in the same function. A label is a name followed by a colon, such as `again:`, and it stands in front of a statement. You can build loops with it:

```c file=goto-loop.c
#include <stdio.h>

int main(void)
{
    int n = 3;

again:
    printf("%d\n", n);
    n--;
    if (n > 0) {
        goto again;
    }
    return 0;
}
```

```output for=goto-loop.c
3
2
1
```

But you should not. A `while` tells the reader at once: here is a loop, this is its condition, and there it ends. With `goto`, all of this has to be found out. And if many jumps go up and down and across each other, nobody can say any more what is true at which place. Such programs are called *spaghetti code*, because everything is tangled up as on a plate of spaghetti.

There are two cases in which experienced C programmers do use it, always *forwards*. One is to get out of several nested loops at once:

```c file=goto-out.c
#include <stdio.h>

int main(void)
{
    for (int row = 1; row <= 9; row++) {
        for (int column = 1; column <= 9; column++) {
            if (row * column == 42) {
                printf("%d x %d\n", row, column);
                goto found;
            }
        }
    }
    printf("nothing found\n");

found:
    printf("end\n");
    return 0;
}
```

```output for=goto-out.c
6 x 7
end
```

The other one is cleaning up after an error, when a program has opened several files, for example, and has to close them all. You will see it in [Part 20](20-01-error-handling.md), and very often in the source code of Linux.

`goto` cannot leave a function. And it should not jump over a line such as `int n = 5;`, because then `n` would exist, but without its value. As a rule: if you are not sure whether you need it, you do not.

::: fun-fact A headline that became famous
In 1968, the Dutch computer scientist Edsger Dijkstra sent a short text to a journal. He explained why programs with many `goto`s are hard to understand. His own title was modest: "A Case Against the Goto Statement". The editor, Niklaus Wirth, gave it a stronger one: "Go To Statement Considered Harmful".

It started a long argument, and since then, hundreds of articles have been called "... Considered Harmful". One of them, in 1987, had the title "'GOTO Considered Harmful' Considered Harmful".
:::

## Duff's device [Expert]

In [the chapter on `switch`](03-04-choosing-with-switch.md), you read that a `case` is only a label, and that it may stand inside of other statements. In 1983, Tom Duff, who worked at Lucasfilm, used this to make a loop faster.

The idea behind it is *loop unrolling*. Suppose that a small piece of work has to be done `count` times. If the body does it four times in a row, the condition has to be tested only a quarter as often. But what if `count` cannot be divided by 4? Then one round has to be shorter. Duff let a `switch` jump into the *middle* of the body for the first round. (His version did the work eight times in the body.)

```c file=duff.c
#include <stdio.h>

int main(void)
{
    int count = 10;
    int rounds = (count + 3) / 4;
    int done = 0;

    switch (count % 4) {
    case 0:
        do {
            done++;
            /* fall through */
    case 3:
            done++;
            /* fall through */
    case 2:
            done++;
            /* fall through */
    case 1:
            done++;
            rounds--;
        } while (rounds > 0);
        break;
    default:
        break;
    }

    printf("%d\n", done);
    return 0;
}
```

```output for=duff.c
10
```

Follow it for 10:

1. `rounds` is (10 + 3) / 4 = 3. (The + 3 makes sure that a round that is not full is counted, too.)
2. `10 % 4` is 2, so the `switch` jumps to `case 2`, into the middle of the `do` loop. From there, two pieces of work are done.
3. At `while (rounds > 0)`, the program jumps back to the `do`, as in every loop. The `case` labels are only labels now, and it walks past them. So the second and the third round do four pieces each.
4. Together, that is 2 + 4 + 4 = 10.

It works only if `count` is greater than 0. For 0, it would do four pieces of work. So the caller has to test for zero before.

It looks impossible, but it is correct C. It is a good test of whether you have understood labels. Do not use it. Compilers unroll loops by themselves today, usually better than a person, and a strange construction like this one can even prevent them from doing it.

## Exercises [Core]

Save your answers in `my-work/03-08/`, and check them from there with
`python3 ../../tools/try.py 03-08 1`.

::: exercise 1 Predict, then change
Trace this program with a table for `i`, `x` and `y`. What is always true about `x + y`? With that, predict the output without tracing to the end.

```c file=ex1-start.c
#include <stdio.h>

int main(void)
{
    int x = 100;
    int y = 0;

    for (int i = 1; i <= 7; i++) {
        x -= i;
        y += i;
    }

    printf("%d\n", x + y);
    return 0;
}
```

```output for=ex1-start.c predict
100
```

Save it as `ex1.c`. Change one line of the body so that `x + y` becomes smaller by 1 in each iteration. Predict the new result before you run it, and check it with the solution.

::: hint
What is the sum before the loop? How much does one iteration take away from `x`, and how much does it give to `y`?
:::

::: hint
If `y` gets one less than `x` gives away, 1 is lost each time.
:::

::: solution
```c file=ex1.c
#include <stdio.h>

int main(void)
{
    int x = 100;
    int y = 0;

    for (int i = 1; i <= 7; i++) {
        x -= i;
        y += i - 1;
    }

    printf("%d\n", x + y);
    return 0;
}
```

```output for=ex1.c
93
```

After `k` iterations, `x + y` is `100 - k`. That is the new invariant.
:::
:::

::: exercise 2 Complete the power
This program should work out `base` to the power of `exponent`. That means: write down `base` as often as `exponent` says, and multiply all of them. 2 to the power of 10 is ten times the 2, multiplied: 1024. Save it as `ex2.c`, and add the loop. Your loop needs a counter `i`. First decide with which value `i` begins, and complete the sentence in the comment so that it is true for this value. (Use small numbers: the result has to fit into an `int`.)

```c file=ex2-starter.c starter input="2 10\n"
#include <stdio.h>

int main(void)
{
    int base = 0;
    int exponent = 0;

    printf("Base and exponent: ");
    if (scanf("%d %d", &base, &exponent) != 2 || exponent < 0) {
        return 1;
    }

    /* Invariant: before iteration i, result is base to the power of ... */
    int result = 1;

    printf("%d\n", result);
    return 0;
}
```

Test it with an exponent of 0 and of 1 as well. (Every number to the power of 0 is 1.)

::: hint
How often does the loop have to run?
:::

::: hint
A `for` loop that runs exactly `exponent` times, with one multiplication in its body.
:::

::: solution
```c file=ex2.c input="2 10\n"
#include <stdio.h>

int main(void)
{
    int base = 0;
    int exponent = 0;

    printf("Base and exponent: ");
    if (scanf("%d %d", &base, &exponent) != 2 || exponent < 0) {
        return 1;
    }

    /* Invariant: before iteration i, result is base to the power of i */
    int result = 1;
    for (int i = 0; i < exponent; i++) {
        result *= base;
    }

    printf("%d\n", result);
    return 0;
}
```

```output for=ex2.c
Base and exponent: 2 10
1024
```

```output for=ex2.c input="7 0\n"
Base and exponent: 7 0
1
```

```output for=ex2.c input="5 1\n"
Base and exponent: 5 1
5
```

The loop ends when `i` is equal to `exponent`. Then the invariant says exactly what we want.
:::
:::

::: exercise 3 Repair the coldest day
This program reads five temperatures and should print the lowest one and on which day it was. For the input shown, that is `-3 on day 2`. It has three mistakes. Say the invariant first, and check start, keep and end. Save it as `ex3.c`.

```c file=ex3-starter.c starter input="4 -3 7 0 2\n"
#include <stdio.h>

int main(void)
{
    int lowest = 0;
    int lowest_day = 0;

    printf("Five temperatures: ");
    for (int day = 1; day < 5; day++) {
        int temperature = 0;

        if (scanf("%d", &temperature) != 1) {
            return 1;
        }
        if (temperature < lowest) {
            lowest = temperature;
        }
        lowest_day = day;
    }

    printf("%d on day %d\n", lowest, lowest_day);
    return 0;
}
```

::: hint
The invariant: "`lowest` is the lowest temperature so far, and `lowest_day` is its day." Is it true after the first iteration for the input `4 5 6 7 8`?
:::

::: hint
In the first iteration, there is nothing to compare with. The condition can say so: `day == 1 || temperature < lowest`. When does `lowest_day` have to change? And how many days does the loop read?
:::

::: solution
```c file=ex3.c input="4 -3 7 0 2\n"
#include <stdio.h>

int main(void)
{
    int lowest = 0;
    int lowest_day = 0;

    printf("Five temperatures: ");
    for (int day = 1; day <= 5; day++) {
        int temperature = 0;

        if (scanf("%d", &temperature) != 1) {
            return 1;
        }
        if (day == 1 || temperature < lowest) {
            lowest = temperature;
            lowest_day = day;
        }
    }

    printf("%d on day %d\n", lowest, lowest_day);
    return 0;
}
```

```output for=ex3.c
Five temperatures: 4 -3 7 0 2
-3 on day 2
```

```output for=ex3.c input="14 15 13 16 12\n"
Five temperatures: 14 15 13 16 12
12 on day 5
```
:::
:::

::: exercise 4 From an empty file
The *digit sum* of a number is the sum of its digits. For 2047, it is 2 + 0 + 4 + 7 = 13. Write a program `ex4.c` that reads a number that is not negative, and prints its digit sum:

```
Number: 2047
Digit sum: 13
```

For a wrong or a negative input, it prints `Wrong input.` and returns 1. Write the invariant as a comment above the loop. Test 0, a number with one digit, and one with many digits.

::: hint
`number % 10` is the last digit, and `number / 10` removes it.
:::

::: hint
The invariant: "`sum` is the sum of the digits that I have already removed." When is the loop finished? What gets smaller?
:::

::: solution
```c file=ex4.c input="2047\n"
#include <stdio.h>

int main(void)
{
    int number = 0;
    int sum = 0;

    printf("Number: ");
    if (scanf("%d", &number) != 1 || number < 0) {
        printf("Wrong input.\n");
        return 1;
    }

    /* Invariant: sum is the sum of all digits that have been removed */
    while (number > 0) {
        sum += number % 10;
        number /= 10;
    }

    printf("Digit sum: %d\n", sum);
    return 0;
}
```

```output for=ex4.c
Number: 2047
Digit sum: 13
```

```output for=ex4.c input="0\n"
Number: 0
Digit sum: 0
```

```output for=ex4.c input="-5\n" exit=1
Number: -5
Wrong input.
```
:::
:::

::: challenge 5 The quick power
Exercise 2 needs a million multiplications for an exponent of a million. The idea of the Egyptians does it in about twenty steps. (Such results are far too large for an `int`. But the method also works with other types, and with small numbers you can try it out.) It uses these two facts:

- If the exponent is even, multiply the base by itself, and halve the exponent: 3 to the power of 10 is 9 to the power of 5.
- If it is odd, multiply the result by the base once, and take 1 away from the exponent: 3 to the power of 5 is 3 times (3 to the power of 4).

The invariant is: `result` times (`base` to the power of `exponent`) is always the same. Write the program. It reads the base and the exponent and prints the values of all three variables at the top of each iteration, and then the result:

```
Base and exponent: 3 13
3 13 1
9 6 3
81 3 3
6561 1 243
1594323
```

Be careful with the last iteration: do not square the base if the exponent has become 0, because that value is no longer needed and may [overflow](02-08-when-c-makes-no-promise.md). For a wrong input or a negative exponent, return 1.

::: hint
Take `egypt.c` as your model. What was "add" becomes "multiply", and what was "double" becomes "square".
:::

::: hint
`result` begins with 1. In the body: print, then multiply if the exponent is odd, then halve the exponent, and then square the base if the exponent is still above 0.
:::

::: solution
```c file=ex5.c input="3 13\n"
#include <stdio.h>

int main(void)
{
    int base = 0;
    int exponent = 0;
    int result = 1;

    printf("Base and exponent: ");
    if (scanf("%d %d", &base, &exponent) != 2 || exponent < 0) {
        return 1;
    }

    /* Invariant: result * (base to the power of exponent) never changes */
    while (exponent > 0) {
        printf("%d %d %d\n", base, exponent, result);
        if (exponent % 2 == 1) {
            result *= base;
        }
        exponent /= 2;
        if (exponent > 0) {
            base *= base;
        }
    }

    printf("%d\n", result);
    return 0;
}
```

```output for=ex5.c
Base and exponent: 3 13
3 13 1
9 6 3
81 3 3
6561 1 243
1594323
```

```output for=ex5.c input="2 20\n"
Base and exponent: 2 20
2 20 1
4 10 1
16 5 1
256 2 16
65536 1 16
1048576
```

```output for=ex5.c input="9 0\n"
Base and exponent: 9 0
1
```

Programs that protect connections on the internet work out powers with exponents of hundreds of digits. Without this trick, that would be impossible.
:::
:::

## Quiz [Core]

```quiz
Q: What is a loop invariant?
- [x] A statement that is true before the first iteration and after each one :: Yes. At the end, it tells you what the loop has achieved.
- [ ] A variable that does not change in the loop :: It is a *statement*. The variables in it may all change.
- [ ] The condition of the loop :: The condition is false at the end. The invariant is still true.
why: The values change, and the relation between them stays.

Q: How do you show that a loop ends?
- [x] Find something that gets smaller in each iteration and cannot do so for ever :: Yes, for example the distance to the limit.
- [ ] Run it with many values :: Then you know it for those values. The Zune ran for years before it met the wrong day.
- [ ] Look whether there is a `break` :: A `break` helps only if the program really gets there.
why: A whole number that gets smaller each time arrives at 0 at some point.

Q: You have time for only three tests of a loop. Which ones?
- [ ] 10, 20 and 30 iterations :: These are three times the same case.
- [x] Zero iterations, one, and a normal case :: Yes. Most mistakes are at the ends.
- [ ] The three largest values that you can think of :: One of them is a good idea, but the small cases find more.
why: Zero, one, many. Then the limits.

Q: When is `goto` acceptable in C?
- [x] In rare cases, such as leaving several nested loops, and only forwards :: Yes. In nearly all other cases, there is something clearer.
- [ ] For every loop, because it is the fastest :: Compilers make the same code from `while`, and people can read that.
- [ ] Never. It is not part of C17 :: It is part of all versions of C.
why: The problem of `goto` is not the computer. It is the reader.
```

## Summary [Core]

::: summary
- An invariant is a statement that is true each time you arrive at the top of a loop.
- Check it three times: at the start, over one iteration, and at the end.
- A loop ends if something gets smaller in each iteration and cannot do so for ever.
- Test zero, one, many, and the limits.
- `goto` jumps to a label. Use it rarely, and only forwards.

| Before you trust a loop, ask | Example |
|---|---|
| what is always true at the top? | `total` is the sum so far |
| is it true before the first iteration? | nothing seen, `total` is 0 |
| what do I know when it ends? | everything has been seen |
| what gets smaller? | the numbers that are left |
| what about zero? | the body does not run, and the result is still right |
:::

You can now decide, repeat, read input and check your loops. That is enough to build something real. In the wrap-up of this part, your thermostat comes to life.
