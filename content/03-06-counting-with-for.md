# Counting with for

In 45 BC, Julius Caesar gave the Romans a new calendar. It had a simple rule: one extra day in every fourth year. Such a year is called a leap year. But soon the calendar no longer fitted the seasons. The priests who looked after it put in the extra day in every *third* year.

According to an ancient writer, the reason was the way in which the Romans counted. When they counted from one thing to the next, they counted both ends: the first one *and* the last one. So "every fourth year" meant this to them:

| Year | 1 | 2 | 3 | 4 | 5 |
|---|---|---|---|---|---|
| What Caesar meant | leap year | | | | leap year |
| How the priests counted | "one": leap year | "two" | "three" | "four": leap year | |

With the leap year at "four", they began to count again: "one". So from one leap year to the next, there were only three steps, not four. After 36 years, the priests had put in 12 extra days, and only 9 would have been right. So the next emperor, Augustus, had to leave out the extra day for several years, until the calendar was right again.

Counting is harder than it looks. In this chapter, you get a loop that is made for counting, and a method for getting the ends right, so that you do better than the priests.

::: goals
- Write a loop that counts up, down or in steps
- Say exactly how often a loop runs, without trying it
- Avoid the off-by-one error at both ends
- Choose between `for`, `while` and `do`
:::

## Three parts in one line [Core]

These two loops do the same. The first one is a `while`, as you know it:

```c file=with-while.c
#include <stdio.h>

int main(void)
{
    int i = 1;
    while (i <= 5) {
        printf("%d ", i);
        i++;
    }
    printf("\n");
    return 0;
}
```

```output for=with-while.c
1 2 3 4 5
```

```c file=with-for.c
#include <stdio.h>

int main(void)
{
    for (int i = 1; i <= 5; i++) {
        printf("%d ", i);
    }
    printf("\n");
    return 0;
}
```

```output for=with-for.c
1 2 3 4 5
```

You know the three parts of a loop: start, condition and step. A `for` loop has all three in one line, between round brackets and separated by semicolons. This is called the *head* of the loop:

| Part | In the example | When it happens |
|---|---|---|
| **start** | `int i = 1` | once, before everything else |
| **condition** | `i <= 5` | before each iteration |
| **step** | `i++` | after each iteration |

The order is important, and it is not the order on the page. The step stands at the top, but it runs at the *end* of each iteration:

```flow alt="Start, then the condition. If it is true, the body runs, then the step, and then the condition again. If it is false, the loop ends."
Start: `int i = 1` -> Condition: is `i <= 5`? -yes-> The body: print `i` -> Step: `i++` -> Condition: is `i <= 5`?
Condition: is `i <= 5`? -no-> The loop ends
```

Here you can watch `i` in each iteration:

```step-through for=with-for.c vars="i"
6 | The first iteration. | i = 1
6 | `i++` has run, and the condition was true. | i = 2
6 |  | i = 3
6 |  | i = 4
6 | The last iteration. Then `i` becomes 6, and the condition is false. | i = 5
```

The name `i` is a tradition. It stands for "index", and for a simple counter, everybody understands it. If the number has a meaning, a real name is better: `for (int day = 1; day <= 31; day++)`.

A variable that is declared in the `for` line exists only in this loop. After the closing brace, it is gone. That is an advantage: nobody can use it by accident, and the next loop can have an `i` of its own.

```quiz
Q: In which order do the parts of `for (A; B; C) { D }` run, if there are two iterations?
- [x] A B D C B D C B :: Yes. Start, then twice condition, body and step, and at the end the condition that says no.
- [ ] A B C D B C D B :: The step C comes after the body D, not before it.
- [ ] A D B C D B C :: The condition is tested before the first iteration, too.
why: Start once. Then condition, body, step, and again from the condition.
```

## How often does it run? [Core]

You do not have to try it out. For loops that go up by 1, there are two common forms, and it pays to know them by heart:

| Form | Values of `i` | Iterations |
|---|---|---|
| `for (int i = 1; i <= n; i++)` | 1, 2, ..., n | n |
| `for (int i = 0; i < n; i++)` | 0, 1, ..., n - 1 | n |

Both run exactly `n` times. The first one counts like people, from 1 to n. The second one starts at 0 and stops *before* n. That looks strange now, but it is the usual form in C. You will see why in [the chapter on arrays](05-02-arrays.md).

