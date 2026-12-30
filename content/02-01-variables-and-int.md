# Variables and int

Here is a program for the display at a football ground. It works. Then the home team scores, and somebody has to change the
program. How many places must they edit?

```c file=no-variable.c
#include <stdio.h>

int main(void)
{
    printf("Home team: 2 goals\n");
    printf("The home team has 2 goals.\n");
    printf("2 goals for the home team!\n");
    return 0;
}
```

```output for=no-variable.c
Home team: 2 goals
The home team has 2 goals.
2 goals for the home team!
```

Three, and it is easy to forget one. The program has no idea that these three 2s belong together. For the program, they are only
characters in a text. What is missing is a way to say: *remember this number, and use it wherever I ask for it.*

::: goals
- Create a variable, give it a value and print it
- Change a variable, and calculate its new value from the old one
- Trace the values of several variables on paper
- Explain why a variable needs a value before you use it
:::

## A name for a value [Core]

This program does the same job with a **variable**, a piece of memory that has a name and holds a value:

```c file=goals.c
#include <stdio.h>

int main(void)
{
    int goals = 2;

    printf("Home team: %d goals\n", goals);
    printf("The home team has %d goals.\n", goals);
    printf("%d goals for the home team!\n", goals);
    return 0;
}
```

```output for=goals.c
Home team: 2 goals
The home team has 2 goals.
2 goals for the home team!
```

The output is the same. But now the 2 stands in one place only. Change it to a 3 in line 5, compile, and all three lines
follow.

Two things in this program are new. The first is line 5:

| Piece | Meaning |
|---|---|
| `int` | the kind of value: a whole number |
| `goals` | the name, which you choose: small letters, and `_` in place of a space. The next chapter has the exact rules. |
| `=` | put the value on the right into the variable on the left |
| `2` | the first value |
| `;` | the end of the statement |

A line that creates a variable is called a **declaration**. It tells the compiler the name, and the **type**, which is the kind of value that
the variable can hold. `int` is short for "integer", the word for a whole number. An `int` can be 7, 0 or -40, but not
2.5. Numbers with a decimal point have a type of their own, and it comes [later in this part](02-05-numbers-with-a-decimal-point.md).

The word `int` in front of `main` now makes more sense, too. It is the type of the number that `main` returns.

The second new thing is `%d` in the `printf` lines. It is a gap in the text. When the program runs, `printf` fills the gap with the value that
stands after the comma, here the value of `goals`. This is called *reading* the variable: its value is used, and it stays as it is. The *d* stands for "decimal", the ordinary system with ten digits, as opposed to binary or
hex. It has nothing to do with a decimal point: `%d` is for whole numbers.

Notice that `goals` stands *outside* the quotes. Inside the quotes, everything except `%` and `\` is only text. (If you want to print the sign `%` itself, write `%%`.) Look at what happens if
you mix them up:

```c file=inside.c
#include <stdio.h>

int main(void)
{
    int goals = 2;

    printf("goals\n");
    printf("%d\n", goals);
    return 0;
}
```

```output for=inside.c
goals
2
```

You will learn everything else about `printf` [in two chapters](02-03-printing-with-printf.md). For now, `%d` is all you need. One `%d` takes
one value. With two gaps, you give two values, in the same order:

```c file=match.c
#include <stdio.h>

int main(void)
{
    int home = 2;
    int away = 1;

    printf("Home %d, away %d\n", home, away);
    return 0;
}
```

```output for=match.c
Home 2, away 1
```

::: mental-model A row of lockers
Think of memory as a long row of lockers. A variable is one of them. The *name* is written on its door, the *type* says what fits inside, and
the *value* is what is in it at the moment.

When you use a variable, you open the door and look. When you give it a new value, the old one is thrown out, and the new one goes in. There
is room for only one.

**Where this breaks down:** a real locker is empty after you take something out. A variable never is. Reading its value only makes a copy, so the value
stays where it was. And as you will soon see, not even a new variable is empty.
:::

```quiz
Q: `int apples = 4;` What does `printf("I have %d apples\n", apples);` print?
- [ ] `I have %d 4` :: The gap is filled in its place. Nothing is added at the end, and the text stays.
- [x] `I have 4 apples` :: Yes. The `%d` is replaced by the value. The word `apples` inside the quotes is only text.
- [ ] `I have 4 4` :: Inside the quotes, `apples` is not the variable. It is just six letters.
why: Only what stands after the comma is the variable. In the text, only `%d` is special.
```

## Changing the value [Core]

A variable is called that because it can *vary*. After the declaration, you change it like this:

```c file=change.c
#include <stdio.h>

