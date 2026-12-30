# Making decisions with if

A thermostat on a wall does something that none of your programs can do so far. It looks at the temperature, and then it does one thing or another. If it is too cold, it switches the heating on. If not, it leaves it off.

Your programs always run from the first line to the last. In this chapter, they learn to choose between two ways. By the end of Part 3, you will have built a small thermostat yourself.

::: goals
- Let a program choose between doing something and not doing it
- Choose between two ways, and between many
- Use braces so that nobody can misunderstand your code
- Recognise the three classic mistakes with `if`
:::

## Only if [Core]

```c file=heat.c
#include <stdio.h>

int main(void)
{
    int temperature = 17;

    if (temperature < 20) {
        printf("It is cold.\n");
        printf("Heating on.\n");
    }

    printf("Room: %d degrees\n", temperature);
    return 0;
}
```

```output for=heat.c
It is cold.
Heating on.
Room: 17 degrees
```

Read line 7 like an English sentence: *if the temperature is less than 20, do this.* The question stands in round brackets and is called the **condition**. You know such questions from [the last part](02-07-true-false-and-comparing.md): their answer is 1 or 0, true or false.

- If the condition is true, the statements between the braces run.
- If it is false, the program jumps over them and goes on after the closing brace.

Line 12 stands after the closing brace. So it runs in both cases.

Here is the same program with 23 in place of 17. Which lines does it print?

```c file=heat-warm.c
#include <stdio.h>

int main(void)
{
    int temperature = 23;

    if (temperature < 20) {
        printf("It is cold.\n");
        printf("Heating on.\n");
    }

    printf("Room: %d degrees\n", temperature);
    return 0;
}
```

```output for=heat-warm.c predict
Room: 23 degrees
```

Only the last line is left. The condition is false, so the program jumped over the two `printf`s.

A group of statements between braces is called a **block**. Everything in it moves four spaces to the right, so you can see at a glance what depends on the condition. There is no semicolon after the condition, and none after the closing brace.

This book puts the opening brace of an `if` at the end of the line. For `main`, it stands on a line of its own. Many projects do it like this.

## Either, or [Core]

Often you want one thing or the other. For that, there is `else`:

```c file=either.c
#include <stdio.h>

int main(void)
{
    int temperature = 23;

    if (temperature < 20) {
        printf("Heating on.\n");
    } else {
        printf("Heating off.\n");
    }

    printf("Done.\n");
    return 0;
}
```

```output for=either.c
Heating off.
Done.
```

Exactly one of the two blocks runs, never both, and never none. The `else` has no condition of its own. It means "in all other cases".

```flow alt="Is the temperature below 20? If yes, heating on, then done. If no, heating off, then done."
`temperature = 23` -> `temperature < 20`? -yes-> Print "Heating on." -> Print "Done."
`temperature < 20`? -no-> Print "Heating off." -> Print "Done."
```

::: mental-model A railway switch
The program is a train, and the condition is a switch in the track. The train takes the left track or the right one, and after a while, both tracks come together again. A train never uses both tracks at the same time, and it never goes back to try the other one.

**Where this breaks down:** a railway switch stays in its position until somebody moves it. A condition is worked out again each time the program gets there, with the values that the variables have at that moment.
:::

Watch it happen. The program jumps from line 7 to line 10:

```step-through for=either.c vars="temperature"
7 | Is 23 less than 20? No. So the first block is skipped. | temperature = 23
10 | The `else` block runs. | temperature = 23
13 | Both ways lead here. | temperature = 23
```

```quiz
Q: `int n = 5; if (n > 5) { printf("A"); } else { printf("B"); } printf("C");` What is printed?
- [x] `BC` :: Yes. The `else` block runs, and then the program goes on.
- [ ] `AC` :: 5 is not larger than 5, so the first block is skipped.
- [ ] `B` :: `B` is right. But the last `printf` does not belong to the `if`, so it always runs.
why: One of the two blocks runs, and after that everything that follows.
```

## More than two ways [Core]

What if there are three cases or more? You can put another `if` directly after `else`:

```c file=levels.c
#include <stdio.h>

int main(void)
{
    int temperature = 18;

    if (temperature < 5) {
        printf("Frost! Full power.\n");
    } else if (temperature < 20) {
        printf("Cold. Heating on.\n");
    } else if (temperature < 26) {
        printf("Pleasant. Heating off.\n");
    } else {
        printf("Hot. Open a window.\n");
    }
    return 0;
}
```

```output for=levels.c
Cold. Heating on.
```

The conditions are tested from top to bottom:

```flow alt="Is the temperature below 5? Yes: Frost. No: is it below 20? Yes: Cold. No: is it below 26? Yes: Pleasant. No: Hot."
`temperature < 5`? -yes-> "Frost!"
`temperature < 5`? -no-> `temperature < 20`? -yes-> "Cold."
`temperature < 20`? -no-> `temperature < 26`? -yes-> "Pleasant."
`temperature < 26`? -no-> "Hot."
```

**The first one that is true wins, and all the others are skipped.** 18 is less than 20, but it is also less than 26. Only the first of these two blocks runs.

This has a useful consequence. When the program arrives at `temperature < 20`, you know already that the temperature is at least 5. Otherwise it would have left earlier. So you do not have to test that again.

But it also means that the *order* matters. If the line with `< 26` stood first, the line with `< 20` could never win, because every number below 20 is also below 26. So put the condition that fits the fewest values first.

The last `else` catches everything that is left. With it, exactly one block runs. Without it, it is possible that no block runs at all, if none of the conditions is true. It is a good habit to have one, even if you think that nothing can be left. Then a surprise becomes visible.

### Several questions, or one question with several answers?

Look at this program. It has two `if`s, one after the other, and no `else`:

```c file=separate.c
#include <stdio.h>

int main(void)
{
    int points = 95;

    if (points >= 50) {
        printf("passed\n");
    }
    if (points >= 90) {
        printf("excellent\n");
    }
    return 0;
}
```

```output for=separate.c
passed
excellent
```

These are two separate questions, so both blocks can run. With `else if`, only the first block would run. Neither is wrong. Ask yourself what you want for 95 points: both lines, or only one? If several blocks may run, use separate `if`s. If only one of them should run, use `else if`, and put `points >= 90` first.

## Always use braces [Core]

If only one statement depends on the condition, C lets you leave out the braces:

```c
if (temperature < 20)
    printf("Heating on.\n");
```

This is correct, and you will see it often. But look at what happens when somebody adds a line later:

```c file=no-braces.c broken
#include <stdio.h>

int main(void)
{
    int temperature = 23;

    if (temperature < 20)
        printf("It is cold.\n");
        printf("Heating on.\n");

    return 0;
}
```

```output for=no-braces.c
Heating on.
```

It is 23 degrees, and the heating goes on. Without braces, an `if` controls **exactly one statement**. The second `printf` only looks as if it belonged to it. It always runs.

GCC notices that the layout and the meaning do not fit together. "This `if` does not guard this statement" means "this line does not depend on the `if`". And "misleadingly indented" means that the spaces at its beginning make you believe that it does:

```output for=no-braces.c tool=compiler
no-braces.c: In function ‘main’:
no-braces.c:7:5: warning: this ‘if’ clause does not guard... [-Wmisleading-indentation]
    7 |     if (temperature < 20)
      |     ^~
no-braces.c:9:9: note: ...this statement, but the latter is misleadingly indented as if it were guarded by the ‘if’
    9 |         printf("Heating on.\n");
      |         ^~~~~~
```

This book therefore always writes the braces, even around a single statement. They cost two characters, and this kind of mistake can no longer happen. (There is one exception, and you have seen it: between `else` and the next `if` of an `else if`, no brace is needed.)

::: bug-story Two lines in a row
[The chapter on layout](02-02-comments-names-and-layout.md) began with Apple's mistake of 2014: an iPhone did not check properly whether a website is really the bank. Now you know enough C to understand the code. In simplified form, it looked like this. (`jump_to_the_end` stands for a real C statement. It goes to the end of the check, where the result is reported: "everything is fine", if no test has failed.)

```c
if (last_test_failed)
    jump_to_the_end;
    jump_to_the_end;
do_the_most_important_test;
```

