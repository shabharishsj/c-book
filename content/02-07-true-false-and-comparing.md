# True, false and comparing

On a Linux computer, every user has a number. Number 0 is the administrator, who may do everything. In November 2003, somebody tried to build a secret way to this power into Linux itself. (Nobody ever found out who it was.)

1. The attacker broke into a computer that held a copy of the source code of Linux. Programmers took the code from there, so a change could have spread to many machines.
2. There, the attacker added two lines to the code. At first sight, the lines only checked something: *is the number of this user equal to 0?*
3. But in the comparison, there was only one `=` in place of two, and this was on purpose. This is what the difference looks like, with `user` as the number of the user:

| Code | What it does |
|---|---|
| `user == 0` | it asks a question: is `user` equal to 0? Nothing changes. |
| `user = 0` | it gives an order: make `user` 0. Now this user is the administrator. |

The new lines contained the second form. A person who reads quickly takes it for the first one. The lines did nothing as long as programs used Linux in the usual way. But if a program asked Linux for something with a certain strange combination of values, the order was carried out, and the user of this program was the administrator. Only
the attacker knew this combination.

It was noticed after a short time. For every change to the source code, the Linux developers write down who made it and who agreed to it. For these two lines, there was no such note. So they never got into a finished version of Linux. But look at how small the difference is: one `=`.
In this chapter you will learn to ask questions in C, and never to mix up a question with an order.

::: goals
- Compare values with `==`, `!=`, `<`, `>`, `<=` and `>=`
- Store an answer in a variable of type `bool`
- Tell `=` and `==` apart, also when you are tired
- Know which comparisons do not do what they seem to do
:::

## Asking a question [Core]

A program often has to know something: is the tank empty, is this number larger than that one, is the letter an `x`? In C, you ask with a **comparison operator**. The answer is always yes or no, and C writes it as a number:
**1 for yes, or *true*, and 0 for no, or *false*.**

```c file=compare.c
#include <stdio.h>

int main(void)
{
    int temperature = 31;
    int limit = 30;

    printf("%d\n", temperature > limit);
    printf("%d\n", temperature < limit);
    printf("%d\n", temperature == limit);
    printf("%d\n", temperature != limit);
    return 0;
}
```

```output for=compare.c
1
0
0
1
```

There are six of these operators:

| Operator | Question | Answer for 5 and 7 |
|---|---|---|
| `==` | is it equal? | 0 |
| `!=` | is it not equal? | 1 |
| `<` | is it smaller? | 1 |
| `>` | is it larger? | 0 |
| `<=` | is it smaller or equal? | 1 |
| `>=` | is it larger or equal? | 0 |

The signs `<=`, `>=` and `!=` are always written in this order and without a space between them. `=>` does not exist.

Notice the difference between `>` and `>=`. It matters only at one single value, the limit itself. If you may drive at the age of 18, then `age > 18` is wrong for everybody who is exactly 18. That is the off-by-one mistake again. **For every comparison, ask what
should happen exactly at the limit.**

A comparison is an expression, just like `a + b`. So you can print its value, as above, or store it. In [Part 3](03-01-making-decisions-with-if.md), your programs will act on it.

Calculations are done first, and comparisons afterwards. So `a + 1 > b * 2` means `(a + 1) > (b * 2)`, and you can leave out the brackets.

## A type for yes and no: bool [Core]

You could store the answer in an `int`. But then a reader cannot see that only 0 and 1 make sense. There is a type that says so, `bool`. It is named after the mathematician George Boole, who calculated with true and false in the 19th century:

```c file=bool.c
#include <stdbool.h>
#include <stdio.h>

int main(void)
{
    int temperature = 31;

    bool is_hot = temperature > 30;
    bool window_open = false;

    printf("hot: %d\n", is_hot);
    printf("window open: %d\n", window_open);

    window_open = true;
    printf("window open: %d\n", window_open);
    return 0;
}
```

```output for=bool.c
hot: 1
window open: 0
window open: 1
```

Three things are new:

- **Line 1, `#include <stdbool.h>`.** In C17, the names `bool`, `true` and `false` come from this file of the standard library. (Such files, with names that end in `.h`, are called *headers*.) Without this line, GCC does not know them. (From C23 on, they are part of the language, and you no longer need the line.)
- **Line 8.** The comparison is worked out first, and its answer goes into the variable.
- **The names.** `is_hot` reads like a statement that is true or false. A good name for a `bool` begins with a word such as `is`, `has` or `can`, or describes a state, such as `window_open`.