int main(void)
{
    int goals = 2;
    printf("%d\n", goals);

    goals = 3;
    printf("%d\n", goals);

    goals = goals + 1;
    printf("%d\n", goals);
    return 0;
}
```

```output for=change.c
2
3
4
```

Line 8, `goals = 3;`, is an **assignment**. It puts a new value into a variable that already exists. There is no `int` in front, because the
variable has been created before. You name the type once, when you create the variable.

Line 11 looks wrong if you read it as mathematics. No number is equal to itself plus one. But in C, the `=` does not mean "is equal to". It means:
**work out the right side first, then put the result into the variable on the left.** So `goals = goals + 1;` says:

```flow alt="goals = goals + 1, when goals is 3. First the right side: read the value of goals, 3. Add 1, which gives 4. Then the left side: store 4 in goals. The 3 is gone."
`goals` holds 3 -> Right side: read `goals`, get 3 -> Right side: 3 + 1 is 4 -> Left side: store 4 in `goals` -> `goals` holds 4, the 3 is gone
```

If it helps, read the `=` aloud as "becomes": *goals becomes goals plus one.*

Follow the value, line by line. The table shows it just *before* each line runs:

```step-through for=change.c vars="goals"
5 | Memory for `goals` is reserved as soon as `main` starts. But line 5 has not run yet, so there is no known value. That is what the ? means. | goals = ?
6 | It has its first value. | goals = 2
8 | Printing did not change it. | goals = 2
9 | The 3 has replaced the 2. | goals = 3
11 | The right side will be worked out first: 3 + 1. | goals = 3
12 | The result is stored. | goals = 4
```

You know this table already. It is the same tracing that you did on paper in [the chapter about problems](01-07-how-to-think-through-a-problem.md),
only with C.

### Copying

You can also give a variable the value of another one. What does this program print?

```c file=copy.c
#include <stdio.h>

int main(void)
{
    int first = 10;
    int second = first;

    first = 99;

    printf("first is %d\n", first);
    printf("second is %d\n", second);
    return 0;
}
```

```output for=copy.c predict
first is 99
second is 10
```

Did you expect 99 twice? `int second = first;` does not connect the two variables. It opens the locker `first`, looks at the value, and puts a copy into
`second`. After that, the two have nothing to do with each other. What happens to one does not happen to the other.

```memory-diagram for=copy.c title="Two lockers, two values"
# After the copy | 8
[main]
first | 0x7fffffffe558 | 10
second | 0x7fffffffe55c | 10
# After first = 99 | 10
[main]
first | 0x7fffffffe558 | 99
second | 0x7fffffffe55c | 10
```

Each row is one locker, with its name and its value. The number in the middle is the *address*, the locker's place in memory. You can ignore it until
[Part 6](06-01-addresses-and-pointers.md).

C keeps to this rule everywhere, in a declaration such as `int second = first;` and in an assignment such as `second = first;`: the `=` copies a value, once, at that
moment.

```quiz
Q: What is the value of `n` at the end? `int n = 5; n = n + 2; n = n + 2;`
- [ ] 7 :: That is the value after the first assignment. The second one starts with that 7.
- [x] 9 :: Yes. 5, then 7, then 9.
- [ ] 5 :: `n = n + 2` stores its result in `n`, so the 5 is replaced.
why: Each statement works with the value that `n` has at that moment.
```

## A variable without a value [Core]

You may declare a variable and give it a value later:

```c
int goals;
goals = 2;
```

That is correct, but it is dangerous. What is in the variable between the two lines? Memory is never empty. The place that `goals` gets was used by
something before, and whatever was left there is still in it. In our picture, you get a locker that nobody has cleaned.

This program forgets the second step:

```c file=no-value.c broken
#include <stdio.h>

