# Writing functions

In your thermostat, the line that prints the status stands in the program twice. If you want to change it, you have to find both places. And `main` has grown so long that you can no longer see all of it at once.

Both problems have the same solution, and you have been using it since the first chapter. `printf` is a *function*: somebody wrote it once, gave it a name, and since then, millions of programs have used it without looking inside. Now you will write functions of your own.

```c file=stars.c
#include <stdio.h>

void print_line(void)
{
    printf("**********\n");
}

int main(void)
{
    print_line();
    printf("Welcome!\n");
    print_line();
    return 0;
}
```

```output for=stars.c
**********
Welcome!
**********
```

::: goals
- Write a function and call it
- Give values to a function, and get a value back
- Follow the way of a program through its functions
- Recognise which part of a program should become a function
:::

## Define once, call often [Core]

The program above has two functions, `print_line` and `main`. Look at the first one:

| Piece | Meaning |
|---|---|
| `void` | it hands nothing back |
| `print_line` | its name |
| `(void)` | it needs nothing from you |
| `{ ... }` | its **body**: what it does |

This whole piece, from the first line to the closing brace, is the **definition** of the function. It says what the function does, but it does not *do* anything yet. If nobody uses the function, its body never runs.

The function runs when another function **calls** it. That one is the *caller*. Here, `main` calls `print_line`. A call is the name with round brackets: `print_line();`. The brackets are necessary, even if there is nothing in them.

The program always begins at `main`, although `print_line` stands above it. Here is the way it takes:

```step-through for=stars.c vars=""
10 | The program begins in `main`. The first statement is a call. |
5 | It goes into `print_line`. `main` waits. |
11 | The function has ended. `main` goes on after the call. |
12 | The second call. |
5 | The same body runs again. |
13 | Back in `main`. |
```

At the end of its body, a function goes back to exactly the place from which it was called. It can be called from many places, and it always finds its way back.

For now, write each function *above* the place where you call it. GCC reads from top to bottom, and it wants to know a function before it is used. [The next chapter](04-02-prototypes-and-copies.md) shows how to avoid that rule.

## Giving values to a function [Core]

A line of always ten stars is not very useful. It would be better to say how many you want. For that, a function can have **parameters**:

```c file=parameter.c
#include <stdio.h>

void print_stars(int count)
{
    for (int i = 0; i < count; i++) {
        printf("*");
    }
    printf("\n");
}

int main(void)
{
    print_stars(3);
    print_stars(8);

    int width = 5;
    print_stars(width + 1);
    return 0;
}
```

```output for=parameter.c
***
********
******
```

`int count` between the brackets is a parameter. It is a variable that belongs to the function, and it gets its value from the call. In the first call, `count` is 3, in the second one 8, and in the third one 6.

Each function has only its own variables. `main` cannot use `count`, and `print_stars` cannot use the variable `width` from `main`. If a function needs a value from its caller, the caller has to write it into the call.

The value that you write in the call is an **argument**. You know this word from `printf` and from commands in the terminal. The two words are easy to mix up:

| Word | Where | Example |
|---|---|---|
| parameter | in the definition: a variable that waits for a value | `int count` |
| argument | in the call: the value | `3`, `width + 1` |

With several parameters, each has its own type, and the arguments are matched from left to right:

```c file=two-parameters.c
#include <stdio.h>

void print_box(int width, int height)
{
    for (int row = 0; row < height; row++) {
        for (int column = 0; column < width; column++) {
            printf("#");
        }
        printf("\n");
    }
}

int main(void)
{
    print_box(6, 2);
    return 0;
}
```

```output for=two-parameters.c
######
######
```

You cannot write `int width, height`. In a list of parameters, each one needs its type.

## Getting a value back [Core]

Many functions work something out. The result comes back to the caller with `return`:

```c file=larger.c
#include <stdio.h>

int larger(int a, int b)
{
    if (a > b) {
        return a;
    }
    return b;
}

int main(void)
{
    int best = larger(17, 42);
    printf("%d\n", best);
    printf("%d\n", larger(best, 100) + 1);
    return 0;
}
```

```output for=larger.c
42
101
```

The word in front of the name is now `int`. It is the **return type**: the type of the value that comes back. With `void`, nothing comes back.

You may also ignore the value and write only `larger(3, 4);`. That is allowed, but here it makes no sense: the result is worked out and thrown away.

