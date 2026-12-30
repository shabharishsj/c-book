# Prototypes and copies

A friend wants to write a function that sets a variable to zero. It looks right, but what does the program print?

```c file=reset.c broken
#include <stdio.h>

void reset(int points)
{
    points = 0;
}

int main(void)
{
    int points = 42;

    reset(points);
    printf("%d\n", points);
    return 0;
}
```

```output for=reset.c predict
42
```

If you predicted 0, you are in good company. GCC prints a warning, but it is hard to understand if you do not know the reason:

```output for=reset.c tool=compiler
reset.c: In function ‘reset’:
reset.c:3:16: warning: parameter ‘points’ set but not used [-Wunused-but-set-parameter]
    3 | void reset(int points)
      |            ~~~~^~~~~~
```

The variable gets a value, and nobody ever uses it. How can that be? `main` prints it! This chapter explains why it is 42, and why that is a good thing. After that, it frees you from the rule that every function has to stand above its first call.

::: goals
- Explain what a function gets when you give it a variable
- Predict whether a function can change something of the caller
- Write a prototype, and know what it is good for
- Know the difference between `f()` and `f(void)`, and the two forms of `main`
:::

## A function gets a copy [Core]

What happens in the line `reset(points);`? The value of `points` is worked out. It is 42. Then the function gets this *value*. Its parameter is a **new variable** that starts with a copy of it.

Both variables are called `points`, but that is not important. They are two different lockers in two different rooms, one room for each function:

```memory-diagram for=reset.c title="Two variables with the same name"
# reset has just begun: its points is a copy | 5
[main]
points | 0x7fffffffe54c | 42
[reset]
points | 0x7fffffffe52c | 42
# After points = 0: only the copy has changed | 6
[main]
points | 0x7fffffffe54c | 42
[reset]
points | 0x7fffffffe52c | 0
```

(The long numbers are the places in memory. They are different, so these are two different variables.) The function changes its own one, and at the closing brace, that one is gone. Here is the whole way, line by line:

```step-through for=reset.c vars="main::points, reset::points"
12 | Before the call. Only the variable in `main` exists. | main::points = 42 ; reset::points = -
5 | Inside `reset`, there are two of them. Both are 42. | main::points = 42 ; reset::points = 42
6 | The copy has changed. The original has not. | main::points = 42 ; reset::points = 0
13 | The copy is gone. | main::points = 42 ; reset::points = -
```

This way of handing over is called **pass by value**. In C, *every* argument is passed like this, without exception.

::: mental-model A photocopy
You give a colleague a photocopy of a page. They can write on it, cut it up or throw it away. Your original in the drawer stays as it is.

**Where this breaks down:** if you write "the original is in locker 12" on the page, your colleague can go there and change the original. That is also possible in C, and `scanf` does it with the `&`. It is still a copy: what gets copied is the *address* of the variable, its place in memory. You will learn it properly in [Part 6](06-02-the-swap-example.md).
:::

So a function cannot change your variables. Is that a disadvantage? No, it is one of the best properties of functions. When you read `print_status(room, target, heating);`, you know without looking into the function: my variables still have the same values afterwards. In a program with a thousand functions, this is worth a great deal.

So how do you get a result out of a function? You know the way already. Hand it back, and let the *caller* store it:

```c file=add-bonus.c
#include <stdio.h>

int with_bonus(int points)
{
    points += 10;
    return points;
}

int main(void)
{
    int points = 42;

    with_bonus(points);
    printf("%d\n", points);

    points = with_bonus(points);
    printf("%d\n", points);
    return 0;
}
```

```output for=add-bonus.c
42
52
```

The first call works out 52, and nobody takes it. In the second one, the assignment in `main` changes the variable. It is always clear who changes what.

A function may use its parameters like normal variables, as `with_bonus` does. Since they are copies, it does no harm.

```quiz
Q: A function has the parameter `int n` and runs `n = 0;`. What happens to the variable that the caller passed in?
- [ ] It becomes 0 :: The function never had the caller's variable, only a copy of its value.
- [x] Nothing :: Right. The function changed its own copy.
- [ ] It depends on whether both are called `n` :: Names do not matter here. Two functions can use the same name for different variables.
why: C passes arguments by value. A parameter is a new variable that starts with a copy.
```

## Announcing a function: the prototype [Core]