int main(void)
{
    int goals;

    printf("%d goals\n", goals);
    return 0;
}
```

GCC notices it, because you asked for warnings:

```output for=no-value.c tool=compiler
no-value.c: In function ‘main’:
no-value.c:7:5: warning: ‘goals’ is used uninitialized [-Wuninitialized]
    7 |     printf("%d goals\n", goals);
      |     ^~~~~~~~~~~~~~~~~~~~~~~~~~~
no-value.c:5:9: note: ‘goals’ was declared here
    5 |     int goals;
      |         ^~~~~
```

"Uninitialized" means "without a first value". Giving a variable its first value is called **initialising** it.

What does this program print? **Nobody can say.** It may be 0, or some strange large number, or something different each time. The rules of C make no promise at all
about a program that reads such a variable. This is called *undefined behaviour*, and [a later chapter](02-08-when-c-makes-no-promise.md) is about it. Do
not run the program to find out "what happens". Whatever you see today may be different tomorrow.

The worst case is a 0, because it looks right. Then you believe that new variables start at 0, and your program fails months later.

The cure is easy: **give every variable a value in the line where you declare it.** If you do not know the value yet, wait with the declaration until you do. C lets you
declare a variable anywhere in `main`, as long as it stands before the first use.

::: under-the-hood What the compiler does with a name
The name `goals` is for you and the compiler. In the finished program, there are normally no names of variables, only places. On your computer, an `int` takes four
bytes, so four bytes of the process's memory are set aside for it. The bits in them are the binary number from
[the chapter on binary](01-06-binary-and-hex.md).
:::

::: in-firmware Every variable counts
The small computer inside a device, called a *chip*, may have only 2,000 bytes of memory for all its variables together, and your PC has several billion. So firmware developers think about how many variables they
need, and how large each one is. A forgotten first value is also worse there. After power is switched on, memory can hold any pattern, and nobody
watches the screen of a heating system to notice a strange number.
:::

## Mistakes everyone makes [Core]

::: mistake Declaring the same variable twice
```c file=twice.c should-fail
#include <stdio.h>

int main(void)
{
    int goals = 2;
    int goals = 3;

    printf("%d\n", goals);
    return 0;
}
```

```output for=twice.c tool=compiler
twice.c: In function ‘main’:
twice.c:6:9: error: redefinition of ‘goals’
    6 |     int goals = 3;
      |         ^~~~~
twice.c:5:9: note: previous definition of ‘goals’ with type ‘int’
    5 |     int goals = 2;
      |         ^~~~~
```

**Why:** GCC speaks of a "definition". For now, that is only another word for the declaration. `int` in front of a name means "create a new variable". In line 6, there is already one with this name. The `note` shows you where the first
one is.

**Fixed:** leave out `int` when you only want to change the value:

```c
    goals = 3;
```

**How to avoid it:** think of `int` as "new". You need it once for each variable.
:::

::: mistake Using a variable before it exists
```c file=before.c should-fail
#include <stdio.h>

int main(void)
{
    printf("%d\n", goals);
    int goals = 2;
    return 0;
}
```

```output for=before.c tool=compiler
before.c: In function ‘main’:
before.c:5:20: error: ‘goals’ undeclared (first use in this function)
    5 |     printf("%d\n", goals);
      |                    ^~~~~
before.c:5:20: note: each undeclared identifier is reported only once for each function it appears in
before.c:6:9: warning: unused variable ‘goals’ [-Wunused-variable]
    6 |     int goals = 2;
      |         ^~~~~
```

**Why:** GCC reads from top to bottom. In line 5, it has never heard of `goals`. "Undeclared" means exactly that. ("Identifier" is another word
for a name.) You get the same message if you misspell a
name, or if you use capital letters differently: `Goals` and `goals` are two names.

The warning about an "unused variable" follows from the first mistake. GCC did not count line 5 as a use of `goals`, because the variable did not exist there. It goes away when
line 5 is repaired.

**Fixed:** move the declaration above the first use.

**How to avoid it:** declare first, use afterwards. If the declaration is there, compare the spelling letter by letter.
:::

::: mistake Expecting a formula instead of a value
```c file=formula.c broken
#include <stdio.h>