There were no braces. So only the first `jump_to_the_end` belonged to the `if`. The second one ran every time, and the most important test was never done. So the phone reported "everything is fine", also for a website that only pretended to be the bank. With braces, the extra line would have done no harm, because it would have stood inside the block:

```c
if (last_test_failed) {
    jump_to_the_end;
    jump_to_the_end;
}
do_the_most_important_test;
```
:::

::: in-firmware Two limits are better than one
A real thermostat does not use the same temperature for switching on and off. Imagine the limit is 20, and it is almost exactly 20 degrees in the room. The measurement jumps between 19.9 and 20.1, and the heating would switch on and off every few seconds. That damages the heating.

So there are two limits: on below 19, off above 21, and in between nothing changes. This is called *hysteresis*:

```flow alt="Is it below 19 degrees? Yes: switch the heating on. No: is it above 21 degrees? Yes: switch it off. No: change nothing. If it was on, it stays on, and if it was off, it stays off."
Below 19 degrees? -yes-> Switch the heating on
Below 19 degrees? -no-> Above 21 degrees? -yes-> Switch the heating off
Above 21 degrees? -no-> Change nothing: on stays on, off stays off
```

In C, a variable such as `heating_on`, of the type `bool`, remembers the state, and an `if` changes it only at the two limits:

```c
if (temperature < 19) {
    heating_on = true;
} else if (temperature > 21) {
    heating_on = false;
}
```

There is no final `else`, on purpose. Between the limits, `heating_on` keeps its value. You will build this into your thermostat.
:::

## Mistakes everyone makes [Core]

::: mistake A semicolon after the condition
```c file=semicolon.c broken
#include <stdio.h>

int main(void)
{
    int temperature = 23;

    if (temperature < 20); {
        printf("Heating on.\n");
    }
    return 0;
}
```

```output for=semicolon.c
Heating on.
```

**What you see:** the heating is always on.

**Why:** the `;` ends the `if`. A `;` on its own is a statement that does nothing, and here it is the only thing that depends on the condition. The block after it is an ordinary block that always runs. GCC warns you. ("Empty body" means that nothing depends on the condition except this `;`.)

```output for=semicolon.c tool=compiler
semicolon.c: In function ‘main’:
semicolon.c:7:26: warning: suggest braces around empty body in an ‘if’ statement [-Wempty-body]
    7 |     if (temperature < 20); {
      |                          ^
semicolon.c:7:5: warning: this ‘if’ clause does not guard... [-Wmisleading-indentation]
    7 |     if (temperature < 20); {
      |     ^~
semicolon.c:7:28: note: ...this statement, but the latter is misleadingly indented as if it were guarded by the ‘if’
    7 |     if (temperature < 20); {
      |                            ^
```

**Fixed:** `if (temperature < 20) {`

**How to avoid it:** think of the line `if (...)` as a heading. The block below belongs to it, and a heading has no semicolon.
:::

::: mistake One = in the condition
```c file=assign.c broken
#include <stdio.h>

int main(void)
{
    int alarm = 0;

    if (alarm = 1) {
        printf("ALARM!\n");
    }
    return 0;
}
```

```output for=assign.c
ALARM!
```

**What you see:** an alarm, although `alarm` was 0.

**Why:** the line does not ask whether `alarm` is 1. It makes it 1: `alarm = 1` stores 1, and the value of the assignment is 1, so true. In a condition, GCC notices it:

```output for=assign.c tool=compiler
assign.c: In function ‘main’:
assign.c:7:9: warning: suggest parentheses around assignment used as truth value [-Wparentheses]
    7 |     if (alarm = 1) {
      |         ^~~~~
```

"Parentheses" are round brackets, and GCC suggests a second pair, `if ((alarm = 1))`. Do not follow it here. The second pair only tells GCC that you did it on purpose, and then the warning is gone, but not the mistake.

**Fixed:** `if (alarm == 1) {`

**How to avoid it:** read the condition aloud, with "is equal to".
:::

::: mistake Conditions in the wrong order
```c file=order.c broken
#include <stdio.h>

int main(void)
{
    int points = 95;

    if (points >= 50) {
        printf("passed\n");
    } else if (points >= 90) {
        printf("excellent\n");
    } else {
        printf("failed\n");
    }
    return 0;
}
```

