# Scope and lifetime

How many different variables called `n` are there in this program?

```c file=many-n.c
#include <stdio.h>

int doubled(int n)
{
    return n * 2;
}

int main(void)
{
    int n = 5;

    for (int i = 0; i < 2; i++) {
        int n = 100 + i;
        printf("inside: %d\n", n);
    }
    printf("outside: %d\n", n);
    printf("doubled: %d\n", doubled(n));
    return 0;
}
```

```output for=many-n.c
inside: 100
inside: 101
outside: 5
doubled: 10
```

There are three: the parameter in line 3, the variable in line 10, and the one in line 13. (Strictly speaking, the last one is even a new one in each iteration.) They do not disturb each other, and the program is correct. But it is hard to read, because the reader must always ask: which `n` is this?

Two questions bring order into this. *Where* in the program can a name be used? And *when* does the variable exist? That sounds like the same question, but it is not.

::: goals
- Say for each variable where its name can be used
- Say for each variable when it is created and when it ends
- Recognise a hidden variable, and let GCC warn you about it
- Know why global variables are tempting, and why you should have few of them
:::

## Scope: where does the name count? [Core]

The **scope** of a name is the part of the source code in which you can use it. For a variable that is declared in a block, the rule is short: **from its declaration to the closing brace of that block.**

```c file=scope.c should-fail
#include <stdio.h>

int main(void)
{
    int a = 1;

    if (a > 0) {
        int b = a + 1;
        printf("%d %d\n", a, b);
    }
    printf("%d %d\n", a, b);
    return 0;
}
```

```output for=scope.c tool=compiler lines=1-4
scope.c: In function ‘main’:
scope.c:11:26: error: ‘b’ undeclared (first use in this function)
   11 |     printf("%d %d\n", a, b);
      |                          ^
[...]
```

In the inner block, both names can be used. `a` was declared in the block around it, and its scope is still open. After the inner closing brace, only `a` is left. For GCC, `b` in line 11 is a name that nobody has declared.

You look *outwards*, but never *inwards*. A block sees everything that the blocks around it have declared before. It cannot look into its neighbours or into the blocks inside of it.

These places all follow the same idea:

| Declared | Scope |
|---|---|
| in a block | up to the closing brace of this block |
| as a parameter | the whole body of the function |
| in the round brackets of a `for` | the brackets and the body of the loop |
| outside of all functions | from there to the end of the file |

You will see a name outside of all functions in a moment, under "Global variables". In a picture, each scope lies inside of a larger one. From the inside, you can use everything that is further outside:

```flow tree alt="The file contains the functions. The function main contains a block of an if. In the block, you can use the variables of the block, those of main, and names that belong to the file. In main, you cannot use the variables of the block."
The file: names outside of all functions -> `main`: its own variables, and the names of the file -> A block in `main`: its own variables, those of `main`, and the names of the file
The file: names outside of all functions -> Another function: its own variables, and the names of the file
```

That is why many functions can use `i` or `n` or `result` without knowing of each other. It is one of the reasons why functions make large programs possible.

**Declare each variable in the smallest block that is enough.** And declare it only when you have a first value for it. Then a reader has to remember it for only a few lines, and it cannot be used by accident in the wrong place.

## Lifetime: when does the variable exist? [Core]

The scope is about the *text* of the program. The **lifetime** is about the *time* while it runs: from the moment at which a variable gets its place in memory to the moment at which the place is given back.

For the variables you know so far, it is simple. They come to life when the program enters their block, and they end when it leaves the block. When the block is entered again, a *new* variable is created:

```c file=no-memory.c
#include <stdio.h>

void count_call(void)
{
    int calls = 0;

    calls++;
    printf("call number %d\n", calls);
}

int main(void)
{
    count_call();
    count_call();
    count_call();
    return 0;
}
```

```output for=no-memory.c
call number 1
call number 1
call number 1
```

It never gets beyond 1. In each call, there is a new variable that starts at 0. At the end of the call, it is gone, together with its value. Such variables are called **automatic**, because their memory comes and goes by itself.

But is the lifetime not just the same as the scope? Look at what happens during the call `doubled(n)` in the first program. (In the table, `main::n` means "the `n` of `main`". It is not C code.)