There is no specifier that prints the words "true" and "false". `%d` prints 1 or 0.

```flow alt="What line 8 does. First the right side: read temperature, which is 31. Then ask whether 31 is greater than 30. The answer is yes, so 1. Then store the 1 in is_hot."
Line 8: `is_hot = temperature > 30` -> Read `temperature`: 31 -> Work out `31 > 30`: yes, so 1 -> Store the 1 in `is_hot`
```

A `bool` can hold only 0 and 1. If you store any other number in it, it becomes 1:

```c file=only-two.c
#include <stdbool.h>
#include <stdio.h>

int main(void)
{
    bool a = 5;
    bool b = 0;
    bool c = -2;

    printf("%d %d %d\n", a, b, c);
    return 0;
}
```

```output for=only-two.c
1 0 1
```

This follows a rule that you will meet everywhere in C: when C wants a yes or a no and gets a number, **0 counts as false, and every other number counts as true.** Also negative ones.

```quiz
Q: `int age = 18; bool adult = age > 18;` What is in `adult`?
- [ ] 18 :: A `bool` holds only 0 or 1.
- [x] 0 :: Yes. 18 is not larger than 18. If 18 should count, you need `>=`.
- [ ] 1 :: `>` means "larger", not "larger or equal".
why: Test every comparison with the value at the limit.
```

## One = or two? [Core]

This is one of the most famous traps in C:

| | Read it as | What it does |
|---|---|---|
| `a = b` | "a becomes b" | changes `a` |
| `a == b` | "is a equal to b?" | changes nothing, and gives 0 or 1 |

::: mental-model An order and a question
`=` is an order: "Put 7 into the locker!" Afterwards, there is a 7 in it, whatever was there before.

`==` is a question: "Is there a 7 in the locker?" Somebody looks and says yes or no. The locker stays as it is.

**Where this breaks down:** with people, you hear the difference in the voice. In C, both are correct in nearly every place where you can write an expression. So the compiler often cannot tell that you mixed them up.
:::

Look at what happens if one `=` is missing. This program belongs to a door with a lock. The right code is 9999. Somebody has typed 1234, and the program should ask whether that is equal to 9999:

```c file=one-equals.c broken
#include <stdbool.h>
#include <stdio.h>

int main(void)
{
    int code = 1234;

    bool door_opens = (code = 9999);

    printf("door opens: %d\n", door_opens);
    printf("code: %d\n", code);
    return 0;
}
```

```output for=one-equals.c
door opens: 1
code: 9999
```

The door opens, although 1234 is the wrong code. And that is not all: the variable `code` has been changed.

To understand this, you need one new fact: **an assignment also has a value**, the one that was stored. After `x = 5`, the whole expression `x = 5` has the value 5, and you can use it further. Usually, nobody does. But here, it happens by accident:

```flow alt="One equals sign: code = 9999 stores 9999 in code. The 1234 is lost. An assignment has a value, too, the stored one, 9999. This value goes into door_opens. It is not 0, so it becomes 1: the door opens."
`(code = 9999)`, with one `=` -> 9999 is stored in `code`. The 1234 is lost -> The value of the assignment is 9999 -> It goes into `door_opens` -> It is not 0, so it becomes 1: the door opens [bad]
```

With `==`, C would have asked "is 1234 equal to 9999?", and the answer 0 would have gone into `door_opens`.

**GCC gives no warning here**, not even with all our options. It is correct C, and with the brackets, it even looks intended. In other places, GCC does warn you, and you will see that in Part 3. But do not rely on it.

Two habits help. Say it aloud while you type: "becomes" for `=`, and "is equal to" for `==`. And if a comparison always gives "yes", look for a missing `=` first.

The mistake exists in the other direction, too. `count == 5;` on a line of its own asks a question, and nobody listens to the answer. For that, GCC does have a warning: `statement with no effect`.

## Comparisons that surprise [Core]

Three comparisons look right and are not. Learn to recognise them.

**1. Two limits in one comparison.** In mathematics, you write 1 < x < 10. In C, this compiles, but it means something else:

```c file=chain.c broken
#include <stdio.h>

int main(void)
{
    int x = 50;

    printf("%d\n", 1 < x < 10);
    return 0;
}
```

```output for=chain.c tool=compiler
chain.c: In function ‘main’:
chain.c:7:26: warning: comparison of constant ‘10’ with boolean expression is always true [-Wbool-compare]
    7 |     printf("%d\n", 1 < x < 10);
      |                          ^
chain.c:7:22: warning: comparisons like ‘X<=Y<=Z’ do not have their mathematical meaning [-Wparentheses]
    7 |     printf("%d\n", 1 < x < 10);
      |                    ~~^~~
```

```output for=chain.c
1
```

C works from left to right. First it asks `1 < 50`. The answer is yes, so 1. Then it goes on with this 1, and asks `1 < 10`. That is yes, too. If the first answer is no, it asks `0 < 10`, and that is also yes. So the
result is always 1, whatever `x` is. You need two comparisons, and an operator that joins them, `&&`. It is the topic of [a chapter in Part 3](03-02-combining-conditions.md).

**2. Two `double`s that should be equal.** You know from [the chapter on decimal numbers](02-05-numbers-with-a-decimal-point.md) that 0.1 is not stored exactly:

```c file=double-equal.c broken
#include <stdio.h>

int main(void)
{
    printf("%d\n", 0.1 + 0.2 == 0.3);
    return 0;
}
```

```output for=double-equal.c
0
```

So do not use `==` with the results of `double` calculations. `<` and `>` are fine for most purposes: whether a temperature is above 30 does not depend on a tiny error in the 17th digit. If you really want to know whether two `double`s are equal, ask whether they are *very close* to each other. [Part 4](04-14-strange-floating-point-values.md) shows how.

**3. Two texts.** `"yes" == "yes"` does not compare the letters. What it does compare, and how to do it properly, is explained in [the chapter on string functions](06-10-string-functions.md). Single characters are no problem, because they are numbers:

```c file=chars.c
#include <stdbool.h>
#include <stdio.h>

int main(void)
{
    char answer = 'y';

    bool said_yes = answer == 'y';
    bool after_a = answer > 'a';

    printf("%d %d\n", said_yes, after_a);
    return 0;
}
```

```output for=chars.c
1 1
```

The second comparison is true, because in ASCII, `'y'` has a larger number than `'a'`: small letters stand in the order of the alphabet.

Line 8 has both signs in it, and it is right. First C asks: is `answer` equal to `'y'`? Then it stores the answer in `said_yes`. If you find that hard to read, put brackets around the question: `bool said_yes = (answer == 'y');`.

::: in-firmware Yes and no are everywhere
Is the button pressed? Has a byte arrived? Is the motor too hot? A large part of all firmware consists of such questions. A `bool` takes up a whole byte, although one bit would be enough. On a chip with little memory, eight answers are therefore often packed into
one byte. That is one of the reasons why you learned binary, and [Part 4](04-12-bitwise-basics.md) shows how it is done.
:::

::: fun-fact Why bool needs a header
C had no type for yes and no for almost thirty years. Programmers used an `int`, and many of them gave it a name of their own. (C lets you invent a second name for a type. You will learn it in Part 8.) Some called it `BOOL`, some `boolean`, and some `bool`.

In 1999, the committee that writes the standard wanted to add a real type. But if `bool` had become a keyword, all the old programs with their own `bool` would not have compiled any more. So the committee chose an ugly name that nobody had used, `_Bool`. If you want the pretty name, you
write `#include <stdbool.h>`: this file tells the compiler that `bool` is another name for `_Bool`. Only in C23, 24 years later, did `bool` itself become a keyword.
:::

## Mistakes everyone makes [Core]

::: mistake Forgetting the #include line
```c file=no-header.c should-fail
#include <stdio.h>

int main(void)
{
    bool ready = true;

    printf("%d\n", ready);
    return 0;
}
```

```output for=no-header.c tool=compiler
no-header.c: In function ‘main’:
no-header.c:5:5: error: unknown type name ‘bool’
    5 |     bool ready = true;
      |     ^~~~
no-header.c:2:1: note: ‘bool’ is defined in header ‘<stdbool.h>’; this is probably fixable by adding ‘#include <stdbool.h>’
    1 | #include <stdio.h>
  +++ |+#include <stdbool.h>
    2 |
no-header.c:5:18: error: ‘true’ undeclared (first use in this function)
    5 |     bool ready = true;
      |                  ^~~~
no-header.c:5:18: note: ‘true’ is defined in header ‘<stdbool.h>’; this is probably fixable by adding ‘#include <stdbool.h>’
no-header.c:5:18: note: each undeclared identifier is reported only once for each function it appears in
```