So far, every function had to stand above its first call. For a larger program, that is not practical. You would like to have `main` at the top, because it tells the story, and the details below. But look at what GCC says:

```c file=below.c should-fail
#include <stdio.h>

int main(void)
{
    printf("%d\n", square(12));
    return 0;
}

int square(int n)
{
    return n * n;
}
```

```output for=below.c tool=compiler lines=1-4
below.c: In function ‘main’:
below.c:5:20: error: implicit declaration of function ‘square’ [-Wimplicit-function-declaration]
    5 |     printf("%d\n", square(12));
      |                    ^~~~~~
```

GCC reads from top to bottom. In line 5, it has not yet heard of `square`. You know the words "implicit declaration" from a misspelt `printf`.

The solution is one line above `main`. It tells the compiler what the function looks like, and the body comes later:

```c file=prototype.c
#include <stdio.h>

int square(int n);

int main(void)
{
    printf("%d\n", square(12));
    return 0;
}

int square(int n)
{
    return n * n;
}
```

```output for=prototype.c
144
```

Line 3 is a **prototype**: the first line of the function, followed by a semicolon in place of the body. It is a *declaration*. It says "there is a function with this name, these parameters and this return type, somewhere".

| | Declaration (prototype) | Definition |
|---|---|---|
| Looks like | `int square(int n);` | `int square(int n) { ... }` |
| Says | what the function looks like | what it does |
| How often? | as often as you like, if all are the same | exactly once |

With the prototype, the compiler can check each call: is the number of arguments right? Do the types fit? Is the result used as the type that comes back? It does not need the body for that.

Now you also know what is in `stdio.h`: among other things, the prototypes of `printf`, `scanf` and `getchar`. That is what `#include` brings into your program. The bodies are in the library, already compiled.

```flow alt="GCC reads prototype.c from top to bottom. Line 3, the prototype: square takes an int and hands back an int. Line 7, the call: does square(12) fit to the prototype? Yes. Line 11, the definition: here is the body."
Line 3, the prototype: "`square` takes an `int` and hands back an `int`" -> Line 7, the call: does `square(12)` fit to that -> It does. GCC does not need the body yet -> Line 11, the definition: here is the body [good]
```

The names of the parameters are optional in a prototype. `int square(int);` is enough for the compiler. Write them all the same, because they help the reader: `int days_in_month(int month, int year);` explains itself, and `int days_in_month(int, int);` does not.

### When do you need one?

- If a function is defined *above* its first call, the definition is enough.
- If two functions call each other, one of them must be announced, because they cannot both stand above the other one. (That is rare. You will see it in [the chapter on recursion](04-05-recursion.md).)
- If you want `main` at the top, announce all the others.
- If a program consists of several files, prototypes are necessary. That is the topic of [Part 9](09-07-header-files.md).

In this book, short programs have their functions above `main`, without prototypes. Longer ones have a list of prototypes at the top. It is a table of contents for the program.

## Empty brackets are not the same as void [Core]

You write `int main(void)` and `void print_line(void)`. In other people's code, you will also see `void print_line()`. Is it the same?

In C17, it is not. `(void)` says: "this function takes *no* arguments". Empty brackets say: "I do not tell you what it takes". So the compiler cannot check the calls:

```c file=empty.c broken
#include <stdio.h>

void print_line()
{
    printf("**********\n");
}

int main(void)
{
    print_line(5, 7);
    return 0;
}
```

```output for=empty.c
**********
```

Two arguments for a function that wants none. The standard says: if the number of arguments is wrong, the behaviour is undefined. And yet GCC says nothing with our options. One more option finds the empty brackets:

```console
$ gcc -std=c17 -Wall -Wextra -Wpedantic -Wstrict-prototypes empty.c -o empty
empty.c:3:6: warning: function declaration isn’t a prototype [-Wstrict-prototypes]
    3 | void print_line()
      |      ^~~~~~~~~~
```

Line 3 is the first line of the definition. For the compiler, such a line also announces the function, like a prototype. But it is a real prototype only if the brackets say something about the parameters: their types, or `void`. You can see in the body that no parameter is used. The compiler does not draw this conclusion. In C17, empty brackets mean "not said", also here.

With `(void)`, the same call is a clear error: `too many arguments to function ‘print_line’`.