`return` does two things at once. It **ends the function immediately**, and it hands over the value. That is why `larger` needs no `else`: if `a > b` is true, the function has ended before it reaches the last line.

A call to such a function is an expression. Its value is the returned one. So you can write it wherever a value fits: in an assignment, in a calculation, as an argument of another function, or in a condition.

```flow alt="In main: int best = larger(17, 42). main waits, and larger begins with a = 17 and b = 42. Is a greater than b? No, so return b hands back 42. Back in main, 42 stands in the place of the call, and best becomes 42."
`main`: `int best = larger(17, 42);` -> `main` waits. `larger` begins: `a = 17`, `b = 42` -> `17 > 42` is false: skip the `if` -> `return b;` hands back 42, and `larger` ends -> `main` goes on: 42 stands in place of the call -> `best` becomes 42
```

::: mental-model A specialist in a workshop
A function is like a specialist in a workshop. Between you and the workshop stands a table. You put your order and the material on the table: these are the arguments. You wait. You do not see how the work is done. Then the result is put on the table, and you take it.

You do not have to know how the specialist works. You only have to know what to bring and what you will get.

**Where this breaks down:** a person remembers you the next time. A function does not. With each call, it begins afresh, and its variables are new.
:::

Compare what `print_stars` and `larger` do. The first one *prints* something and hands nothing back. The second one *hands back* a value and prints nothing. Beginners often mix the two. **`return` does not print, and `printf` does not return.** Functions that hand back a value are usually more useful, because the caller can decide what to do with it: print it, store it, or go on calculating.

```quiz
Q: `int twice(int n) { return n * 2; }` What does the statement `twice(5);` print?
- [x] Nothing :: Yes. The value comes back and is thrown away. You need `printf("%d\n", twice(5));`.
- [ ] 10 :: The function hands back 10, but nobody prints it.
- [ ] An error, because the value is not used :: It is allowed. You do the same with every `printf`, which also hands back a value.
why: Handing back and printing are two different things.

Q: What is wrong with `void area(int w, int h) { return w * h; }`?
- [ ] The parameters need different names :: `w` and `h` are different names.
- [x] A `void` function cannot hand back a value :: Yes. The return type should be `int`. GCC warns you.
- [ ] The body needs a `printf` :: A function does not have to print anything.
why: The return type has to fit the value after `return`.
```

## What should become a function? [Core]

You are looking for pieces of a program that have *one job*. These are good signs:

- You are about to copy some lines. Two copies will become different sooner or later.
- You want to write a comment such as `/* work out the average */` above some lines. That comment is the name of a function.
- A piece of code can be understood without the rest.
- `main` no longer fits on the screen.

Here is the status line from the thermostat as a function. Now it exists only once:

```c file=status.c
#include <stdbool.h>
#include <stdio.h>

/* Prints a temperature that is given in tenths of a degree. */
void print_tenths(int tenths)
{
    printf("%d.%d", tenths / 10, tenths % 10);
}

void print_status(int room, int target, bool heating)
{
    printf("Room ");
    print_tenths(room);
    printf(", target ");
    print_tenths(target);
    printf(", heating %s\n", heating ? "on" : "off");
}

int main(void)
{
    print_status(180, 200, false);
    print_status(206, 200, true);
    return 0;
}
```

```output for=status.c
Room 18.0, target 20.0, heating off
Room 20.6, target 20.0, heating on
```

(`print_tenths` works for temperatures from 0 upwards. For -15, it would print `-1.-5`. The room in our project never gets that cold.)

`print_status` calls `print_tenths`. That is normal: functions use other functions, in as many layers as you like.

Good names are half the work. A function *does* something, so its name should contain a verb: `print_status`, `read_number`. If it hands back a value, it may be named after that value: `larger`, `average`. If it answers yes or no, begin with `is` or `has`:

```c file=is-prime.c
#include <stdbool.h>
#include <stdio.h>

bool is_prime(int number)
{
    if (number < 2) {
        return false;
    }
    for (int i = 2; i <= number / i; i++) {
        if (number % i == 0) {
            return false;
        }
    }
    return true;
}

int main(void)
{
    for (int n = 90; n <= 110; n++) {
        if (is_prime(n)) {
            printf("%d ", n);
        }
    }
    printf("\n");
    return 0;
}
```

```output for=is-prime.c
97 101 103 107 109
```

Compare this with the prime number exercise from [Part 3](03-07-nested-loops-break-continue.md). There you had two nested loops, a `bool` variable and a `break`. Here, `return false` does the work of the `break` and of the variable, and `main` reads nearly like English.