**Do not mix the two.** `i = 0` with `<=` runs once too often, and `i = 1` with `<` once too few.

For all other loops, it is the fence again. Each value of the counter is a post, and each step is a gap. First find the first and the last value that the body really sees. Then count the gaps between them, and add 1:

| Loop | First and last value | Gaps | Iterations |
|---|---|---|---|
| `for (int i = 10; i <= 20; i++)` | 10 and 20 | 10 | 11 |
| `for (int i = 10; i < 20; i++)` | 10 and 19 | 9 | 10 |
| `for (int i = 10; i <= 30; i += 5)` | 10 and 30 | 20 / 5 = 4 | 5 |
| `for (int i = 0; i <= 22; i += 5)` | 0 and 20, because 25 is too large | 20 / 5 = 4 | 5 |
| `for (int i = 5; i > 0; i--)` | 5 and 1 | 4 | 5 |

If the step multiplies, as in `i *= 2`, there is no such formula. Write down the values and count them.

::: mental-model Seats in a row
Think of the values of `i` as numbered seats. `i <= 5` means "up to and including seat 5". `i < 5` means "everything in front of seat 5".

If the first seat has the number 1, `<= 5` gives you five seats. If the first seat has the number 0, `< 5` gives you five seats. It is the same row, only with other numbers on the chairs.

**Where this breaks down:** in a theatre, you can count the seats by looking. In a loop, you only see the first number and the condition, so you have to think about both ends.
:::

### Other directions and steps

The step can be anything that changes the variable:

```c file=steps.c
#include <stdio.h>

int main(void)
{
    for (int i = 5; i > 0; i--) {
        printf("%d ", i);
    }
    printf("\n");

    for (int i = 0; i <= 20; i += 5) {
        printf("%d ", i);
    }
    printf("\n");

    for (int i = 1; i < 1000; i *= 2) {
        printf("%d ", i);
    }
    printf("\n");

    for (char c = 'a'; c <= 'z'; c++) {
        printf("%c", c);
    }
    printf("\n");
    return 0;
}
```

```output for=steps.c
5 4 3 2 1
0 5 10 15 20
1 2 4 8 16 32 64 128 256 512
abcdefghijklmnopqrstuvwxyz
```

When you count down, the condition turns round as well: `i > 0` or `i >= 1`. With `i < 0`, the loop would not run at all.

## Loops that do something useful [Core]

A `for` loop gets its value from what you do with the counter. Here is a table:

```c file=table.c
#include <stdio.h>

int main(void)
{
    printf("  C     F\n");
    for (int celsius = 0; celsius <= 40; celsius += 10) {
        printf("%3d %5.1f\n", celsius, celsius * 9.0 / 5.0 + 32.0);
    }
    return 0;
}
```

```output for=table.c
  C     F
  0  32.0
 10  50.0
 20  68.0
 30  86.0
 40 104.0
```

And here, the loop collects something, as in [the last chapter](03-05-repeating-with-while.md). It adds up all numbers from 1 to 100:

```c file=gauss.c
#include <stdio.h>

int main(void)
{
    int total = 0;

    for (int i = 1; i <= 100; i++) {
        total += i;
    }

    printf("%d\n", total);
    return 0;
}
```

```output for=gauss.c
5050
```

You can also let the loop *count* how often something is true. Then there is an `if` in the body:

```c file=count-if.c
#include <stdio.h>

int main(void)
{
    int count = 0;

    for (int i = 1; i <= 100; i++) {
        if (i % 7 == 0) {
            count++;
        }
    }

    printf("%d numbers can be divided by 7.\n", count);
    return 0;
}
```

```output for=count-if.c
14 numbers can be divided by 7.
```

These three forms, *print each one*, *add up* and *count some*, are the building blocks of very many programs. You will use them again and again.

## Which loop? [Core]

Every `for` loop can be written as a `while`, and the other way round. So choose the one that tells the reader what you mean:

| Situation | Loop |
|---|---|
| you know the number of iterations, or you count something | `for` |
| you repeat until something happens, and nobody knows how long it takes | `while` |
| the body must run at least once | `do ... while` |

If you are not sure, ask: "Does this loop have a counter?" If yes, take `for`. The big advantage is that all three parts stand in one place, so you cannot forget the step.

## Mistakes everyone makes [Core]