In C23, the two forms finally mean the same, and in C++ they always have. But as long as you write C17, **always write `void` in the brackets of a function without parameters.**

## Two forms of main [Core]

`main` is a function, too. It is called by the system, or more exactly by a small piece of code that GCC adds. The C standard knows two forms:

| Form | When |
|---|---|
| `int main(void)` | the program does not need any words from the command line |
| `int main(int argc, char *argv[])` | the program gets the arguments from the command line |

GCC is a program with a `main`, too. When you type `gcc -Wall hello.c`, its `main` gets the words `-Wall` and `hello.c` through this second form. To read it, you need arrays and pointers, so it has to wait until [Part 9](09-20-arguments-and-environment.md). Until then, use the first one.

The return type is `int` in both, and the value is the exit status. That is why `return 1;` in `main` has always told the shell that something went wrong.

::: fun-fact Borrowed from a relative
In the first years, C had no prototypes. A declaration said only what a function hands back, as in `int square();`, and nobody checked the arguments. If you gave a number of the wrong type, the function read nonsense. A separate program called *lint* had to be used to search for such mistakes.

The idea of the prototype came from C++, the younger language, which had been built on C. When a committee wrote the first C standard in the 1980s, it took the idea over. Dennis Ritchie, who made C, wrote a history of it later. In it, he names this as the only really important change that the committee made to the language. The empty brackets are what remained from the old days.
:::

::: in-firmware Who calls main on a chip?
On a chip without an operating system, nobody starts a program. The processor reads an address from a fixed place in memory and begins to run there. Some code at that place prepares the memory and then calls `main`, like any other function. And what should happen when `main` returns? There is no shell that waits for the exit status. So `main` in firmware usually contains an
endless loop, and never returns. You will write that start code yourself in [Part 16](16-08-startup-code.md).
:::

## Mistakes everyone makes [Core]

::: mistake Prototype and definition do not agree
```c file=conflict.c should-fail
#include <stdio.h>

double half(int n);

int main(void)
{
    printf("%.1f\n", half(5));
    return 0;
}

int half(int n)
{
    return n / 2;
}
```

```output for=conflict.c tool=compiler
conflict.c:11:5: error: conflicting types for ‘half’; have ‘int(int)’
   11 | int half(int n)
      |     ^~~~
conflict.c:3:8: note: previous declaration of ‘half’ with type ‘double(int)’
    3 | double half(int n);
      |        ^~~~
```

**Why:** somebody changed one of the two and forgot the other. The `note` shows where the first declaration is.

(`int(int)` is the short form for "takes an `int`, hands back an `int`". The type in front of the brackets is what comes back.)

**Fixed:** decide what the function should hand back, and make both lines the same. Here, half of 5 should be 2.5. So it is `double` in both lines, and the body has to be `return n / 2.0;`.

**How to avoid it:** copy the first line of the definition, and put a semicolon after it. When you change one, change the other in the same moment. The compiler will remind you.
:::

::: mistake Throwing away the result
```c file=lost-result.c broken
#include <stdio.h>

int doubled(int n)
{
    return n * 2;
}

int main(void)
{
    int width = 21;

    doubled(width);
    printf("%d\n", width);
    return 0;
}
```

```output for=lost-result.c
21
```

**What you see:** 21 in place of 42, and no warning.

**Why:** the function got a copy, and its result was not stored anywhere.

**Fixed:** `width = doubled(width);`

**How to avoid it:** if a function hands something back, ask at each call: where does it go?
:::

Some shorter ones:

- **No semicolon after a prototype.** The compiler then expects the body, with its opening brace. It finds the next line of your program instead, and the messages become strange.
- **A prototype inside of `main`.** It is allowed, but then only `main` knows the function. Put all prototypes at the top of the file.
- **`void f(int a, b);`** Each parameter needs its own type, also in a prototype.
- **`undefined reference to ‘square’`.** There is a prototype, but no definition. The compiler was satisfied, and the linker did not find the function. Often the name is misspelt in one of the two places.

::: wondering
**Is it slow to copy all the arguments?** No. An `int` or a `double` is copied in one step. For large pieces of data, such as a picture, one passes the address instead, and that is one step as well.

**Is there really no way for a function to change something outside?** There are two. One is an address, as with `scanf`. The other one is a variable that belongs to no function and that all of them can see. It has its dangers, and it comes [in the next chapter](04-03-scope-and-lifetime.md).