**Why:** in C17, `bool` and `true` are not part of the language itself. GCC even tells you which line is missing.

**Fixed:** add `#include <stdbool.h>` at the top.

**How to avoid it:** when you write `bool`, look at the first lines of the file.
:::

::: mistake The wrong comparison at the limit
```c file=limit.c broken
#include <stdbool.h>
#include <stdio.h>

int main(void)
{
    int people = 8;
    int max_people = 8;

    bool lift_may_go = people < max_people;

    printf("lift may go: %d\n", lift_may_go);
    return 0;
}
```

```output for=limit.c
lift may go: 0
```

**What you see:** the lift does not move, although exactly eight people are allowed.

**Why:** `<` leaves out the limit itself.

**Fixed:** `people <= max_people`.

**How to avoid it:** test three values: one below the limit, the limit, and one above it. Mistakes of this kind show up only at the limit.
:::

Some shorter ones:

- **`=>` or `=<`.** GCC reports `expected expression`. The `=` comes last: `>=` and `<=`.
- **`! =` with a space.** The two signs belong together. GCC reports an error.
- **`x == true` for an `int`.** Somebody wants to ask "does `x` count as true?" But `true` is the number 1, so this asks "is `x` equal to 1?" For 5, the answer is no, although 5 counts as true. Compare with 0: `x != 0`.
- **Turning a question into the wrong opposite.** The opposite of `a > b` is not `a < b`, but `a <= b`.

::: wondering
**Why is false 0 and true 1, but the exit status 0 means success?** They answer different questions. A `bool` answers "yes or no?". The exit status answers "what went wrong?", and 0 stands for "nothing". Everybody finds this confusing at first.

**Can I calculate with the answers?** Yes, they are the numbers 0 and 1. That is useful for counting: `(a > 10) + (b > 10)` tells you how many of the two are larger than 10. You will use this in the last exercise.

**Should I write `9999 == code`, with the number first?** Some people do. If you then forget one `=`, you get an error, because a number cannot be assigned to. It is safe, but it reads strangely. This book does not do it.
:::

::: tip Print your questions
If a program decides something wrongly, print the comparison itself: `printf("%d\n", people < max_people);`. Then you know whether the question is wrong or what the program does with the answer.
:::

## Where comparisons stand in the order [Deeper]

This is the order of all operators that you know so far. What stands higher is done first:

| Level | Operators |
|---|---|
| 1 | `++`, `--` (add 1, take away 1) behind a variable |
| 2 | casts such as `(int)`, a minus sign in front of a number |
| 3 | `*`, `/`, `%` |
| 4 | `+`, `-` |
| 5 | `<`, `<=`, `>`, `>=` |
| 6 | `==`, `!=` |
| 7 | `=`, `+=`, `-=`, `*=`, `/=`, `%=` |

Because `=` comes last, `bool same = a + 1 == b;` works without brackets: first the addition, then the question, then the storing. An [appendix](90-02-precedence.md) shows the complete table.

`==` and `<` stand on different levels. So `a < b == c < d` asks: "Do both comparisons have the same answer?" That is correct, but hardly anybody can read it. Use brackets.

## The type of an answer [Expert]

A comparison gives an `int` with the value 0 or 1, not a `bool`. In C++, it is a `bool`. You notice the difference almost never.

Storing in a `bool` works differently from storing in any other type. `int n = 0.5;` cuts off the part after the point and gives 0. `bool b = 0.5;` asks "is it not 0?" and gives 1.

Some old programs use a `char` for yes and no, to save memory. That has a trap. Suppose that a calculation gives 256. It is not 0, so it counts as true. In binary, 256 is `1 0000 0000`, with nine bits. A `char` has room for eight. If you store 256 in it, GCC keeps only the eight bits on the right, and they are all 0. So a true value has become
false. With `bool`, this cannot happen.

Before C99, many programs defined `true` and `false` themselves. You will still see that in old code for small chips.