::: mistake One iteration too many
```c file=too-many.c broken
#include <stdio.h>

int main(void)
{
    int days = 7;
    int stars = 0;

    for (int i = 0; i <= days; i++) {
        printf("*");
        stars++;
    }
    printf(" %d\n", stars);
    return 0;
}
```

```output for=too-many.c
******** 8
```

**What you see:** eight stars for seven days.

**Why:** the loop begins at 0 and goes up to *and including* 7. It takes the start of one form and the end of the other. From 0 to 7, there are eight values.

**Fixed:** `i < days`, or begin at 1.

**How to avoid it:** use one of the two forms from the table and never a mixture. If you are unsure, trace the loop for `days = 1`. It should run once.
:::

::: mistake A semicolon after for
```c file=semicolon.c broken
#include <stdio.h>

int main(void)
{
    for (int i = 1; i <= 3; i++); {
        printf("Hip hip hooray!\n");
    }
    return 0;
}
```

```output for=semicolon.c
Hip hip hooray!
```

```output for=semicolon.c tool=compiler
semicolon.c: In function ‘main’:
semicolon.c:5:5: warning: this ‘for’ clause does not guard... [-Wmisleading-indentation]
    5 |     for (int i = 1; i <= 3; i++); {
      |     ^~~
semicolon.c:5:35: note: ...this statement, but the latter is misleadingly indented as if it were guarded by the ‘for’
    5 |     for (int i = 1; i <= 3; i++); {
      |                                   ^
```

**Why:** a `;` on its own is a statement that does nothing. Here, it is the body of the loop. So the loop runs three times and does nothing. The block after it no longer belongs to the loop. It is an ordinary group of statements, and it runs once.

**Fixed:** `for (int i = 1; i <= 3; i++) {`

**How to avoid it:** there are two semicolons inside the round brackets, and none after the closing one.
:::

::: mistake Changing the counter in the body as well
```c file=twice.c broken
#include <stdio.h>

int main(void)
{
    for (int i = 1; i <= 6; i++) {
        printf("%d ", i);
        i++;
    }
    printf("\n");
    return 0;
}
```

```output for=twice.c
1 3 5
```

**What you see:** only every second number.

**Why:** `i` grows twice in each iteration, once in the body and once in the step.

**Fixed:** leave out the `i++` in the body. If you want steps of two, write `i += 2` at the top.

**How to avoid it:** in a `for` loop, only the head changes the counter. Then a reader who has read the head knows all its values.
:::

Some shorter ones:

- **Commas in place of semicolons**, `for (int i = 1, i <= 5, i++)`. GCC reports an error.
- **`i + 1` as the step.** It calculates and stores nothing, so the loop never ends. You need `i++` or `i += 1`. GCC warns you.
- **Using `i` after the loop.** If it was declared in the `for` line, it no longer exists there. GCC says `undeclared`.
- **A `double` as the counter**, such as `for (double x = 0.0; x <= 1.0; x += 0.1)`. The small errors add up, and it is hard to say whether the last value is reached. Count with an `int`: `for (int i = 0; i <= 10; i++) { double x = i / 10.0; ... }`.

::: wondering
**Why do programmers begin at 0?** It has to do with memory. If many values lie in a row in memory, the first one is 0 steps away from the beginning, and the second one is 1 step away. After Part 5, it will feel natural.

**Can the loop end in the middle?** Yes, with `break`, the same word as in a `switch`. It is in [the next chapter](03-07-nested-loops-break-continue.md).

**May the limit be calculated?** Yes. In `i < a + b`, the sum is worked out again before each iteration. If nothing in it changes, compilers usually notice that and do it only once.
:::

::: tip Say it aloud
Read the line aloud, and name the first and the last value: "for i from 1 up to and including 5". If you cannot name the last value at once, make the line simpler.
:::

::: fun-fact A schoolboy and the number 5050
There is a well-known story about the mathematician Carl Friedrich Gauss. When he was a small boy, his teacher told the class to add up the numbers from 1 to 100, so that there would be quiet for a while. He had the result at once. He had seen that 1 + 100, 2 + 99, 3 + 98 and so on always make 101. There are 50 such pairs, so 5050.

Nobody knows how much of the story is true, because it has been told in many versions. But the idea is right: `n * (n + 1) / 2` gives the result without a loop. A loop of a hundred steps is fast. Not needing the loop is faster.
:::