```step-through for=many-n.c vars="main::n, doubled::n"
17 | We are in `main`, just before the call. | main::n = 5 ; doubled::n = -
5 | Now we are in `doubled`. The name `n` means the parameter here. But the `n` of `main` still exists, with its value. | main::n = 5 ; doubled::n = 5
18 | Back in `main`. The parameter is gone. | main::n = 5 ; doubled::n = -
```

While `doubled` runs, the variable of `main` is *alive*, but its name cannot be used there. It is out of scope, but not dead. It waits.

::: mental-model Offices and name plates
Each function call gets an office of its own, with its own lockers. The names on the lockers count only in this office. In the next office, there can be a locker with the same name. When you go from one office to another, the first one is not cleared out. It waits for you to come back. Only when the work there is finished do you give the office back, and with it all its lockers.

*Scope* is the question "which name plates can I read from here?", and *lifetime* is "does the locker still exist?"

**Where this breaks down:** a real office is cleaned before the next person moves in. In C, nobody cleans. The next call may get the same place in memory, and the old values may still lie there. That is why a variable without a first value may contain things that somebody else has left there.
:::

```quiz
Q: A variable is declared in the body of a loop: `for (...) { int x = 0; x++; }`. What is the value of `x` at the end of the tenth iteration?
- [ ] 10 :: In each iteration, a new `x` begins with 0.
- [ ] Undefined :: It gets the value 0 each time, so all is well defined.
- [x] 1 :: Yes. The variable does not survive the closing brace.
why: To count over all iterations, the variable must be declared before the loop.
```

## Hidden names [Core]

In the first program, there was an `int n` in the loop, although `main` already had one. This is allowed. Inside the inner block, the new one **hides** the old one. The old one is not changed. You just cannot reach it by its name. This is called **shadowing**.

It is nearly always a mistake:

```c file=shadow.c broken
#include <stdio.h>

int main(void)
{
    int largest = 0;

    for (int i = 1; i <= 5; i++) {
        int value = i * (6 - i);
        if (value > largest) {
            int largest = value;
            printf("new largest: %d\n", largest);
        }
    }
    printf("result: %d\n", largest);
    return 0;
}
```

```output for=shadow.c
new largest: 5
new largest: 8
new largest: 9
new largest: 8
new largest: 5
result: 0
```

The result is 0. One word too many, the `int` in line 10, made a new variable that lived for only two lines. The outer one was never changed.

With our usual options, GCC does not tell you. But it has an option for exactly this:

```console
$ gcc -std=c17 -Wall -Wextra -Wpedantic -Wshadow shadow.c -o shadow
shadow.c: In function ‘main’:
shadow.c:10:17: warning: declaration of ‘largest’ shadows a previous local [-Wshadow]
   10 |             int largest = value;
      |                 ^~~~~~~
shadow.c:5:9: note: shadowed declaration is here
    5 |     int largest = 0;
      |         ^~~~~~~
```

"Shadows a previous local" means "hides an earlier variable of this function". From now on, it is a good idea to add `-Wshadow` to your command.

## Global variables [Core]

A variable that is declared *outside* of all functions is called a **global variable**. Its scope goes from its declaration to the end of the file, so all functions below it can use it. And its lifetime is the whole time while the program runs:

```c file=global.c
#include <stdio.h>

int calls = 0;

void count_call(void)
{
    calls++;
}

int main(void)
{
    count_call();
    count_call();
    count_call();
    printf("%d calls\n", calls);
    return 0;
}
```

```output for=global.c
3 calls
```

Now it counts to 3. (If you write only `int calls;` outside of all functions, it starts at 0 as well. That is guaranteed for global variables, and not for the variables in functions.)

This looks very practical. No parameters, no `return`, every function gets at everything. Why not do it always?

Because *every* function gets at everything. In this program, `price` is the normal price of something. `with_tax` adds 20 percent to any amount. What does the program print?

```c file=surprise.c
#include <stdio.h>

int price = 100;

int with_tax(int amount)
{
    price = amount * 120 / 100;
    return price;
}

int main(void)
{
    printf("%d\n", with_tax(50));
    printf("%d\n", price);
    return 0;
}
```

```output for=surprise.c predict
60
60
```

Nobody who reads `with_tax(50)` in `main` expects that it also changes `price`. You have to read the function to find out. In a program with 200 functions, you would have to read all of them to know who changes `price`.

With parameters and return values, you see at the call what goes in and what comes out. With a global variable, a value can change without any sign of it at the call.