## Exercises [Core]

Save your answers in `my-work/02-07/`, and check them from there with
`python3 ../../tools/try.py 02-07 1`.

::: exercise 1 Predict, then change
Six answers, each 0 or 1. Write them down before you save the program as `ex1.c` and run it.

```c file=ex1-start.c
#include <stdio.h>

int main(void)
{
    int a = 10;
    int b = 3;

    printf("%d\n", a > b);
    printf("%d\n", a / b == 3);
    printf("%d\n", a % b != 1);
    printf("%d\n", a - 7 <= b);
    printf("%d\n", 'a' < 'b');
    printf("%d\n", a == b);
    return 0;
}
```

```output for=ex1-start.c predict
1
1
0
1
1
0
```

(In ASCII, the small letters stand in the order of the alphabet.)

Now change only the value of `b`, so that the last `printf` prints 1. Which of the other answers change?

::: hint
When is `a == b` true?
:::

::: hint
With `b` equal to 10, work out `a / b`, `a % b` and `a - 7` again.
:::

::: solution
```c file=ex1.c
#include <stdio.h>

int main(void)
{
    int a = 10;
    int b = 10;

    printf("%d\n", a > b);
    printf("%d\n", a / b == 3);
    printf("%d\n", a % b != 1);
    printf("%d\n", a - 7 <= b);
    printf("%d\n", 'a' < 'b');
    printf("%d\n", a == b);
    return 0;
}
```

```output for=ex1.c
0
0
1
1
1
1
```

In the fifth line, `'a'` and `'b'` are characters. They have nothing to do with the variables `a` and `b`.
:::
:::

::: exercise 2 Complete the check
A museum lets children up to and including 12 years in for free. People of 65 and older pay half. Save this program as `ex2.c`, and replace each `false` by a comparison.

```c file=ex2-starter.c starter
#include <stdbool.h>
#include <stdio.h>

int main(void)
{
    int age = 12;

    bool is_free = false;
    bool is_half_price = false;

    printf("free: %d\n", is_free);
    printf("half price: %d\n", is_half_price);
    return 0;
}
```

Try your program with the ages 11, 12, 13, 64, 65 and 66 as well. Before you check it with `try.py`, set it back to 12.

::: hint
"Up to and including" and "and older": does the limit itself belong to it?
:::

::: hint
One comparison needs `<=`, and the other one `>=`.
:::

::: solution
```c file=ex2.c
#include <stdbool.h>
#include <stdio.h>

int main(void)
{
    int age = 12;

    bool is_free = age <= 12;
    bool is_half_price = age >= 65;

    printf("free: %d\n", is_free);
    printf("half price: %d\n", is_half_price);
    return 0;
}
```

```output for=ex2.c
free: 1
half price: 0
```
:::
:::

::: exercise 3 Repair the alarm
The alarm should go off at 100 degrees or more. This program should print `alarm: 0`, `door closed: 1` and `temperature: 80`. It has four mistakes. GCC finds only two of them. Save it as `ex3.c`.

```c file=ex3-starter.c starter
#include <stdio.h>

int main(void)
{
    int temperature = 80;
    int door = 2;    // 1 is open, 2 is closed

    bool alarm = temperature => 100;
    bool door_closed = (door = 1);

    printf("alarm: %d\n", alarm);
    printf("door closed: %d\n", door_closed);
    printf("temperature: %d\n", temperature);
    return 0;
}
```

::: hint
Fix what GCC reports: a missing line at the top, and an operator that is written the wrong way round.
:::

::: hint
The last two are in the line with `door_closed`. Is it a question? And which number means "closed"?
:::

::: solution
```c file=ex3.c
#include <stdbool.h>
#include <stdio.h>

int main(void)
{
    int temperature = 80;
    int door = 2;    // 1 is open, 2 is closed

    bool alarm = temperature >= 100;
    bool door_closed = (door == 2);

    printf("alarm: %d\n", alarm);
    printf("door closed: %d\n", door_closed);
    printf("temperature: %d\n", temperature);
    return 0;
}
```

```output for=ex3.c
alarm: 0
door closed: 1
temperature: 80
```

The last mistake was the worst. The output `door closed: 1` was already right, but only by accident. It would have been 1 for an open door as well.
:::
:::