::: tip Write the call first
Before you write a function, write down how you would like to use it: `if (is_prime(n))`. Then you know its name, its parameters and its return type. The body comes last.
:::

::: fun-fact A library of paper tapes
In 1949, one of the first modern computers began to work in Cambridge, the EDSAC. The people who wrote programs for it noticed that they needed the same pieces of code again and again, for example for a square root. It was a waste of time to write them anew each time.

But how can a program use a piece that stands somewhere else? It has to jump there, and at the end, it has to come back to the place where it left. The machine had no instruction for this "coming back". David Wheeler, a student there, found a trick: before the jump, the program notes where it is, and the piece uses this note for the way back. This is what happens in every
function call today.

Such pieces were stored as holes in paper tapes, and the tapes were kept in a cabinet. If you needed one, you copied it once to the end of your own tape. Then your program could jump there as often as it liked. The cabinet was a library in the true sense of the word, and that is why we still say *standard library*.
:::

::: in-firmware A call is not free, but cheap
On a small chip, a call costs a few extra instructions: jump there, keep the way back, jump back. For a function that runs a thousand times a second, you will not notice it. And compilers often remove the call altogether and put the body directly in its place. So do not avoid functions because of speed. In firmware, they have an extra advantage. A function that only calculates, and does not use any part of the device, runs in the same way on your PC. So you can test it there, long before the device
exists.
:::

## Mistakes everyone makes [Core]

::: mistake Forgetting to return
```c file=no-return.c broken
#include <stdio.h>

int sum_up_to(int n)
{
    int total = 0;

    for (int i = 1; i <= n; i++) {
        total += i;
    }
}

int main(void)
{
    printf("%d\n", sum_up_to(10));
    return 0;
}
```

```output for=no-return.c tool=compiler
no-return.c: In function ‘sum_up_to’:
no-return.c:10:1: warning: control reaches end of non-void function [-Wreturn-type]
   10 | }
      | ^
```

**What you see:** a warning. In plain words, it says: "the program can arrive at the end of this function, although the function should hand something back". If you ignore it, the program may even print 55 by accident, or something else.

**Why:** the function has worked out the result, but it did not hand it over. If the caller then uses the value, the behaviour is undefined.

**Fixed:** `return total;` as the last line of the function.

**How to avoid it:** when you write a return type other than `void`, write the `return` at once, and then the lines above it.
:::

::: mistake A call without brackets
```c file=no-brackets.c broken
#include <stdio.h>

void print_line(void)
{
    printf("**********\n");
}

int main(void)
{
    print_line;
    printf("Welcome!\n");
    return 0;
}
```

```output for=no-brackets.c
Welcome!
```

```output for=no-brackets.c tool=compiler
no-brackets.c: In function ‘main’:
no-brackets.c:10:5: warning: statement with no effect [-Wunused-value]
   10 |     print_line;
      |     ^~~~~~~~~~
```

**What you see:** the line of stars is missing.

**Why:** the name alone is not a call. It only *names* the function, and nothing happens. GCC says so: `statement with no effect`.

**Fixed:** `print_line();`

**How to avoid it:** the round brackets are what makes a call.
:::

::: mistake A function inside of main
```c file=nested-function.c broken
#include <stdio.h>

int main(void)
{
    int twice(int n)
    {
        return n * 2;
    }

    printf("%d\n", twice(21));
    return 0;
}
```

```output for=nested-function.c tool=compiler
nested-function.c: In function ‘main’:
nested-function.c:5:5: warning: ISO C forbids nested functions [-Wpedantic]
    5 |     int twice(int n)
      |     ^~~
```

**Why:** in C, functions stand next to each other, not inside of each other. GCC allows it as an addition of its own, but other compilers do not. That is why `-Wpedantic` warns you. ("ISO C" is the C of the standard, and "nested" means one inside of the other.)

**Fixed:** put `twice` above `main`.

**How to avoid it:** close the brace of one function before you begin the next one.
:::

Some shorter ones:

- **A semicolon after the first line of a definition**, `int twice(int n);` and then `{`. GCC reports an error at the `{`.
- **Types in the call**, as in `larger(int 3, int 5)`. The types stand only in the definition.
- **The wrong number of arguments.** GCC reports `too few arguments to function` or `too many arguments`.
- **Asking for input in the middle of a calculation.** Suppose that a function `average` reads its numbers with `scanf`. Then somebody has to type them each time, and you cannot use it for numbers that your program already has. Give the values as arguments.
- **Unreachable lines after `return`.** They never run.