**Do I have to write a prototype for `main`?** No. Nobody in your program calls it.
:::

::: tip Let the prototypes tell the story
Read only the list of prototypes at the top of a program. Can you guess what the program does? If yes, the names are good. If you see `void do_it(int x, int y);`, they are not.
:::

## More about the check [Deeper]

GCC has two options that make the check stricter. `-Wstrict-prototypes` warns about each empty pair of brackets, and `-Wmissing-prototypes` about each function that has no prototype before its definition. For programs that consist of several files, both are very useful.

The arguments are converted to the types of the parameters, but only if the compiler knows these types: from a prototype, or from a definition above the call. That is why `square(2.9)` gets 2 and hands back 4. In the same way, a function with a `double` parameter can be called with `20`, and it gets 20.0. If the function was announced with empty brackets, the compiler does not know the types. Then it passes the `int` 20 as it is, and the function reads its bits as if they were a `double`. The result is nonsense.

`printf` is a special case. Its prototype ends with three dots, `...`, and they mean "and any number of further arguments of any type". For these, the compiler does *not* know the right type. So nothing is converted, and `printf("%f\n", 5)` goes wrong. GCC helps only because it knows the format strings of `printf` and reads them.

## How far main may be changed [Expert]

Besides the two forms, the standard allows "some other implementation-defined manner". That means: a compiler may offer more forms, and its manual has to describe them. Many systems have a third parameter, `char *envp[]`, with settings of the shell such as `PATH`. On a chip without an operating system, which the standard calls a *freestanding environment*, even the name and the type of the first function are left to the compiler. So `void main(void)` can be right with a certain compiler for a certain chip, and it is wrong on your PC.

In C, a program may call its own `main`. It is allowed, but there is hardly ever a good reason for it. In C++, it is forbidden.

In very old code, you may see definitions like this one, in the so-called K&R style: `int square(n) int n; { return n * n; }`. It still works in C17, and it was removed in C23.

## Exercises [Core]

Save your answers in `my-work/04-02/`, and check them from there with
`python3 ../../tools/try.py 04-02 1`.

::: exercise 1 Predict, then change
Which three numbers are printed? Trace it, with a column for each variable *in each function*.

```c file=ex1-start.c
#include <stdio.h>

int change(int a, int b)
{
    a = a + b;
    b = 0;
    return a;
}

int main(void)
{
    int a = 5;
    int b = 7;
    int c = change(b, a);

    printf("%d %d %d\n", a, b, c);
    return 0;
}
```

```output for=ex1-start.c predict
5 7 12
```

Save it as `ex1.c`, and change only `main`, so that `a` is 12 at the end and `c` is no longer needed. It should print `12 7`.

::: hint
Look closely: in the call, `b` comes first. Which value does the parameter `a` get?
:::

::: hint
Where can you store the result of the call, so that `a` changes?
:::

::: solution
```c file=ex1.c
#include <stdio.h>

int change(int a, int b)
{
    a = a + b;
    b = 0;
    return a;
}

int main(void)
{
    int a = 5;
    int b = 7;

    a = change(b, a);

    printf("%d %d\n", a, b);
    return 0;
}
```

```output for=ex1.c
12 7
```

In the first version, the parameter `a` was 7 and the parameter `b` was 5. The names in `main` had nothing to do with it.
:::
:::

::: exercise 2 Complete the table of contents
In this program, `main` stands at the top, but the prototypes are missing. Save it as `ex2.c` and add them. Do not change anything else.

```c file=ex2-starter.c starter
#include <stdbool.h>
#include <stdio.h>

int main(void)
{
    print_title(2026);
    for (int n = 1; n <= 20; n++) {
        if (is_square(n)) {
            printf("%d ", n);
        }
    }
    printf("\n%.2f\n", average(3, 4));
    return 0;
}

void print_title(int year)
{
    printf("Numbers %d\n", year);
}

bool is_square(int n)
{
    int root = 1;

    while (root * root < n) {
        root++;
    }
    return root * root == n;
}

double average(int a, int b)
{
    return (a + b) / 2.0;
}
```

::: hint
You need three lines. Each is the first line of a definition with a semicolon at its end.
:::

::: hint
Put them between the `#include` lines and `main`.
:::