```output for=order.c
passed
```

**What you see:** only "passed", for 95 points. Nobody will ever be "excellent". There is no warning.

**Why:** 95 is also at least 50. The first true condition wins.

**Fixed:** test `points >= 90` first.

**How to avoid it:** test your program with one value for *each* block. If you never see one of the texts, something is wrong.
:::

Some shorter ones:

- **`else (x > 5)`.** An `else` has no condition. You need `else if (x > 5)`. GCC reports an error.
- **`if temperature < 20 {`.** The round brackets around the condition are required. GCC reports `expected ‘(’`.
- **`if (door_open == true)`.** This is not wrong for a `bool`, only longer than necessary. `if (door_open)` says the same.
- **A forgotten closing brace.** GCC reports `expected declaration or statement at end of input`, at the end of the file. Good indentation shows you where it is missing.

::: wondering
**Can I put an `if` inside another `if`?** Yes, as deep as you like. Each level moves four more spaces to the right. If it gets deeper than two or three levels, look for a simpler way. [The next chapter](03-02-combining-conditions.md) shows one.

**What may stand in the condition?** Any expression that gives a number. 0 is false, and everything else is true. So `if (count)` means "if `count` is not 0". This book writes `if (count != 0)`, because it is easier to read.

**Can I declare a variable inside a block?** Yes. But it exists only until the closing brace. [Part 4](04-03-scope-and-lifetime.md) explains that.
:::

::: tip Test every way
A program with an `if` has more than one path. One test is no longer enough. For `levels.c`, test one value in each block, and the three limits as well. The values 4, 5, 20 and 26 do both jobs at once.
:::

## What exactly is a statement? [Deeper]

You have now met several kinds of statements. These are the names that the standard gives them:

| Kind | Example |
|---|---|
| **expression statement** | `n = 7;` or `n++;` or `printf("Hi\n");` |
| **compound statement**, the official name of a block | `{ n = 7; n++; }` |
| **null statement** | `;` |
| selection statement: it selects a way | `if (...) ...` |
| jump statement: the program goes on in another place | `return 0;` |

A declaration such as `int n = 5;` also ends with a semicolon, but the standard does not count it as a statement.

An expression is a piece of code that has a value, such as `n + 1`. A call of `printf` has a value, too, the number of printed characters. If you put a semicolon after an expression, you have an expression statement. The value is worked out and thrown away. For `n = 7;`, that does not matter, because the *effect* counts: `n` has changed. For `n + 1;`, there is no effect, and GCC warns.

A compound statement counts as *one* statement, however many are in it. That is why the rule "an `if` controls exactly one statement" fits with blocks, too: with braces, the one statement is the block. Even an empty block, `{ }`, is allowed.

A null statement is the lonely `;` from the first mistake above. It does nothing. Because it is a correct statement, GCC gives no error for a semicolon too many. Sometimes it gives a warning, and sometimes nothing. You will see one good use for it in [the chapter on `for`](03-06-counting-with-for.md).

## The dangling else [Deeper]

"To dangle" means to hang loosely. In this program, the `else` hangs between two `if`s. To which `if` does this `else` belong?

```c file=dangling.c broken
#include <stdio.h>

int main(void)
{
    int temperature = 23;
    int window_open = 0;

    if (temperature < 20)
        if (window_open == 1)
            printf("Close the window!\n");
    else
        printf("Warm enough.\n");

    printf("End.\n");
    return 0;
}
```

```output for=dangling.c
End.
```

GCC sees the danger:

```output for=dangling.c tool=compiler
dangling.c: In function ‘main’:
dangling.c:8:8: warning: suggest explicit braces to avoid ambiguous ‘else’ [-Wdangling-else]
    8 |     if (temperature < 20)
      |        ^
```

The indentation says that the `else` belongs to the first `if`. Then "Warm enough." should be printed. But an `else` always belongs to the *nearest* `if` above it that has no `else` yet. Here that is the inner one. The first condition is false, so everything is skipped, including the `else`.

"Ambiguous" means that a reader could understand it in two ways. If you always write braces, the question never comes up.