::: exercise 4 From an empty file
Write a program `ex4.c` with `int number = 45;`. It answers three questions with `bool` variables, and prints:

```
even: 0
divisible by 5: 1
two digits or fewer: 1
```

For the last line, you may assume that the number is not negative.

::: hint
A number is even if its remainder after a division by 2 is 0. Which operator gives you the remainder?
:::

::: hint
The largest number with two digits is 99.
:::

::: solution
```c file=ex4.c
#include <stdbool.h>
#include <stdio.h>

int main(void)
{
    int number = 45;

    bool is_even = number % 2 == 0;
    bool is_divisible_by_5 = number % 5 == 0;
    bool is_short = number <= 99;

    printf("even: %d\n", is_even);
    printf("divisible by 5: %d\n", is_divisible_by_5);
    printf("two digits or fewer: %d\n", is_short);
    return 0;
}
```

```output for=ex4.c
even: 0
divisible by 5: 1
two digits or fewer: 1
```
:::
:::

::: challenge 5 Count the answers
Three students have 48, 50 and 77 points. 50 points are enough to pass. Write a program that prints how many of them passed and what percentage that is, rounded to a whole number. Use comparisons to count, and [a `double`](02-05-numbers-with-a-decimal-point.md) for the percentage.

```
passed: 2 of 3
that is 67%
```

::: hint
Each comparison is 0 or 1. What do you get if you add three of them?
:::

::: hint
2 of 3 is 66.67%. Calculate `100.0 * passed / 3`, which is a `double`. The specifier `%.0f` prints it without digits after the point, and rounds it. For the sign `%` itself, write `%%`.
:::

::: solution
```c file=ex5.c
#include <stdio.h>

int main(void)
{
    int first = 48;
    int second = 50;
    int third = 77;
    int needed = 50;

    int passed = (first >= needed) + (second >= needed) + (third >= needed);

    printf("passed: %d of 3\n", passed);
    printf("that is %.0f%%\n", passed * 100 / 3.0);
    return 0;
}
```

```output for=ex5.c
passed: 2 of 3
that is 67%
```
:::
:::

## Quiz [Core]

```quiz
Q: What does `x == 5` do?
- [x] It asks whether `x` is 5, and gives 1 or 0 :: Yes. `x` does not change.
- [ ] It stores 5 in `x` :: That is `x = 5`, with one sign.
- [ ] It gives an error if `x` is not 5 :: No error. The answer is 0.
why: One `=` is an order, and two are a question.

Q: A program should accept numbers from 100 on. Which comparison is right?
- [x] `n >= 100` :: Yes. 100 belongs to it.
- [ ] `n > 100` :: Then 100 itself is left out.
- [ ] `n => 100` :: This operator does not exist.
why: Check the value at the limit.

Q: `bool b = 20;` What does `printf("%d\n", b);` print?
- [ ] 20 :: A `bool` cannot hold 20.
- [ ] 0 :: Only 0 becomes false.
- [x] 1 :: Yes. Every number except 0 becomes true.
why: Storing in a `bool` asks: is it different from 0?

Q: What is wrong with `0 <= mark <= 100`?
- [x] The second comparison compares 0 or 1 with 100 :: Yes. So the answer is always 1.
- [ ] Nothing. It checks whether `mark` is between 0 and 100 :: In mathematics, yes. In C, it does not.
- [ ] It does not compile :: It does. With our options, GCC warns you.
why: C works out `0 <= mark` first and gets 0 or 1. You need two comparisons, joined with `&&`.
```

## Summary [Core]

::: summary
- A comparison is a question. Its value is 1 for true and 0 for false.
- 0 counts as false, and every other number counts as true.
- `bool`, `true` and `false` come from `stdbool.h` in C17.
- `=` changes a variable, and `==` compares. GCC does not always notice if you mix them up.
- Do not compare calculated `double`s with `==`, and never write two limits in one comparison, as in `1 < x < 10`.

| To ask this | Write this |
|---|---|
| is it equal? | `a == b` |
| is it different? | `a != b` |
| at least 18? | `age >= 18` |
| at most 8? | `people <= 8` |
| is it even? | `n % 2 == 0` |
| store the answer | `bool is_hot = temperature > 30;` |
:::

You have now met several places where C says "I promise nothing": a variable without a value, a division by zero, a wrong format letter. The next chapter explains what that really means, and why C does it.