::: solution
```c file=ex2.c
#include <stdbool.h>
#include <stdio.h>

void print_title(int year);
bool is_square(int n);
double average(int a, int b);

int main(void)
{
    print_title(2026);
    for (int n = 1; n <= 20; n++) {
        if (is_square(n)) {
            printf("%d ", n);
        }
    }
    printf("\n%.2f\n", average(3, 4));
    return 0;
}

void print_title(int year)
{
    printf("Numbers %d\n", year);
}

bool is_square(int n)
{
    int root = 1;

    while (root * root < n) {
        root++;
    }
    return root * root == n;
}

double average(int a, int b)
{
    return (a + b) / 2.0;
}
```

```output for=ex2.c
Numbers 2026
1 4 9 16
3.50
```
:::
:::

::: exercise 3 Repair the account
This program should print `balance: 130` and then `balance: 90`. It has four mistakes: two in the functions, and two in `main`. GCC does not find all of them. Save it as `ex3.c`.

```c file=ex3-starter.c starter
#include <stdio.h>

int deposit(int balance, int amount);
void withdraw(int balance, int amount);

int main(void)
{
    int balance = 100;

    deposit(balance, 30);
    printf("balance: %d\n", balance);

    withdraw(balance, 40);
    printf("balance: %d\n", balance);
    return 0;
}

int deposit(int balance, int amount)
{
    balance += amount;
}

void withdraw(int balance, int amount)
{
    balance -= amount;
}
```

::: hint
What do the two functions hand back, and what should they hand back?
:::

::: hint
Who changes the variable in `main`? In both calls, the result has to be stored.
:::

::: solution
```c file=ex3.c
#include <stdio.h>

int deposit(int balance, int amount);
int withdraw(int balance, int amount);

int main(void)
{
    int balance = 100;

    balance = deposit(balance, 30);
    printf("balance: %d\n", balance);

    balance = withdraw(balance, 40);
    printf("balance: %d\n", balance);
    return 0;
}

int deposit(int balance, int amount)
{
    return balance + amount;
}

int withdraw(int balance, int amount)
{
    return balance - amount;
}
```

```output for=ex3.c
balance: 130
balance: 90
```

The mistakes: `deposit` has no `return`; `withdraw` hands nothing back at all; and both results were not stored.
:::
:::

::: exercise 4 From an empty file
Write a program `ex4.c` that asks for a number of seconds and prints it as a time, such as `1:02:05`. `main` stands at the top, and it uses three functions that you announce with prototypes:

- `int read_seconds(void);` prints the question `Seconds: `, reads the number, and hands it back. For a wrong or a negative input, it hands back -1.
- `void print_two_digits(int n);` prints a number with two digits.
- `void print_time(int seconds);` prints the whole time and a new line. It uses `print_two_digits`.

```
Seconds: 3725
1:02:05
```

For a wrong input, `main` prints `Wrong input.` and returns 1.

::: hint
Begin with the prototypes and `main`. Is it readable, although no body has been written yet?
:::

::: hint
The format `%02d` prints a number with at least two digits, and puts a 0 in front if necessary. And you know from Part 3 that `scanf` hands back how many values it could read.
:::

::: hint
-1 can be used as a sign for "wrong" here, because a real result is never negative.
:::

::: solution
```c file=ex4.c input="3725\n"
#include <stdio.h>

int read_seconds(void);
void print_two_digits(int n);
void print_time(int seconds);

int main(void)
{
    int seconds = read_seconds();

    if (seconds < 0) {
        printf("Wrong input.\n");
        return 1;
    }
    print_time(seconds);
    return 0;
}

int read_seconds(void)
{
    int seconds = 0;

    printf("Seconds: ");
    if (scanf("%d", &seconds) != 1 || seconds < 0) {
        return -1;
    }
    return seconds;
}

void print_two_digits(int n)
{
    printf("%02d", n);
}

void print_time(int seconds)
{
    printf("%d:", seconds / 3600);
    print_two_digits(seconds / 60 % 60);
    printf(":");
    print_two_digits(seconds % 60);
    printf("\n");
}
```

```output for=ex4.c
Seconds: 3725
1:02:05
```

```output for=ex4.c input="59\n"
Seconds: 59
0:00:59
```

```output for=ex4.c input="soon\n" exit=1
Seconds: soon
Wrong input.
```
:::
:::