::: wondering
**Can a function hand back two values?** Not with `return`. There are two ways, with pointers and with structs. You will learn them in Parts 6 and 8.

**How long should a function be?** So long that you can understand it without scrolling. Many good functions have between 5 and 30 lines. But the number is less important than the question "does it have one job?"

**May a `void` function contain a `return`?** Yes, `return;` without a value. It ends the function early.
:::

## What return does to the type [Deeper]

The value after `return` is converted to the return type, just as in an assignment. If a function has the return type `int`, `return 2.9;` hands back 2. GCC does not warn you with our options. So for an average, the return type has to be `double`, *and* the calculation has to be done with `double`s:

```c file=average.c
#include <stdio.h>

double average(int total, int count)
{
    if (count == 0) {
        return 0.0;
    }
    return (double)total / count;
}

int main(void)
{
    printf("%.2f\n", average(11, 4));
    printf("%.2f\n", average(0, 0));
    return 0;
}
```

```output for=average.c
2.75
0.00
```

The arguments are converted to the types of the parameters in the same way. In `average(11.9, 4)`, the first parameter is an `int`, so it gets 11.

The first lines of `average` show a common form: test the special cases at the top, and leave with `return`. After these lines, `count` is certainly not 0. Whether 0.0 is a good answer for "no data" is another question. You will come back to it in [the chapter on reporting errors](09-15-errno-and-reporting-errors.md).

## What a call has to do with the order [Expert]

In `larger(f(), g())`, C does not say whether `f` or `g` is called first. That is unspecified, as you know from [Part 2](02-08-when-c-makes-no-promise.md). What C does promise: both have completely finished before `larger` begins. And the calls of `f` and `g` are not mixed with each other. One of them runs to its end, and only then does the other one begin.

For a function with a return type other than `void` that reaches its closing brace, there is a subtle rule. In C, this alone is not yet undefined. It becomes undefined when the caller *uses* the value. In the related language C++, reaching the brace is already enough. `main` is an exception: there, the closing brace means `return 0;`.

## Exercises [Core]

Save your answers in `my-work/04-01/`, and check them from there with
`python3 ../../tools/try.py 04-01 1`. The script checks what your program prints. Look at the solution to compare the functions.

::: exercise 1 Predict, then change
Follow the way of the program with your finger. In which order do the lines appear?

```c file=ex1-start.c
#include <stdio.h>

int add(int a, int b)
{
    printf("adding %d and %d\n", a, b);
    return a + b;
}

void show(int value)
{
    printf("value: %d\n", value);
}

int main(void)
{
    int x = add(2, 3);
    show(x * 10);
    show(add(x, 1));
    return 0;
}
```

```output for=ex1-start.c predict
adding 2 and 3
value: 50
adding 5 and 1
value: 6
```

Save it as `ex1.c`, and change *only `main`*, so that the program prints `value: 100` as its last line. Use both functions again. The output should be:

```
adding 40 and 60
value: 100
```

::: hint
In the last call in `main`, the result of one function is the argument of another one. The inner call runs first.
:::

::: hint
One statement in `main` is enough, besides `return 0;`.
:::

::: solution
```c file=ex1.c
#include <stdio.h>

int add(int a, int b)
{
    printf("adding %d and %d\n", a, b);
    return a + b;
}

void show(int value)
{
    printf("value: %d\n", value);
}

int main(void)
{
    show(add(40, 60));
    return 0;
}
```

```output for=ex1.c
adding 40 and 60
value: 100
```
:::
:::

::: exercise 2 Complete the function
`fahrenheit` should turn a temperature in Celsius into Fahrenheit: times 9, divided by 5, plus 32. Save the program as `ex2.c`, and complete the function. Do not change `main`.

```c file=ex2-starter.c starter
#include <stdio.h>

double fahrenheit(double celsius)
{
    return celsius;
}

int main(void)
{
    for (int c = -10; c <= 30; c += 20) {
        printf("%4d C = %5.1f F\n", c, fahrenheit(c));
    }
    return 0;
}
```

::: hint
The value for the calculation is in the parameter. The function should not read or print anything.
:::

::: hint
One line is enough: `return`, followed by the whole formula.
:::