int main(void)
{
    int price = 5;
    int double_price = price + price;

    price = 8;

    printf("Twice the price: %d\n", double_price);
    return 0;
}
```

```output for=formula.c
Twice the price: 10
```

**What you see:** 10, although the price is now 8. GCC says nothing, because the program is correct C.

**Why:** line 6 was worked out once, when the price was 5. C does not remember *how* it got the 10. (If you know programs such as Excel: there, a result changes by itself when you change
one of its numbers. A variable in C does not.)

**Fixed:** calculate after the change, or calculate again:

```c file=formula-fixed.c
#include <stdio.h>

int main(void)
{
    int price = 5;

    price = 8;
    int double_price = price + price;

    printf("Twice the price: %d\n", double_price);
    return 0;
}
```

```output for=formula-fixed.c
Twice the price: 16
```

**How to avoid it:** trace it. The table shows at once that nothing touches `double_price` after line 6.
:::

Some shorter ones:

- **`2 = goals;`** The variable has to stand on the left. GCC says `lvalue required as left operand of assignment`. The "left operand" is what stands to the left of the
  `=`, and an "lvalue" is something that can be assigned to.
- **`goals + 1;` alone in a line.** The result is worked out and thrown away. GCC warns: `statement with no effect`. You need `goals = goals + 1;`.
- **A `%d` without a value**, as in `printf("%d\n");`. GCC warns you. Count the gaps and the values.
- **`int goals = 1,000;`** Write numbers without a comma or a space: `1000`.

::: wondering
**How large can the number be?** On the computers of this book, an `int` goes up to 2,147,483,647, and about as far below zero. The rules of C
only promise that an `int` can hold numbers up to 32,767, because on some small chips it is not larger than that. What happens
beyond the limit is the topic of [a chapter in Part 4](04-06-integer-types-and-limits.md).

**Can I print a variable without `%d`, just `printf(goals)`?** No. The first thing that `printf` needs is a text. GCC reports an error.

**Why does C need the type? Other languages work it out themselves.** The type tells the compiler how many bytes to set aside, and how to calculate with them. For the processor, adding whole numbers and adding numbers with a decimal point
are two different things. C wants you to decide.
:::

::: fun-fact Columns for variables, in 1843
In England, Charles Babbage designed a large calculating machine. It would have been a computer made of metal wheels, but it was never finished. In 1843, Ada
Lovelace, a mathematician who worked with him, published a text that explains what the machine could do.

As an example, she showed how it would calculate the *Bernoulli numbers*, which mathematicians need. For this, the text contains a large table with all the steps that the
machine should carry out, in order. That is why this table is often called the first published computer program. Each variable has its own column, and you can follow how its
value changes, just as in your own trace. (Historians still discuss how much of it was her work, and how much was Babbage's.)

The table contains a mistake. In one step, two numbers have to be divided, and they stand the wrong way round, as if somebody divided 2 by 6 in place of 6 by 2. Perhaps
the mistake happened when the text was printed. The machine did not exist, so nobody could run the program and notice it.
:::

## Several variables in one line [Deeper]

You can declare several variables of the same type together:

```c file=several.c
#include <stdio.h>

int main(void)
{
    int home = 2, away = 1;
    int spectators = 300, seats = 500;

    printf("%d : %d\n", home, away);
    printf("%d of %d seats\n", spectators, seats);
    return 0;
}
```

```output for=several.c
2 : 1
300 of 500 seats
```

It is short, but it hides a trap. In `int home, away = 1;`, only `away` gets a value. `home` is uninitialised, although the line looks as if both were 1. This
book therefore gives each variable a line of its own.

C also allows `home = away = 0;`. It works from right to left: first 0 goes into `away`, and then the same value goes into `home`. You will
see this in other people's code. Two separate lines are easier to read.

## What reading an uninitialised variable means [Expert]

In the words of the standard, an uninitialised variable like `goals` has an *indeterminate value*. For a variable like the ones in this chapter, reading
it is undefined behaviour in C17.

This does not only mean "you get some old number". A compiler may assume that your program is correct, and so that it never reads such a variable. Then it need not fetch any value from
memory for it. If you print the variable twice, you may even get two different numbers, although nothing has changed it in between.

Later you will also declare variables outside of `main`. Those do start at 0. [The chapter on storage durations](04-15-storage-durations.md) explains why.

GCC finds the simple cases while compiling. For the hidden ones, there is a tool called Valgrind, which watches the program while it runs. You will use it from Part 5 on.

## Exercises [Core]

Save your answers in `my-work/02-01/`, and check them from there with
`python3 ../../tools/try.py 02-01 1`.

::: exercise 1 Predict, then change
Trace this program on paper, with one column for each variable. Then save it as `ex1.c` and run it.

```c file=ex1-start.c
#include <stdio.h>