::: challenge 5 The next prime number
Write a program with `main` at the top and two functions:

- `bool is_prime(int n);`
- `int next_prime(int n);` hands back the smallest prime number that is *larger* than `n`. It uses `is_prime`, and it may change its parameter while it searches.

`main` reads a number and prints the next three prime numbers after it, by calling `next_prime` three times. The input itself must be printed at the end, unchanged:

```
Number: 90
97 101 103
after 90
```

If the input is not a number, or if it is below 0 or above 1,000,000, return 1 without a message.

::: hint
In `next_prime`: make `n` larger by 1 at least once, and go on as long as it is no prime number. Which [kind of loop](03-05-repeating-with-while.md) is that?
:::

::: hint
In `main`, use a second variable that moves from one prime number to the next: `p = next_prime(p);`.
:::

::: solution
```c file=ex5.c input="90\n"
#include <stdbool.h>
#include <stdio.h>

bool is_prime(int n);
int next_prime(int n);

int main(void)
{
    int number = 0;

    printf("Number: ");
    if (scanf("%d", &number) != 1 || number < 0 || number > 1000000) {
        return 1;
    }

    int p = number;
    for (int i = 1; i <= 3; i++) {
        p = next_prime(p);
        printf(i < 3 ? "%d " : "%d\n", p);
    }
    printf("after %d\n", number);
    return 0;
}

bool is_prime(int n)
{
    if (n < 2) {
        return false;
    }
    for (int i = 2; i <= n / i; i++) {
        if (n % i == 0) {
            return false;
        }
    }
    return true;
}

int next_prime(int n)
{
    do {
        n++;
    } while (!is_prime(n));
    return n;
}
```

```output for=ex5.c
Number: 90
97 101 103
after 90
```

```output for=ex5.c input="0\n"
Number: 0
2 3 5
after 0
```

`next_prime` changes its parameter as it likes. In `main`, nobody notices.
:::
:::

## Quiz [Core]

```quiz
Q: What does a prototype do?
- [x] It tells the compiler the name, the parameters and the return type :: Yes. So the compiler can check calls before it has seen the body.
- [ ] It runs the function once as a test :: Nothing runs. It is only an announcement.
- [ ] It makes a copy of the function :: There is still only one function.
why: Declaration: what it looks like. Definition: what it does.

Q: `int x = 3; x = f(x);` with `int f(int n) { n++; return n * 2; }`. What is `x`?
- [ ] 3 :: The result of the call is stored in `x`.
- [ ] 6 :: `n` becomes 4 before it is doubled.
- [x] 8 :: Yes. The parameter is 3, then 4, and 4 * 2 comes back.
why: The function works with its copy, and the caller stores the result.

Q: Why should you write `void f(void)` and not `void f()` in C17?
- [ ] `void f()` is not allowed :: It is allowed. That is the problem.
- [x] Only with `void` does the compiler know that there are no arguments :: Yes. Then it reports wrong calls as errors.
- [ ] It is faster :: The machine code is practically the same.
why: Empty brackets mean "not said". Only in C23 do they mean "none".

Q: GCC says `undefined reference to ‘area’`. There is a prototype `int area(int w, int h);`. What is missing?
- [ ] An `#include` line :: The compiler had no complaint. The message comes from the linker.
- [ ] A call of the function :: There is one, otherwise nobody would look for it.
- [x] The definition, the function with its body :: Yes. Or its name is spelt differently.
why: The compiler needs the declaration, and the linker needs the definition.
```

## Summary [Core]

::: summary
- Arguments are passed by value. The parameter is a new variable with a copy.
- A function cannot change the caller's variables this way. It hands back a result, and the caller stores it.
- A prototype announces a function: first line plus semicolon. There may be many of them, but only one definition.
- In C17, write `(void)` for "no parameters". Empty brackets switch off the check.
- `main` is a function that hands the exit status to the system.

| To do this | Write this |
|---|---|
| announce a function | `int square(int n);` |
| define it | `int square(int n) { return n * n; }` |
| change a variable with it | `x = square(x);` |
| a function without parameters | `void print_line(void);` |
:::

You have seen that a parameter disappears at the end of its function, and that two functions can use the same name for different variables. The next chapter gives this a system: where does a name count, and how long does a variable live?