::: in-firmware Waiting by counting
On a chip, you will see loops that only count and do nothing else, to wait for a short time. It is a poor way. The compiler may notice that the loop has no effect and remove it, and then there is no waiting at all. And if the same program runs on a faster chip, the time is too short. For exact times, a chip has *timers*, which you will use in
[Part 17](17-03-timers.md).
:::

## Leaving parts out [Deeper]

All three parts are optional, but the two semicolons must stay. Without a condition, the loop runs for ever:

- `for (;;)` is an endless loop, just like `while (true)`. You will see it often in firmware. Some people read it aloud as "for ever".
- `for (; n > 0; n--)` uses a variable that already has a value.

You can also use two counters. The start then declares both, with a comma between them, as you know it from [declaring several variables](02-01-variables-and-int.md). And the step may consist of two parts, `low++` and `high--`, also with a comma. The two semicolons stay in their places. The first loop in this program walks from both ends towards the middle. The second one leaves out the start, because `n` has its value already. It divides `n` by 10 until only one digit is left, and each division takes away one digit. So it counts the digits:

```c file=both-ends.c
#include <stdio.h>

int main(void)
{
    for (int low = 1, high = 6; low < high; low++, high--) {
        printf("%d-%d ", low, high);
    }
    printf("\n");

    int n = 1000;
    int digits = 1;
    for (; n >= 10; n /= 10) {
        digits++;
    }
    printf("%d digits\n", digits);
    return 0;
}
```

```output for=both-ends.c
1-6 2-5 3-4
4 digits
```

Sometimes the head of the loop does all the work, and the body is empty. That is the one good use of a `;` on its own, the null statement. Here, `n` is doubled until it is at least 1000, and after the loop, it is 1024. Put the `;` on a line of its own, so that everybody sees that it is no accident:

```c
int n;
for (n = 1; n < 1000; n *= 2)
    ;
```

## Where the counter lives [Expert]

`for (int i = 0; ...)` came with C99. In older code, you see the declaration in front of the loop: `int i; for (i = 0; ...)`. Then `i` still exists after the loop, and it holds the first value for which the condition was false.

In C, you may declare another variable with the same name in the body: `for (int i = 0; i < 3; i++) { int i = 7; ... }`. Inside the body, `i` then means the new variable, and the counter cannot be reached. In C++, it is an error. It is a bad idea in both languages.

If the counter is an `int` and the limit is the largest possible `int`, `i <= limit` is always true, and `i++` overflows. If you really need that last value, write `if (i == limit) { break; }` at the end of the body. Used like this, `break` leaves the loop, and it is the topic of the next chapter.

## Exercises [Core]

Save your answers in `my-work/03-06/`, and check them from there with
`python3 ../../tools/try.py 03-06 1`.

::: exercise 1 Predict, then change
Write down what each loop prints. For the last one, only the number of iterations matters.

```c file=ex1-start.c
#include <stdio.h>

int main(void)
{
    for (int i = 0; i < 4; i++) {
        printf("%d ", i);
    }
    printf("\n");

    for (int i = 10; i >= 4; i -= 3) {
        printf("%d ", i);
    }
    printf("\n");

    int count = 0;
    for (int i = 15; i <= 25; i++) {
        count++;
    }
    printf("%d\n", count);
    return 0;
}
```

```output for=ex1-start.c predict
0 1 2 3
10 7 4
11
```

Save it as `ex1.c`, and change only the *heads* of the loops, so that the output is `1 2 3 4`, then `10 8 6 4`, and then 10.

::: hint
For the first loop, change the start and the condition. For the second one, only the step.
:::

::: hint
From 15 to 25 there are 11 numbers. Which small change makes it 10?
:::

::: solution
```c file=ex1.c
#include <stdio.h>

int main(void)
{
    for (int i = 1; i <= 4; i++) {
        printf("%d ", i);
    }
    printf("\n");

    for (int i = 10; i >= 4; i -= 2) {
        printf("%d ", i);
    }
    printf("\n");

    int count = 0;
    for (int i = 15; i < 25; i++) {
        count++;
    }
    printf("%d\n", count);
    return 0;
}
```

```output for=ex1.c
1 2 3 4
10 8 6 4
10
```
:::
:::