int main(void)
{
    int lives = 3;
    int points = 10;

    points = points + 5;
    lives = lives - 1;
    points = points + lives;

    printf("lives: %d\n", lives);
    printf("points: %d\n", points);
    return 0;
}
```

```output for=ex1-start.c predict
lives: 2
points: 17
```

Now add *one* statement that takes away one more life, so that the program prints `lives: 1` and `points: 17`. The points must not change, so choose the place with care.

::: hint
Which statement in the program already takes away a life?
:::

::: hint
`points` is worked out with the value that `lives` has at that moment. So the new statement has to come after that line.
:::

::: solution
```c file=ex1.c
#include <stdio.h>

int main(void)
{
    int lives = 3;
    int points = 10;

    points = points + 5;
    lives = lives - 1;
    points = points + lives;
    lives = lives - 1;

    printf("lives: %d\n", lives);
    printf("points: %d\n", points);
    return 0;
}
```

```output for=ex1.c
lives: 1
points: 17
```

`points` was worked out with the old value of `lives`. The later change does not reach it.
:::
:::

::: exercise 2 Complete the ticket machine
A bus starts with 40 free seats. At the first stop, 12 people get on. At the second stop, 7 people get on, and then 4 get off. Save this
program as `ex2.c`, and complete it, so that it prints the number of free seats after each stop.

```c file=ex2-starter.c starter
#include <stdio.h>

int main(void)
{
    int free_seats = 40;

    printf("After stop 1: %d\n", free_seats);

    printf("After stop 2: %d\n", free_seats);
    return 0;
}
```

::: hint
When people get on, the number of free seats becomes smaller. What happens when people get off?
:::

::: hint
You need one assignment above the first `printf`, and one or two between the two `printf` lines.
:::

::: solution
```c file=ex2.c
#include <stdio.h>

int main(void)
{
    int free_seats = 40;

    free_seats = free_seats - 12;
    printf("After stop 1: %d\n", free_seats);

    free_seats = free_seats - 7;
    free_seats = free_seats + 4;
    printf("After stop 2: %d\n", free_seats);
    return 0;
}
```

```output for=ex2.c
After stop 1: 28
After stop 2: 25
```

One line, `free_seats = free_seats - 7 + 4;`, would do the same.
:::
:::

::: exercise 3 Repair the program
This program should print `Battery: 80` and then `Battery: 75`. It has four mistakes. GCC finds three of them. Save it as `ex3.c`.

```c file=ex3-starter.c starter
#include <stdio.h>

int main(void)
{
    battery = 80;
    printf("Battery: %d\n", Battery);

    battery - 5;
    printf("Battery: battery\n");
    return 0;
}
```

::: hint
What is missing in line 5, so that a new variable is created?
:::

::: hint
Line 8 works out a number, but nobody stores it. The last mistake is between the quotes.
:::

::: solution
```c file=ex3.c
#include <stdio.h>

int main(void)
{
    int battery = 80;
    printf("Battery: %d\n", battery);

    battery = battery - 5;
    printf("Battery: %d\n", battery);
    return 0;
}
```

```output for=ex3.c
Battery: 80
Battery: 75
```

The four repairs: `int` in line 5, the small `b` in line 6, the assignment in line 8, and `%d` with the variable in line 9.
:::
:::

::: exercise 4 From an empty file
Write a program `ex4.c` with one variable called `floor`, for a lift. The lift starts at floor 0, goes up 5 floors and then down 2 floors. In its third move, it
goes up to twice the floor where it is.
Print its position after each move, in the form `Floor 5`. There are three lines of output. Do not type any result yourself: let the program calculate.

::: hint
Make a trace table first. What are the three positions?
:::

::: hint
"Twice as high" can be written as `floor + floor`.
:::

::: solution
```c file=ex4.c
#include <stdio.h>