| | Parameters and `return` | Global variable |
|---|---|---|
| What does the function use? | you see it in its first line | you must read the body |
| Who can change the variable? | only the function in which it was declared | every function |
| Can I try out the function alone? | yes, I call it with any values | only if I set the variable first |

So keep to this rule: **values travel through parameters and return values. A global variable is the exception, and it needs a reason.** Good reasons are rare: something that really exists only once and that nearly every function needs, for example a setting such as "print more details".

::: bug-story More than ten thousand global variables
In 2007, a car made by Toyota had an accident in the USA. The driver was hurt, and the passenger died. The driver said that the car had sped up by itself. Was it the driver's mistake, or the car's? In a modern car, the pedal is not connected to the engine directly. A program reads the pedal, and then it decides how much power the engine gives. So if a wrong value gets into this program, the car could speed
up without the pedal. The driver and the family of the passenger went to court, and in 2013, the court had to look at this program.

An expert had studied it for many months. He told the court that it contained more than 11,000 global variables. Any part of the program could change them, so nobody could say with certainty which part influenced which other part, and nobody could test the program completely. The court decided against Toyota, and the company had to pay.

Whether the program really caused this accident was never proved beyond doubt. But the expert's argument holds for every program: the more global variables there are, the less anybody can say about it.
:::

::: in-firmware Why firmware has more of them
In firmware, you will meet more global variables than on the PC. There are functions that are called by the hardware itself, for example when somebody presses a button. (They are called *interrupt functions*.) Such a function gets no arguments. If it wants to tell the rest of the program something, it needs a variable that both can see. That is one of the good reasons. But even there, one keeps such variables few and small, and takes care that the two sides do not disturb each other. [Part 18](18-03-sharing-data-with-interrupts.md) shows how.
:::

## Mistakes everyone makes [Core]

::: mistake A second int
You saw it in `shadow.c`: you want to change a variable, and you write its type in front of it once more.

**What you see:** the variable keeps its old value, and GCC says nothing. (In the *same* block, you would get the error `redefinition`. In an inner block, it is allowed.)

**Why:** a type in front of a name always creates a new variable.

**Fixed:**

```c file=shadow-fixed.c
#include <stdio.h>

int main(void)
{
    int largest = 0;

    for (int i = 1; i <= 5; i++) {
        int value = i * (6 - i);
        if (value > largest) {
            largest = value;
        }
    }
    printf("result: %d\n", largest);
    return 0;
}
```

```output for=shadow-fixed.c
result: 9
```

**How to avoid it:** compile with `-Wshadow`.
:::

::: mistake Declaring it too deep
```c file=too-deep.c should-fail
#include <stdio.h>

int main(void)
{
    int age = 20;

    if (age >= 18) {
        int price = 12;
    } else {
        int price = 5;
    }
    printf("%d\n", price);
    return 0;
}
```

```output for=too-deep.c tool=compiler
too-deep.c: In function ‘main’:
too-deep.c:8:13: warning: unused variable ‘price’ [-Wunused-variable]
    8 |         int price = 12;
      |             ^~~~~
too-deep.c:10:13: warning: unused variable ‘price’ [-Wunused-variable]
   10 |         int price = 5;
      |             ^~~~~
too-deep.c:12:20: error: ‘price’ undeclared (first use in this function)
   12 |     printf("%d\n", price);
      |                    ^~~~~
too-deep.c:12:20: note: each undeclared identifier is reported only once for each function it appears in
```