And that also explains `else if`. It is not a special command in C. It is an `else` whose one statement happens to be another `if`, written in the same line.

## Exercises [Core]

Save your answers in `my-work/03-01/`, and check them from there with
`python3 ../../tools/try.py 03-01 1`.

::: exercise 1 Predict, then change
What does this program print? Go through it line by line. Then save it as `ex1.c` and run it.

```c file=ex1-start.c
#include <stdio.h>

int main(void)
{
    int fuel = 12;

    if (fuel < 10) {
        printf("Refuel now!\n");
    } else if (fuel < 20) {
        printf("Refuel soon.\n");
    } else {
        printf("Enough fuel.\n");
    }

    if (fuel > 0) {
        printf("The engine runs.\n");
    }
    printf("Fuel: %d\n", fuel);
    return 0;
}
```

```output for=ex1-start.c predict
Refuel soon.
The engine runs.
Fuel: 12
```

Then change only the value of `fuel`, so that "Refuel now!" and "Fuel: 0" are printed, but not "The engine runs."

::: hint
For which values is the second condition `fuel > 0` false?
:::

::: hint
The last line of the output tells you the value.
:::

::: solution
```c file=ex1.c
#include <stdio.h>

int main(void)
{
    int fuel = 0;

    if (fuel < 10) {
        printf("Refuel now!\n");
    } else if (fuel < 20) {
        printf("Refuel soon.\n");
    } else {
        printf("Enough fuel.\n");
    }

    if (fuel > 0) {
        printf("The engine runs.\n");
    }
    printf("Fuel: %d\n", fuel);
    return 0;
}
```

```output for=ex1.c
Refuel now!
Fuel: 0
```
:::
:::

::: exercise 2 Complete the ticket office
Children under 6 travel for free. From 6 to 17, a ticket costs 5. From 18 on, it costs 12. Save this program as `ex2.c`, and complete it, so that it prints `Price: 5` for the age of 17.

```c file=ex2-starter.c starter
#include <stdio.h>

int main(void)
{
    int age = 17;
    int price = 12;

    if (age < 6) {
        price = 0;
    }

    printf("Price: %d\n", price);
    return 0;
}
```

Test it with 5, 6, 17 and 18 as well. Before you check it with `try.py`, set it back to 17.

::: hint
One case is missing between the two others. Where does it have to stand?
:::

::: hint
After the first closing brace, go on with `else if`. You do not need to test for "at least 6".
:::

::: solution
```c file=ex2.c
#include <stdio.h>

int main(void)
{
    int age = 17;
    int price = 12;

    if (age < 6) {
        price = 0;
    } else if (age < 18) {
        price = 5;
    }

    printf("Price: %d\n", price);
    return 0;
}
```

```output for=ex2.c
Price: 5
```

`price` begins with the value for adults. So no `else` is needed.
:::
:::

::: exercise 3 Repair the door
The door should open only with the code 4711. With this program, it always opens. It has three mistakes, and GCC warns about all of them. The program should print `Wrong code.` and then `Goodbye.` Save it as `ex3.c`.

```c file=ex3-starter.c starter
#include <stdio.h>

int main(void)
{
    int code = 1234;

    if (code = 4711)
        printf("Welcome!\n");
        printf("The door opens.\n");

    if (code != 4711); {
        printf("Wrong code.\n");
    }
    printf("Goodbye.\n");
    return 0;
}
```

::: hint
Is the first condition a question?
:::

::: hint
Which statements belong to the first `if`? And where does the second `if` end?
:::

::: solution
```c file=ex3.c
#include <stdio.h>

int main(void)
{
    int code = 1234;

    if (code == 4711) {
        printf("Welcome!\n");
        printf("The door opens.\n");
    } else {
        printf("Wrong code.\n");
    }
    printf("Goodbye.\n");
    return 0;
}
```

```output for=ex3.c
Wrong code.
Goodbye.
```

The three mistakes: `=` for `==`, missing braces, and a `;` after the condition. The second `if` asked for exactly the opposite of the first one, so an `else` is simpler and safer.
:::
:::