::: exercise 2 Complete the times table
The program reads a number and should print its times table from 1 to 10. Save it as `ex2.c`, and add the loop. In each line, the first two numbers take up 2 places each, and the result 3 places, as you see below.

```c file=ex2-starter.c starter input="7\n"
#include <stdio.h>

int main(void)
{
    int number = 0;

    printf("Number: ");
    if (scanf("%d", &number) != 1) {
        return 1;
    }

    return 0;
}
```

The first and the last line of the table for 7 are:

```
 1 x  7 =   7
10 x  7 =  70
```

::: hint
What changes from line to line? That is the counter.
:::

::: hint
The format string is `"%2d x %2d = %3d\n"`.
:::

::: solution
```c file=ex2.c input="7\n"
#include <stdio.h>

int main(void)
{
    int number = 0;

    printf("Number: ");
    if (scanf("%d", &number) != 1) {
        return 1;
    }

    for (int i = 1; i <= 10; i++) {
        printf("%2d x %2d = %3d\n", i, number, i * number);
    }
    return 0;
}
```

```output for=ex2.c
Number: 7
 1 x  7 =   7
 2 x  7 =  14
 3 x  7 =  21
 4 x  7 =  28
 5 x  7 =  35
 6 x  7 =  42
 7 x  7 =  49
 8 x  7 =  56
 9 x  7 =  63
10 x  7 =  70
```
:::
:::

::: exercise 3 Repair the product
This program should multiply the numbers from 1 to 5, 1 * 2 * 3 * 4 * 5, and print `5! = 120`. (In mathematics, this product is written `5!` and called "5 factorial".) It has three mistakes. Save it as `ex3.c`.

```c file=ex3-starter.c starter
#include <stdio.h>

int main(void)
{
    int product = 0;

    for (int i = 1; i < 5; i + 1) {
        product *= i;
    }

    printf("5! = %d\n", product);
    return 0;
}
```

::: hint
GCC warns about one of the mistakes. What is it that has no effect?
:::

::: hint
Trace `product`. With which value does it have to begin, so that a multiplication makes sense? And is the 5 included?
:::

::: solution
```c file=ex3.c
#include <stdio.h>

int main(void)
{
    int product = 1;

    for (int i = 1; i <= 5; i++) {
        product *= i;
    }

    printf("5! = %d\n", product);
    return 0;
}
```

```output for=ex3.c
5! = 120
```

A sum begins with 0, and a product with 1. The largest factorial that fits into an `int` of 32 bits is 12!. After that, it overflows.
:::
:::

::: exercise 4 From an empty file
Write a program `ex4.c` that first asks for the number of measurements, and then for each of them. At the end, it prints the average with one digit after the point:

```
How many? 3
Value 1: 20.5
Value 2: 21
Value 3: 19
Average: 20.2
```

If the number of measurements is less than 1, or if any input is not a number, it prints `Wrong input.` and returns 1.

::: hint
You know the number of iterations before the loop begins. Which loop fits?
:::

::: hint
In the body: print the question with the number, read a `double` with `%lf` and a check, and add it to a total. After the loop, divide. What are the types in the division?
:::

::: solution
```c file=ex4.c input="3\n20.5\n21\n19\n"
#include <stdio.h>

int main(void)
{
    int count = 0;
    double total = 0.0;

    printf("How many? ");
    if (scanf("%d", &count) != 1 || count < 1) {
        printf("Wrong input.\n");
        return 1;
    }

    for (int i = 1; i <= count; i++) {
        double value = 0.0;

        printf("Value %d: ", i);
        if (scanf("%lf", &value) != 1) {
            printf("Wrong input.\n");
            return 1;
        }
        total += value;
    }

    printf("Average: %.1f\n", total / count);
    return 0;
}
```

```output for=ex4.c
How many? 3
Value 1: 20.5
Value 2: 21
Value 3: 19
Average: 20.2
```

```output for=ex4.c input="0\n" exit=1
How many? 0
Wrong input.
```

```output for=ex4.c input="2\n5\nx\n" exit=1
How many? 2
Value 1: 5
Value 2: x
Wrong input.
```
:::
:::

::: challenge 5 The whole ASCII table
Print all ASCII characters that can be seen, from number 33 to number 126, with their numbers. There are eight on each line, and each entry consists of the number in 3 places, a space, the character, and two spaces. At the end of the last line, there must be a new line, too. Use what you know about [characters](02-06-characters.md) and about
[the remainder](02-04-arithmetic.md). The first line looks like this (with two spaces at its end):