::: solution
```c file=ex2.c
#include <stdio.h>

double fahrenheit(double celsius)
{
    return celsius * 9.0 / 5.0 + 32.0;
}

int main(void)
{
    for (int c = -10; c <= 30; c += 20) {
        printf("%4d C = %5.1f F\n", c, fahrenheit(c));
    }
    return 0;
}
```

```output for=ex2.c
 -10 C =  14.0 F
  10 C =  50.0 F
  30 C =  86.0 F
```

The argument `c` is an `int`, and the parameter is a `double`. C converts it by itself.
:::
:::

::: exercise 3 Repair the functions
This program should print a line of ten dashes, then `smallest: 3`, and then the line again. It has five mistakes. GCC reports four of them, but not all at once. Repair what it shows, and compile again. Save it as `ex3.c`.

```c file=ex3-starter.c starter
#include <stdio.h>

void print_line(int length);
{
    for (int i = 0; i < length; i++) {
        printf("-");
    }
    printf("\n");
}

int smallest(int a, b, int c)
{
    int result = a;

    if (b < result) {
        result = b;
    }
    if (c > result) {
        result = c;
    }
}

int main(void)
{
    print_line(10);
    printf("smallest: %d\n", smallest(7, 3, 5));
    print_line;
    return 0;
}
```

::: hint
Begin with the first lines of the two functions. One of them ends with a semicolon that does not belong there, and in the other one, a parameter has no type.
:::

::: hint
What does `smallest` hand back? How does a call look? And the last mistake is a comparison that points the wrong way.
:::

::: solution
```c file=ex3.c
#include <stdio.h>

void print_line(int length)
{
    for (int i = 0; i < length; i++) {
        printf("-");
    }
    printf("\n");
}

int smallest(int a, int b, int c)
{
    int result = a;

    if (b < result) {
        result = b;
    }
    if (c < result) {
        result = c;
    }
    return result;
}

int main(void)
{
    print_line(10);
    printf("smallest: %d\n", smallest(7, 3, 5));
    print_line(10);
    return 0;
}
```

```output for=ex3.c
----------
smallest: 3
----------
```

The five mistakes: the `;` after the first line of `print_line`, the missing type of `b`, the missing `return`, the `>`, and the call without brackets and argument.
:::
:::

::: exercise 4 From an empty file
Write a program `ex4.c` with two functions of your own:

- `is_leap`, which gets a year and hands back whether it is a leap year. (The rule is in [the chapter on combining conditions](03-02-combining-conditions.md).)
- `days_in_month`, which gets a month and a year and hands back the number of days. It uses `is_leap`. For a month that does not exist, it hands back 0.

`main` reads a month and a year with one `scanf("%d %d", ...)`, which hands back 2 if both could be read, and prints the number of days:

```
Month and year: 2 2024
29 days
```

If the input is wrong, or if the month does not exist, it prints `Wrong input.` and returns 1.

::: hint
Write the calls first: how would you like to use the two functions in `main`?
:::

::: hint
In `days_in_month`, a `switch` with `return` in each case is short and clear. After a `return`, you need no `break`.
:::

::: solution
```c file=ex4.c input="2 2024\n"
#include <stdbool.h>
#include <stdio.h>

bool is_leap(int year)
{
    return (year % 4 == 0 && year % 100 != 0) || year % 400 == 0;
}

int days_in_month(int month, int year)
{
    switch (month) {
    case 4:
    case 6:
    case 9:
    case 11:
        return 30;
    case 2:
        return is_leap(year) ? 29 : 28;
    default:
        break;
    }
    if (month < 1 || month > 12) {
        return 0;
    }
    return 31;
}

int main(void)
{
    int month = 0;
    int year = 0;

    printf("Month and year: ");
    if (scanf("%d %d", &month, &year) != 2 || days_in_month(month, year) == 0) {
        printf("Wrong input.\n");
        return 1;
    }

    printf("%d days\n", days_in_month(month, year));
    return 0;
}
```

```output for=ex4.c
Month and year: 2 2024
29 days
```

```output for=ex4.c input="2 1900\n"
Month and year: 2 1900
28 days
```

```output for=ex4.c input="12 2026\n"
Month and year: 12 2026
31 days
```

```output for=ex4.c input="13 2026\n" exit=1
Month and year: 13 2026
Wrong input.
```
:::
:::