int main(void)
{
    int floor = 0;

    floor = floor + 5;
    printf("Floor %d\n", floor);

    floor = floor - 2;
    printf("Floor %d\n", floor);

    floor = floor + floor;
    printf("Floor %d\n", floor);
    return 0;
}
```

```output for=ex4.c
Floor 5
Floor 3
Floor 6
```
:::
:::

::: challenge 5 Exchange two values
Two variables hold the scores of two teams, but somebody mixed them up. Write a program that begins with `int red = 7;` and `int blue = 4;`, exchanges the two *values* and
then prints this:

```
red 4, blue 7
```

Do not write 4 or 7 a second time. Your program has to work for any two values. Trace your first idea, as in
[the chapter about problems](01-07-how-to-think-through-a-problem.md), before you type it.

::: hint
Trace `red = blue;` and then `blue = red;`. Which value is lost, and when?
:::

::: hint
Imagine two cups, one with tea and one with coffee. To exchange the drinks, you need a third, empty cup.
:::

::: solution
```c file=ex5.c
#include <stdio.h>

int main(void)
{
    int red = 7;
    int blue = 4;

    int saved = red;
    red = blue;
    blue = saved;

    printf("red %d, blue %d\n", red, blue);
    return 0;
}
```

```output for=ex5.c
red 4, blue 7
```

`saved` keeps the old value of `red`, just before it is replaced. You will meet this exchange again in [Part 6](06-02-the-swap-example.md).
:::
:::

## Quiz [Core]

```quiz
Q: What does `int age = 30;` do?
- [x] It creates a variable called `age` and stores 30 in it :: Yes. Declaration and first value in one line.
- [ ] It checks whether `age` is 30 :: Here `=` does not ask anything. It stores a value.
- [ ] It changes the variable `age` to 30 :: That would be `age = 30;`, without `int`. With `int`, the variable is new.
why: `int` creates, and `=` stores.

Q: `int a = 1; int b = a; a = 5;` What is `b`?
- [x] 1 :: Yes. `b` got a copy of the value that `a` had at that moment.
- [ ] 5 :: The two variables are not connected. Only the value was copied.
- [ ] Undefined :: `b` was given a value in its declaration, so all is well.
why: An assignment copies a value once.

Q: What is wrong with `int total; total = total + 10;`?
- [ ] The variable must be called `sum` :: You choose the names.
- [x] `total` is read before it has a value :: Yes. The right side needs the old value of `total`, and there is none.
- [ ] Nothing. The result is 10 :: Only if `total` started at 0, and nobody said so.
why: Give each variable a first value: `int total = 0;`.

Q: Which line prints the *value* of `speed`?
- [x] `printf("%d\n", speed);` :: Yes. `%d` is the gap, and `speed` fills it.
- [ ] `printf("speed\n");` :: This prints the word "speed".
- [ ] `printf("%d speed\n");` :: There is a gap, but no value for it.
why: The variable stands after the comma, outside the quotes.
```

## Summary [Core]

::: summary
- A variable is a named place in memory that holds one value.
- `int` is the type for whole numbers. You write it once, when you create the variable.
- `=` means "becomes". The right side is worked out first, and then the result is stored on the left.
- An assignment copies a value. The variables are not connected afterwards.
- Never read a variable that has no value yet. Give it one when you declare it.

| To do this | Write this |
|---|---|
| create a variable | `int goals = 2;` |
| change it | `goals = 3;` |
| change it, starting from the old value | `goals = goals + 1;` |
| print it | `printf("%d\n", goals);` |
| print two | `printf("%d %d\n", home, away);` |
:::

Your programs can now remember numbers. The next chapter is about making them easy to read: good names, a clear layout, and notes that the compiler
ignores.