```
 33 !   34 "   35 #   36 $   37 %   38 &   39 '   40 (  
```

First work out on paper how many characters there are, and how many stand on the last line.

::: hint
One loop is enough. After every eighth character, print a `\n`. How do you recognise the eighth?
:::

::: hint
The first character has the number 33. So `(i - 33) % 8` is 0 for the first one on each line, and 7 for the last one.
:::

::: solution
```c file=ex5.c
#include <stdio.h>

int main(void)
{
    for (int i = 33; i <= 126; i++) {
        printf("%3d %c  ", i, i);
        if ((i - 33) % 8 == 7) {
            printf("\n");
        }
    }
    printf("\n");
    return 0;
}
```

```output for=ex5.c
 33 !   34 "   35 #   36 $   37 %   38 &   39 '   40 (
 41 )   42 *   43 +   44 ,   45 -   46 .   47 /   48 0
 49 1   50 2   51 3   52 4   53 5   54 6   55 7   56 8
 57 9   58 :   59 ;   60 <   61 =   62 >   63 ?   64 @
 65 A   66 B   67 C   68 D   69 E   70 F   71 G   72 H
 73 I   74 J   75 K   76 L   77 M   78 N   79 O   80 P
 81 Q   82 R   83 S   84 T   85 U   86 V   87 W   88 X
 89 Y   90 Z   91 [   92 \   93 ]   94 ^   95 _   96 `
 97 a   98 b   99 c  100 d  101 e  102 f  103 g  104 h
105 i  106 j  107 k  108 l  109 m  110 n  111 o  112 p
113 q  114 r  115 s  116 t  117 u  118 v  119 w  120 x
121 y  122 z  123 {  124 |  125 }  126 ~
```

There are 126 - 33 + 1 = 94 characters. That is 11 full lines, and 6 characters on the last one.
:::
:::

## Quiz [Core]

```quiz
Q: How often does the body of `for (int i = 3; i <= 9; i++)` run?
- [ ] 6 times :: 9 - 3 is 6, but both ends belong to it.
- [ ] 9 times :: Then it would have to begin at 1.
- [x] 7 times :: Yes. 9 - 3 + 1.
why: With `<=`, it is last - first + 1.

Q: When is `i++` in the head of a `for` loop done?
- [ ] Before the body, in each iteration :: Then the first value in the body would already be one higher.
- [x] After the body, in each iteration :: Yes. Then the condition is tested again.
- [ ] Only once, at the end :: Then the loop would never move on.
why: The step stands at the top, but it runs at the end of each iteration.

Q: You want to read numbers until the user types -1. Which loop fits best?
- [ ] `for`, because reading is counting :: Nobody knows how many numbers there will be.
- [ ] Any loop with exactly 100 iterations :: The user may stop earlier or later.
- [x] `while` :: Yes. The end depends on what happens, not on a count.
why: `for` is for counting, and `while` is for waiting until something happens.

Q: What does `for (int i = 5; i < 5; i++) { printf("x"); }` print?
- [ ] `x` :: The condition is tested before the first iteration, and `5 < 5` is false.
- [ ] `x` without end :: The loop is over before it begins.
- [x] Nothing :: Yes. The body runs zero times.
why: A loop can run zero times, and that is not an error.
```

## Summary [Core]

::: summary
- `for (start; condition; step) { body }` brings the three parts of a loop together.
- The step runs after the body. The condition is tested before each iteration.
- `i = 1; i <= n` and `i = 0; i < n` both run n times. Do not mix them.
- From `first` to `last`, both included, there are last - first + 1 values.
- Use `for` when you count, and `while` when you wait for something.

| To do this | Write this |
|---|---|
| n times, 1 to n | `for (int i = 1; i <= n; i++)` |
| n times, 0 to n - 1 | `for (int i = 0; i < n; i++)` |
| count down | `for (int i = n; i > 0; i--)` |
| steps of 5 | `for (int i = 0; i <= 20; i += 5)` |
| add up | `total = 0` before the loop, `total += i;` in it |
| multiply | `product = 1` before the loop, `product *= i;` in it |
:::

One loop gives you a row. What if you need a whole table, or a picture? Then you put one loop inside another.