::: challenge 5 Perfect numbers
A number is called *perfect* if it is equal to the sum of all its smaller divisors. 6 is perfect: 1 + 2 + 3. For 8, the sum is 1 + 2 + 4 = 7, so 8 is not perfect.

Write a function `divisor_sum` that hands back the sum of all divisors of a number that are smaller than the number itself, and a function `is_perfect` that uses it. `main` prints all perfect numbers up to 10,000, each with its divisors:

```
6 = 1 + 2 + 3
28 = 1 + 2 + 4 + 7 + 14
```

There are two more. To print one line, write a third function. Watch the `+` signs: there is none in front of the first number.

::: hint
`divisor_sum` is a loop with an `if`, as in [the chapter on `for`](03-06-counting-with-for.md). The largest possible divisor is half of the number.
:::

::: hint
For printing: every number above 1 has the smaller divisor 1. So print ` = 1` first, and begin the loop with 2. Then each further divisor gets a ` + ` in front.
:::

::: solution
```c file=ex5.c
#include <stdbool.h>
#include <stdio.h>

int divisor_sum(int number)
{
    int sum = 0;

    for (int i = 1; i <= number / 2; i++) {
        if (number % i == 0) {
            sum += i;
        }
    }
    return sum;
}

bool is_perfect(int number)
{
    return number > 1 && divisor_sum(number) == number;
}

void print_divisors(int number)
{
    printf("%d = 1", number);
    for (int i = 2; i <= number / 2; i++) {
        if (number % i == 0) {
            printf(" + %d", i);
        }
    }
    printf("\n");
}

int main(void)
{
    for (int n = 1; n <= 10000; n++) {
        if (is_perfect(n)) {
            print_divisors(n);
        }
    }
    return 0;
}
```

```output for=ex5.c
6 = 1 + 2 + 3
28 = 1 + 2 + 4 + 7 + 14
496 = 1 + 2 + 4 + 8 + 16 + 31 + 62 + 124 + 248
8128 = 1 + 2 + 4 + 8 + 16 + 32 + 64 + 127 + 254 + 508 + 1016 + 2032 + 4064
```

`main` has only one loop and one question. All details are hidden behind three names. That is what functions are for.
:::
:::

## Quiz [Core]

```quiz
Q: When does the body of a function run?
- [x] Each time it is called :: Yes, and not at all if nobody calls it.
- [ ] When the program reaches its definition :: The definition only describes it. The program begins at `main`.
- [ ] Once at the start of the program :: Only `main` is started by the system.
why: Define once, call as often as you like.

Q: `int f(int n) { if (n > 0) { return 1; } return 2; }` What is `f(5)`?
- [x] 1 :: Yes. The first `return` that is reached ends the function.
- [ ] 2, because it is the last line :: After `return 1`, the function has ended. The last line is not reached.
- [ ] Both, one after the other :: A function can hand back only one value.
why: `return` ends the function at once.

Q: What is the difference between a parameter and an argument?
- [ ] Parameters are for `int`, arguments for `double` :: The type has nothing to do with it.
- [x] The parameter is the variable in the function, and the argument is the value in the call :: Yes.
- [ ] There is none :: In daily speech, they are often mixed up. In error messages, the difference matters.
why: The argument gives the parameter its first value.

Q: Two places in your program contain the same six lines. What is the best thing to do?
- [ ] Put a comment at each place that points to the other :: Better than nothing, but one of them will still be forgotten.
- [ ] Leave it. Two copies are no problem :: Not today. But the first change will show it.
- [x] Make a function of them, and call it twice :: Yes. Then every later change happens in one place.
why: Code that exists only once can be wrong only once.
```

## Summary [Core]

::: summary
- A function is defined once and can be called from many places. After the call, the program goes on where it was.
- Parameters are variables of the function. They get their values from the arguments of the call.
- `return` ends the function and hands back a value. Its type stands in front of the name.
- `void` means "nothing": nothing comes back, or nothing goes in.
- One function, one job, and a name that says what it is.

| To do this | Write this |
|---|---|
| a function that only does something | `void print_line(void) { ... }` |
| a function with parameters | `void print_box(int width, int height) { ... }` |
| a function that hands back a value | `int larger(int a, int b) { ... return a; }` |
| a question | `bool is_prime(int number) { ... }` |
| call it | `print_line();` `int x = larger(3, 5);` |
:::

A parameter gets its value from the call. What happens to the caller's variable if the function changes the parameter? The answer surprises many people, and it is the heart of the next chapter.