::: exercise 4 From an empty file
Write a program `ex4.c` with `int points = 73;`. It prints a mark: `A` from 90 points on, `B` from 75, `C` from 60, `D` from 50, and `F` below that. After that, it prints how many points are missing to 100. The output for 73 is:

```
Mark: C
Missing: 27
```

Store the mark in a `char` variable, and print it only once, at the end.

::: hint
Which condition has to be tested first?
:::

::: hint
Give the variable the value `'F'` when you declare it, or use a last `else`.
:::

::: solution
```c file=ex4.c
#include <stdio.h>

int main(void)
{
    int points = 73;
    char mark = 'F';

    if (points >= 90) {
        mark = 'A';
    } else if (points >= 75) {
        mark = 'B';
    } else if (points >= 60) {
        mark = 'C';
    } else if (points >= 50) {
        mark = 'D';
    }

    printf("Mark: %c\n", mark);
    printf("Missing: %d\n", 100 - points);
    return 0;
}
```

```output for=ex4.c
Mark: C
Missing: 27
```
:::
:::

::: challenge 5 The smaller one first
Two variables, `a` and `b`, hold 42 and 17. Write a program that makes sure that the smaller value is in `a` and the larger one in `b`. At the end, it prints them with `printf("%d %d\n", a, b);`. This line stands in the program only once. If they are in the right order already, nothing should change.

You know how to exchange two values from [the chapter on variables](02-01-variables-and-int.md).

```
17 42
```

::: hint
When do you have to exchange them?
:::

::: hint
The exchange needs three statements and a third variable. All of them belong in the block.
:::

::: solution
```c file=ex5.c
#include <stdio.h>

int main(void)
{
    int a = 42;
    int b = 17;

    if (a > b) {
        int saved = a;
        a = b;
        b = saved;
    }

    printf("%d %d\n", a, b);
    return 0;
}
```

```output for=ex5.c
17 42
```

Try it with 17 and 42, too, and with two equal numbers. This small step, "exchange them if they are in the wrong order", is the heart of many programs that sort long lists.
:::
:::

## Quiz [Core]

```quiz
Q: What is wrong with this? `if (x > 10); { printf("big\n"); }`
- [ ] Nothing :: It compiles, but it does not do what it seems to.
- [ ] `big` is never printed :: The block stands on its own, so it runs every time.
- [x] `big` is always printed :: Yes. The semicolon ends the `if`, and the block after it has nothing to do with the condition.
why: Never write a semicolon directly after the condition.

Q: In a chain of `if`, `else if` and `else`, how many blocks run?
- [ ] All whose condition is true :: That would need separate `if`s.
- [x] Exactly one :: Yes, the first one that fits, or the `else`.
- [ ] At least two :: After the first true condition, the rest is skipped.
why: Without the final `else`, it can also be none.

Q: Without braces, what belongs to an `if`?
- [x] Exactly one statement :: Yes, the next one.
- [ ] All lines that are indented :: The compiler does not look at the indentation.
- [ ] Everything up to the next empty line :: Empty lines mean nothing to the compiler.
why: That is why this book always writes braces.

Q: `if (n % 2)` When does the block run?
- [ ] When `n` is even :: Then `n % 2` is 0, and 0 is false.
- [x] When `n` is odd :: Yes. The remainder is 1 (or -1), and that is not 0, so it is true.
- [ ] Always :: The remainder can be 0.
why: 0 is false, and every other value is true. `if (n % 2 != 0)` says the same more clearly.
```

## Summary [Core]

::: summary
- `if` runs a block only when its condition is true. `else` runs a block in all other cases.
- In a chain with `else if`, the first true condition wins. The order matters.
- Always write braces. Without them, only one statement belongs to the `if`.
- No semicolon after the condition, and two `=` for a question.
- Test every path, and the values at the limits.

| To do this | Write this |
|---|---|
| only in one case | `if (a < b) { ... }` |
| one or the other | `if (a < b) { ... } else { ... }` |
| one of many | `if (...) { ... } else if (...) { ... } else { ... }` |
| do nothing if no condition is true | leave out the last `else` |
:::

Your programs can decide now. But what if a decision depends on two things at once, for example "too cold *and* the window is closed"? That is the next chapter.