**Why:** there are two variables called `price`, one in each block. The scope of each ends at the closing brace of its block. So at the `printf`, no name `price` is known. ("Identifier" in the last line is GCC's word for a name.)

**Fixed:** declare it once, in front of the `if`, and only assign to it in the blocks. Or, shorter: `int price = age >= 18 ? 12 : 5;`

**How to avoid it:** ask where the value will be used *last*. The declaration belongs in a block that includes that place.
:::

Some shorter ones:

- **Global variables with short names.** An `int i;` at the top of the file is dangerous. If you forget to declare your own `i` in a function, the function uses the global one, and GCC says nothing.
- **The same name for a global variable and a parameter.** The parameter hides it. `-Wshadow` warns you.
- **Declaring all variables at the beginning of the function.** In very old C, one had to. Today, declare them where you need them, with their first value.

::: wondering
**Does it cost time to create a variable again in each iteration?** No. In practice, a function usually gets the memory for all its variables in one step, when it is called. But that is only how it is done behind the scenes. For your program, the rule still holds: with each entry into the block, the variable is new, and its old value is gone.

**Can a function remember something from one call to the next without a global variable?** Yes, with the word `static`. It gives a variable a long lifetime and a small scope. It is in [the last chapter of this part](04-15-storage-durations.md).

**Can I use a global variable in another file?** Yes. That is the topic of [Part 9](09-09-sharing-names-between-files.md).
:::

::: tip Cover it with your hand
Put your hand over everything except one function. Can you still understand it? If you have to lift your hand to find out where a value comes from, the function uses something that should be a parameter.
:::

## The word scope in the standard [Deeper]

The C standard has four kinds of scope. You know two of them. *Block scope* is the scope of everything that is declared in a block, and of the parameters of a function. *File scope* is the scope of global variables and of functions. The names of parameters in a prototype have *function prototype scope*, which ends at the closing round bracket. That is why they need not be the same as in the definition. And labels for [`goto`](03-08-loops-you-can-trust.md) have *function scope*: they can be used in the whole function, even before the place where they
stand.

A detail that surprises: the scope of a name begins directly after it, *before* its first value is worked out. So in `int n = n + 1;` in an inner block, the `n` on the right is already the new variable. It has no value yet, and reading it is undefined behaviour. GCC warns you, with `-Wall`.

Two variables that are alive at the same time always have different places in memory. But two variables in neighbouring blocks are never alive at the same time, so the compiler is allowed to use one place for both. So never expect that a value can still be found "in the same place" later.

## Lifetimes that differ from the scope [Expert]

For automatic variables, the lifetime begins when the block is *entered*, not when the declaration is reached. So if you jump into the middle of a block, the variable exists, but its first value has never been stored. This can happen with `goto`, and also in a `switch`: a line such as `int n = 5;` in front of the first `case` is always jumped over. (There is one exception: [arrays whose length is a variable](05-04-grids.md). For them, the lifetime begins at the declaration, and such a jump is not allowed.)

In Part 6, you will be able to keep the *address* of a variable. An address does not know when the variable ends. If you use it afterwards, the behaviour is undefined, although no name was used out of its scope. This is one of the most frequent serious mistakes in C, and it is only possible because scope and lifetime are two different things.

## Exercises [Core]

Save your answers in `my-work/04-03/`, and check them from there with
`python3 ../../tools/try.py 04-03 1`.

::: exercise 1 Predict, then change
What does each `printf` print? For each `x`, first decide which variable it is.

```c file=ex1-start.c
#include <stdio.h>

int x = 1;

void show(void)
{
    printf("%d\n", x);
}

int main(void)
{
    int x = 2;

    if (x == 2) {
        int x = 3;
        printf("%d\n", x);
    }
    printf("%d\n", x);
    show();
    return 0;
}
```

```output for=ex1-start.c predict
3
2
1
```

Save it as `ex1.c`. Remove *one word* at each of two places, so that only the global `x` is left. It should then print 3 three times.

::: hint
Which word turns an assignment into the declaration of a new variable?
:::

::: hint
Without the word `int` in front of them, `x = 2;` and `x = 3;` change the variable that already has this name there.
:::

::: solution
```c file=ex1.c
#include <stdio.h>

int x = 1;

void show(void)
{
    printf("%d\n", x);
}

int main(void)
{
    x = 2;

    if (x == 2) {
        x = 3;
        printf("%d\n", x);
    }
    printf("%d\n", x);
    show();
    return 0;
}
```

```output for=ex1.c
3
3
3
```

It is shorter now, but not better: everything changes everything.
:::
:::

::: exercise 2 Complete the counter
The program reads numbers until it meets a 0, and it should print how many of them were even. Save it as `ex2.c`. The variable `even` is missing. Declare it in the right place, count, and print it in place of the 0 in the last `printf`. For the numbers `4 7 10 3 8 0`, it should print `even: 3`.

```c file=ex2-starter.c starter input="4 7 10 3 8 0\n"
#include <stdio.h>

int main(void)
{
    int number = 0;

    printf("Numbers, 0 to stop: ");
    do {
        if (scanf("%d", &number) != 1) {
            return 1;
        }
    } while (number != 0);

    printf("even: %d\n", 0);
    return 0;
}
```

::: hint
Where is the value of `even` used last? So in which block does it have to be declared?
:::

::: hint
The 0 at the end is even as well, but it is not to be counted.
:::

::: solution
```c file=ex2.c input="4 7 10 3 8 0\n"
#include <stdio.h>

int main(void)
{
    int number = 0;
    int even = 0;

    printf("Numbers, 0 to stop: ");
    do {
        if (scanf("%d", &number) != 1) {
            return 1;
        }
        if (number != 0 && number % 2 == 0) {
            even++;
        }
    } while (number != 0);

    printf("even: %d\n", even);
    return 0;
}
```

```output for=ex2.c
Numbers, 0 to stop: 4 7 10 3 8 0
even: 3
```

```output for=ex2.c input="0\n"
Numbers, 0 to stop: 0
even: 0
```
:::
:::

::: exercise 3 Repair the shopping basket
This program should print `total: 60`. Two things go wrong. In `main`, `price` is used in a place where it is not known, and in `add`, the sum gets lost. Save it as `ex3.c`, repair it, and get rid of the global variable altogether.

```c file=ex3-starter.c starter
#include <stdio.h>

int total;

void add(int amount)
{
    int total = 0;
    total += amount;
}

int main(void)
{
    for (int i = 1; i <= 3; i++) {
        int price = i * 10;
    }
    add(price);
    printf("total: %d\n", total);
    return 0;
}
```

::: hint
What is the scope of `price`, and where is it used?
:::

::: hint
Without a global variable, `add` gets the old total as an argument and hands back the new one: `total = add(total, price);`. Where does `total` have to be declared?
:::

::: solution
```c file=ex3.c
#include <stdio.h>

int add(int total, int amount)
{
    return total + amount;
}

int main(void)
{
    int total = 0;

    for (int i = 1; i <= 3; i++) {
        int price = i * 10;
        total = add(total, price);
    }
    printf("total: %d\n", total);
    return 0;
}
```

```output for=ex3.c
total: 60
```

The mistakes: `price` was used after its block, so `add` has to be called in the loop; and the `int` in `add` made a new `total` that hid the global one. Without the global variable, the second mistake cannot even happen.
:::
:::

::: exercise 4 From an empty file
Write a program `ex4.c` that reads five temperatures and prints the highest one, the lowest one and the difference. Rules for this exercise:

- There are no global variables.
- Each variable is declared in the smallest possible block.
- Two small functions, `larger` and `smaller`, hand back the larger and the smaller of two `int`s.

```
Five temperatures: 12 7 19 -2 5
highest 19, lowest -2, difference 21
```

For a wrong input, return 1. Compile it with `-Wshadow` as well.

::: hint
Which of your variables must survive the loop, and which one is needed only in its body?
:::

::: hint
Read the first temperature before the loop. It is the first value of both the highest and the lowest one. The loop reads the other four.
:::

::: solution
```c file=ex4.c input="12 7 19 -2 5\n"
#include <stdio.h>

int larger(int a, int b)
{
    return a > b ? a : b;
}

int smaller(int a, int b)
{
    return a < b ? a : b;
}

int main(void)
{
    int first = 0;

    printf("Five temperatures: ");
    if (scanf("%d", &first) != 1) {
        return 1;
    }

    int highest = first;
    int lowest = first;

    for (int i = 2; i <= 5; i++) {
        int temperature = 0;

        if (scanf("%d", &temperature) != 1) {
            return 1;
        }
        highest = larger(highest, temperature);
        lowest = smaller(lowest, temperature);
    }

    printf("highest %d, lowest %d, difference %d\n", highest, lowest, highest - lowest);
    return 0;
}
```

```output for=ex4.c
Five temperatures: 12 7 19 -2 5
highest 19, lowest -2, difference 21
```

```output for=ex4.c input="-5 -9 -3 -8 -7\n"
Five temperatures: -5 -9 -3 -8 -7
highest -3, lowest -9, difference 6
```
:::
:::

::: challenge 5 Throw out the globals
This program for a parking garage works, but all its functions talk to each other through global variables. Rewrite it as `ex5.c`, so that there is *no* global variable. The output must stay exactly the same.

```c file=garage.c
#include <stdio.h>

int minutes;
int hours;
int price;

void work_out_hours(void)
{
    hours = minutes / 60;
    if (minutes % 60 != 0) {
        hours++;
    }
}

void work_out_price(void)
{
    work_out_hours();
    price = hours * 2;
    if (price > 15) {
        price = 15;
    }
}

void print_all(void)
{
    printf("%d min: %d h, price %d\n", minutes, hours, price);
}

int main(void)
{
    for (minutes = 30; minutes <= 630; minutes += 150) {
        work_out_price();
        print_all();
    }
    return 0;
}
```

```output for=garage.c
30 min: 1 h, price 2
180 min: 3 h, price 6
330 min: 6 h, price 12
480 min: 8 h, price 15
630 min: 11 h, price 15
```

For each function, ask first: what does it need, and what does it produce? Then give it a name that says what it hands back, as in [the chapter on writing functions](04-01-writing-functions.md).

::: hint
`work_out_hours` needs the minutes and produces the hours. So it could be `int started_hours(int minutes)`. (61 minutes are two started hours: a full one, and one that has only begun.)
:::

::: hint
The price depends only on the hours. And `print_all` can get the minutes and work out the rest with the other two functions.
:::

::: solution
```c file=ex5.c
#include <stdio.h>

int started_hours(int minutes)
{
    int hours = minutes / 60;

    if (minutes % 60 != 0) {
        hours++;
    }
    return hours;
}

int price_for(int hours)
{
    int price = hours * 2;

    return price > 15 ? 15 : price;
}

void print_ticket(int minutes)
{
    int hours = started_hours(minutes);

    printf("%d min: %d h, price %d\n", minutes, hours, price_for(hours));
}

int main(void)
{
    for (int minutes = 30; minutes <= 630; minutes += 150) {
        print_ticket(minutes);
    }
    return 0;
}
```

```output for=ex5.c
30 min: 1 h, price 2
180 min: 3 h, price 6
330 min: 6 h, price 12
480 min: 8 h, price 15
630 min: 11 h, price 15
```

Now you can test `price_for(7)` and `price_for(8)` on their own. In the old version, you would have had to set `minutes` to the right value first.
:::
:::

## Quiz [Core]

```quiz
Q: What is the difference between scope and lifetime?
- [x] Scope is about where a name can be used, and lifetime about when the variable exists :: Yes. One is about the text, and the other one about the running program.
- [ ] There is none :: While a function calls another one, its variables live, but their names cannot be used in the other one.
- [ ] Scope is for functions, and lifetime is for variables :: Every variable has both.
why: Where in the text? When in time?

Q: `int n = 1; { int n = 2; n++; } printf("%d\n", n);` What is printed?
- [ ] 3 :: That is the value of the inner `n`, which has ended at the brace.
- [x] 1 :: Yes. The inner block changed its own `n`.
- [ ] 2 :: The outer `n` was never changed.
why: The inner variable hides the outer one, but does not touch it.

Q: What is the main problem of global variables?
- [ ] They are slow :: On a PC, there is hardly a difference.
- [x] Any function can change them, and at the call you do not see it :: Yes. So nobody knows without reading everything.
- [ ] They use too much memory :: One `int` is one `int`.
why: Parameters and return values show what goes in and out.

Q: Which first value has a variable if you give it none?
- [ ] Always 0 :: Only a global one.
- [ ] Always a random number :: "Random" would be a promise, too. Reading an automatic one is undefined behaviour.
- [x] A global one starts at 0. For an automatic one, there is no value you may rely on :: Yes. So always write a first value.
why: Global: 0, guaranteed. In a function: nothing is guaranteed.
```

## Summary [Core]

::: summary
- The scope of a variable goes from its declaration to the closing brace of its block. Inner blocks see outer names, but not the other way round.
- An automatic variable lives until its block ends. The next time, a new one is created.
- An inner variable with the same name hides the outer one. `-Wshadow` finds this.
- Global variables live as long as the program, start at 0, and can be changed by every function. Have as few as possible.
- Declare each variable as late and as far inside as you can.

| Question | Automatic variable | Global variable |
|---|---|---|
| declared | in a block, or as a parameter | outside of all functions |
| scope | up to the end of its block | up to the end of the file |
| lifetime | while its block runs | while the program runs |
| first value | none, unless you give one | 0 |
:::

You can now build programs from pieces that do not disturb each other. The next chapter asks how to choose these pieces well, and how to let the program itself check that they work.
