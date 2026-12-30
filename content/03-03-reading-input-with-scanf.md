# Reading input with scanf

Run a program from the last chapters ten times, and you get the same result ten times. That is no surprise: all the values stand in the source code. If you want another result, you have to edit, save and compile.

Now look at this one. The part after `Your age:` was typed while the program was running:

```c file=age.c input="36\n"
#include <stdio.h>

int main(void)
{
    int age = 0;

    printf("Your age: ");
    if (scanf("%d", &age) != 1) {
        printf("That is not a number.\n");
        return 1;
    }

    printf("In ten years, you will be %d.\n", age + 10);
    return 0;
}
```

```output for=age.c
Your age: 36
In ten years, you will be 46.
```

You will understand every sign in line 8 at the end of this chapter, also the strange `&` and the `!= 1`. Many books leave out the `!= 1` at first. This book explains it from the start, because reading input without a check is one of the most frequent mistakes in C.

::: goals
- Read numbers and characters from the keyboard
- Check that the input really was what you asked for
- Say why `scanf` needs a `&`, and `printf` does not
- Explain where input goes that nobody has read
:::

## Asking and reading [Core]

`scanf` is the partner of `printf`. It is in the same library, `stdio.h`, and it also uses a format string. But the data goes in the other direction: from the keyboard into your variables.

Take line 8 apart:

| Piece | Meaning |
|---|---|
| `scanf(...)` | read something that the user types; if nothing has been typed yet, wait until the user presses Enter |
| `"%d"` | a whole number is expected |
| `&age` | put it into the variable `age` |
| `!= 1` | `scanf` hands back how many values it could read. Is that something other than 1? Then it did not work. |

Line 7 prints a question first. It has no `\n`, so that the user types on the same line. Without such a question, the program simply waits, and the user thinks that it hangs.

These are the letters for reading:

| Type of the variable | `scanf` | `printf` |
|---|---|---|
| `int` | `%d` | `%d` |
| `double` | `%lf` | `%f` |
| `char` | `" %c"`, with a space in front | `%c` |

Look at the line for `double`. For reading, there is an `l` in front of the `f`. If you forget it, the variable gets nonsense. Fortunately, GCC warns you.

```c file=circle.c input="2.5\n"
#include <stdio.h>

int main(void)
{
    double radius = 0.0;

    printf("Radius in cm: ");
    if (scanf("%lf", &radius) != 1) {
        printf("Please type a number.\n");
        return 1;
    }

    printf("Area: %.2f square cm\n", 3.14159 * radius * radius);
    return 0;
}
```

```output for=circle.c
Radius in cm: 2.5
Area: 19.63 square cm
```

The user must type a point, not a comma, and only the number, without "cm". With `2.5cm`, `scanf` would read the 2.5 and leave the `cm` behind. What happens to such leftovers comes later in this chapter.

### What the & is for

`printf` only wants to *know* a value. So it gets a copy of it: `printf("%d", age)`. But `scanf` has to *change* the variable. A copy of the old value does not help it.

Think of [the lockers](02-01-variables-and-int.md). If somebody should put something into your locker, it is no use to tell them what is in it now. You have to tell them *which locker* it is. That is what `&` does: `&age` is the *place* of the variable `age` in memory, its address.

::: mental-model Tell it where, not what
`age` means "what is in the locker". `&age` means "the number on the locker's door". `scanf` goes to the door with that number and puts the new value in.

**Where this breaks down:** at a real locker, somebody would notice if the number were wrong. `scanf` does not. If you give it a wrong place, it writes there anyway, and the behaviour is undefined.
:::

For now, one rule is enough: **with `scanf`, write a `&` in front of each variable of type `int`, `double` or `char`.** The full story comes in [Part 6](06-01-addresses-and-pointers.md), and it is one of the most important ones in C.

## Did it work? [Core]

You ask for a number, and the user types `cat`. What now?

`scanf` cannot make an `int` from that. It gives up, and it leaves the variable *unchanged*. But it tells you. Like `printf`, it hands back a number: **how many values it was able to read.** So with one `%d`, there are these cases:

| `scanf` gives | What happened |
|---|---|
| 1 | one value was read, all is well |
| 0 | there was something, but it does not fit |
| a negative number, called `EOF` | the input has ended before there was anything to read |

`EOF` stands for "end of file", because input can also come from a file. It is a name from `stdio.h` that you can use in your program. At the keyboard, a user can end the input with Ctrl+D (on Linux).

The check `!= 1` catches both bad cases at once. Here is `age.c` again, with another user:

```output for=age.c input="cat\n" exit=1
Your age: cat
That is not a number.
```

The program says what is wrong, and `return 1;` ends it with an exit status that means "failure". A better program would ask again. For that, you need a loop, and it comes [in two chapters](03-05-repeating-with-while.md).

What happens if you leave out the check? The program believes whatever is in the variable:

```c file=unchecked.c broken input="cat\n"
#include <stdio.h>

int main(void)
{
    int age = 0;

    printf("Your age: ");
    scanf("%d", &age);

    printf("In ten years, you will be %d.\n", age + 10);
    return 0;
}
```

```output for=unchecked.c
Your age: cat
In ten years, you will be 10.
```

It looks like a result, but it is nonsense. And if `age` had no first value, using it in `age + 10` would even be undefined behaviour. With the options of this book, GCC does not complain about the missing check.

**Check every `scanf`.** It is one line, and it tells you at once when something goes wrong.

```quiz
Q: `scanf("%d", &n)` gives back 0. What is in `n`?
- [ ] 0 :: The 0 is the number of values that were read. It is not the value itself.
- [ ] The number of the first letter :: `scanf` does not turn letters into numbers here.
- [x] The same as before :: Yes. Nothing was read, so nothing was stored.
why: The result of `scanf` says how many values it read. The values themselves go into the variables.

Q: Why does `printf("%d\n", age)` work without a `&`?
- [ ] Because `printf` is older :: Age has nothing to do with it.
- [ ] It is a mistake. `printf` needs a `&` as well :: With a `&`, `printf` would get the address, and GCC would warn you.
- [x] It only needs the value, not the place :: Yes. It changes nothing.
why: Who only reads needs the value. Who wants to change the variable needs its place.
```

## More than one value [Core]

One `scanf` can read several values. Then it hands back how many of them worked. The space between the two `%d` means "skip all spaces here":

```c file=two.c input="12 30\n"
#include <stdio.h>

int main(void)
{
    int width = 0;
    int height = 0;

    printf("Width and height: ");
    if (scanf("%d %d", &width, &height) != 2) {
        printf("I need two whole numbers.\n");
        return 1;
    }

    printf("Area: %d\n", width * height);
    return 0;
}
```

```output for=two.c
Width and height: 12 30
Area: 360
```

Before a number, `scanf` skips all **white space**: spaces, tabs and new lines. So the user may type both numbers on one line, or press Enter after each of them. The program does not notice the difference.

A value that can be read is not always a value that makes sense. An age of -5 is a correct `int`. So there are two questions, and both belong into the condition:

```c
if (scanf("%d", &age) != 1 || age < 0 || age > 130) {
```

The order matters. Because of [the short circuit](03-02-combining-conditions.md), `age` is looked at only if the reading worked.

::: bug-story The most expensive number plate in California
In California, you can choose the text on the number plate of your car. A security expert chose `NULL`. In many computer systems, this word stands for "no data". He thought it was a good joke: perhaps the computers of the police would not be able to send
a fine to a car with the plate "no data".

The opposite happened:

1. Sometimes, a police officer writes a parking ticket and forgets to fill in the number plate.
2. A computer system stored such tickets with the word `NULL` in the place of the plate. It was meant as "nobody has filled this in".
3. Then the system looked for the owner of the car with the plate `NULL`, and this time there was one.
4. So the expert got the bills for the tickets of many other people, about 12,000 dollars in total. He told the story at a conference in 2019.

The system had used the same word for two things: for "nothing was filled in", and for a plate that can really exist. That is exactly why `scanf` tells you in a separate number whether it worked. Do not decide "if `age` is 0, there was no input". Somebody may be 0 years old.
:::

## Input that is left over [Core]

Where is the input between the moment when the user types it and the moment when you read it? It waits in a queue, character by character, like people in front of a ticket office. `scanf` takes from the front what it can use, and the spaces that it skips. **Everything else stays there and waits for the next `scanf`.**

Suppose that the user types `42 7` and Enter:

```layers alt="The queue of characters. After typing: 4, 2, space, 7, new line. After the first scanf has read 42: space, 7, new line. After the second scanf has skipped the space and read 7: only the new line."
After typing | `4` | `2` | space | `7` | `\n`
After the first `%d`: it took 42 | | | space | `7` | `\n`
After the second `%d`: it took 7 | | | | | `\n`
```

The Enter key counts as a character, too. It is the `\n` at the end, and it stays in the queue. For numbers, that does no harm, because the next `%d` skips white space. But `%c` takes *any* character, and a new line is one:

```c file=leftover.c broken input="5\ny\n"
#include <stdio.h>

int main(void)
{
    int count = 0;
    char answer = '?';

    printf("How many? ");
    if (scanf("%d", &count) != 1) {
        return 1;
    }
    printf("Gift wrapping (y/n)? ");
    if (scanf("%c", &answer) != 1) {
        return 1;
    }
    printf("count %d, answer is character number %d\n", count, answer);
    return 0;
}
```

```output for=leftover.c
How many? 5
Gift wrapping (y/n)? count 5, answer is character number 10
```

After the second question, the program did not wait at all. So nobody pressed Enter there, and the last text stands directly behind the question. `%c` took the `\n` that was left over from the first one, character number 10. The user never had a chance to type `y`:

```flow alt="The user types 5 and Enter. The queue holds 5 and a new line. percent d takes the 5. The new line stays. percent c takes the next character, whatever it is: the new line. So answer is the new line, and the program does not wait."
The user types 5 and Enter -> In the queue: `5`, `\n` -> `%d` takes the `5` -> In the queue: `\n` -> `%c` takes the next character: the `\n` -> The program goes on without waiting for `y` [bad]
```

The cure is one space in the format string. `" %c"` means: first skip all white space, and then read one character:

```c file=leftover-fixed.c input="5\ny\n"
#include <stdio.h>

int main(void)
{
    int count = 0;
    char answer = '?';

    printf("How many? ");
    if (scanf("%d", &count) != 1) {
        return 1;
    }
    printf("Gift wrapping (y/n)? ");
    if (scanf(" %c", &answer) != 1) {
        return 1;
    }
    printf("count %d, answer %c\n", count, answer);
    return 0;
}
```

```output for=leftover-fixed.c
How many? 5
Gift wrapping (y/n)? y
count 5, answer y
```

```flow alt="With a space in front of percent c: the queue holds only the new line. The space in the format string skips it. Now the queue is empty, so scanf waits. The user types y and Enter, and percent c takes the y."
Left in the queue: `\n` -> The space in `" %c"` skips it -> The queue is empty: `scanf` waits -> The user types `y` and Enter -> `%c` takes the `y` [good]
```

There is a second case. If the user types `cat` where you want a number, all of `cat` stays in the queue, and the next `%d` fails on the same letters again. In this chapter, your programs end after a wrong input, and with the program, its queue is thrown away. So it does not matter. In [the chapter on `while`](03-05-repeating-with-while.md), you will learn how to throw the rest away.

::: tip Test like a mean user
Try more than the friendly input. Type letters, nothing but Enter, a negative number, two numbers in place of one, `3.7` for an `int`, and Ctrl+D. Decide for each whether the behaviour is acceptable. (After nothing but Enter, `%d` goes on waiting, because a new line is white space. That is normal.)
:::

::: in-firmware Bytes that arrive when they want
A chip that is connected to a PC over a wire has the same problem. The bytes arrive one after the other, some are missing, and some are damaged. And there is nobody who presses Enter. The rule is the same as here: never believe an input before you have checked it. `scanf` itself is hardly ever used on small chips. You will build something better in
[Part 17](17-09-uart-with-interrupts.md).
:::

## Mistakes everyone makes [Core]

::: mistake Forgetting the &
```c file=no-amp.c broken input="36\n"
#include <stdio.h>

int main(void)
{
    int age = 0;

    printf("Your age: ");
    if (scanf("%d", age) != 1) {
        return 1;
    }
    printf("%d\n", age);
    return 0;
}
```

```output for=no-amp.c tool=compiler
no-amp.c: In function ‘main’:
no-amp.c:8:17: warning: format ‘%d’ expects argument of type ‘int *’, but argument 2 has type ‘int’ [-Wformat=]
    8 |     if (scanf("%d", age) != 1) {
      |                ~^   ~~~
      |                 |   |
      |                 |   int
      |                 int *
```

**What you see:** a warning, and if you ignore it, the program will probably be stopped by Linux as soon as you press Enter.

**Why:** `scanf` gets the value of `age`, which is 0, and takes it for a place in memory. It tries to store the number at place 0, and that does not belong to your process. The `int *` in the message is the type "place of an `int`".

**Fixed:** `scanf("%d", &age)`

**How to avoid it:** read `scanf` aloud: "read a number *into the place of* `age`".
:::

::: mistake %f in place of %lf
```c file=wrong-letter.c broken input="2.5\n"
#include <stdio.h>

int main(void)
{
    double radius = 0.0;

    if (scanf("%f", &radius) != 1) {
        return 1;
    }
    printf("%f\n", radius);
    return 0;
}
```

```output for=wrong-letter.c tool=compiler
wrong-letter.c: In function ‘main’:
wrong-letter.c:7:17: warning: format ‘%f’ expects argument of type ‘float *’, but argument 2 has type ‘double *’ [-Wformat=]
    7 |     if (scanf("%f", &radius) != 1) {
      |                ~^   ~~~~~~~
      |                 |   |
      |                 |   double *
      |                 float *
      |                %lf
```

**Why:** there is a second type for numbers with a decimal point, `float`. It takes up only half as much memory as a `double`. For `scanf`, `%f` means `float`. So it fills only half of your variable, and the value you get is nonsense.

**Fixed:** `scanf("%lf", &radius)`

**How to avoid it:** GCC shows the right letters below the line. Never ignore a format warning.
:::

Some shorter ones:

- **`scanf("%d\n", &n)`.** White space in the format string means "skip white space until something else comes". At the *end*, that has a bad effect. After the number, `scanf` goes on skipping, also each new Enter, until the user types a letter, a digit or some other sign. The program seems to hang. So write nothing after the last `%d`.
- **Text in the format string**, as in `scanf("Age: %d", &age)`. Then the user would have to type `Age: ` as well. Questions belong into a `printf`.
- **A comma between two numbers.** `"%d %d"` does not accept `12,30`. The comma does not fit, and only one value is read.
- **`%.2f` for reading.** The `.2` exists only for `printf`. `scanf` reads as many digits as there are.
- **Waiting for a program that waits for you.** If nothing happens after the start, the program is perhaps waiting for input. That is why there should be a question.

::: wondering
**What happens if the user types 3.7 and I read with `%d`?** `scanf` takes the 3 and stops at the point. It hands back 1, so it looks fine. The `.7` stays in the queue, and the next `%d` fails, because no whole number begins with a point. In [Part 6](06-13-safe-input.md), you will learn how to notice at once that something is left over.

**Can I read a whole word or a sentence?** Yes, but you need a place for many characters. That is the topic of [the chapter on strings](05-05-strings.md).

**Is `scanf` a good function for real programs?** For learning, yes. For real programs, there is a better way: read the whole line first, and then take it apart. You need arrays and pointers for that, so it has to wait.
:::

## Testing without typing [Deeper]

If you test a program twenty times, you do not want to type the input twenty times. The shell can do it for you, in the same Ubuntu terminal in which you compile. `echo` prints the text, and the sign `|` sends it to the next program as if somebody had typed it. (This `|` belongs to the shell and has nothing to do with the `||` of C.) Compile `two.c` with `-o two` first:

```console setup="gcc two.c -o two"
$ echo "12 30" | ./two
Width and height: Area: 360
$ echo "12 cat" | ./two
Width and height: I need two whole numbers.
```

The input does not appear on the screen, because nobody typed it. You can also make a text file with the input, for example `input.txt` with the line `12 30`, and use `<`: `./two < input.txt`.

This is how the script `try.py` tests your answers. In this book, however, the outputs show the input as you would see it when you type it yourself.

## Numbers that are too large [Expert]

What if the user types 99999999999, a number that does not fit into an `int`? For `scanf`, the standard says that the behaviour is undefined. With the library on Linux, you usually get some other number, and `scanf` hands back 1 as if nothing had happened.

So `scanf` with `%d` cannot be made completely safe. You can limit the number of digits with a width, as in `%9d`. Then `scanf` reads at most nine digits, and every such number fits. The other digits stay in the queue, so a longer number is cut without a message. The clean solution is the function `strtol`. It reports such cases, and it is part of [the chapter on safe input](06-13-safe-input.md).

## Exercises [Core]

Save your answers in `my-work/03-03/`, and check them from there with
`python3 ../../tools/try.py 03-03 1`. The script types different inputs for you. Your questions to the user must be exactly the same as in the examples.

::: exercise 1 Predict, then change
Which number does this program print if the user types `8 5`? Then save it as `ex1.c`, and try your own numbers.

```c file=ex1-start.c input="8 5\n"
#include <stdio.h>

int main(void)
{
    int a = 0;
    int b = 0;

    printf("Two numbers: ");
    if (scanf("%d %d", &a, &b) != 2) {
        printf("I need two numbers.\n");
        return 1;
    }

    printf("%d\n", a % b);
    return 0;
}
```

```output for=ex1-start.c predict
Two numbers: 8 5
3
```

Something can still go wrong with a correct input. Which second number is dangerous? Change the program, so that it prints `The second number must not be 0.` in that case and returns 1. You may use one or two `if`s.

::: hint
You must not divide by 0, and `%` is a division, too: its behaviour is undefined then.
:::

::: hint
After the reading, add an `if` for the case that `b` is 0. It needs its own `printf` and its own `return 1;`.
:::

::: solution
```c file=ex1.c input="8 5\n"
#include <stdio.h>

int main(void)
{
    int a = 0;
    int b = 0;

    printf("Two numbers: ");
    if (scanf("%d %d", &a, &b) != 2) {
        printf("I need two numbers.\n");
        return 1;
    }
    if (b == 0) {
        printf("The second number must not be 0.\n");
        return 1;
    }

    printf("%d\n", a % b);
    return 0;
}
```

```output for=ex1.c
Two numbers: 8 5
3
```

```output for=ex1.c input="8 0\n" exit=1
Two numbers: 8 0
The second number must not be 0.
```
:::
:::

::: exercise 2 Complete the temperature converter
This program should read a temperature in Celsius and print it in Fahrenheit, with one digit after the point. Save it as `ex2.c`, and add the reading, with a check. For a wrong input, it prints `Not a number.` and returns 1.

```c file=ex2-starter.c starter input="21.5\n"
#include <stdio.h>

int main(void)
{
    double celsius = 0.0;

    printf("Celsius: ");

    printf("Fahrenheit: %.1f\n", celsius * 9.0 / 5.0 + 32.0);
    return 0;
}
```

::: hint
The variable is a `double`. Which letters does `scanf` need for that?
:::

::: hint
`circle.c` has nearly the same check.
:::

::: solution
```c file=ex2.c input="21.5\n"
#include <stdio.h>

int main(void)
{
    double celsius = 0.0;

    printf("Celsius: ");
    if (scanf("%lf", &celsius) != 1) {
        printf("Not a number.\n");
        return 1;
    }

    printf("Fahrenheit: %.1f\n", celsius * 9.0 / 5.0 + 32.0);
    return 0;
}
```

```output for=ex2.c
Celsius: 21.5
Fahrenheit: 70.7
```

```output for=ex2.c input="warm\n" exit=1
Celsius: warm
Not a number.
```
:::
:::

::: exercise 3 Repair the order form
This program has four mistakes. GCC reports two of them. Repaired, it reads a number and a letter, and it works like this:

```
Pieces: 3
Express (y/n)? y
3 pieces, express: 1
```

```c file=ex3-starter.c starter input="3\ny\n"
#include <stdio.h>

int main(void)
{
    int pieces = 0;
    char answer = 'n';

    printf("Pieces: ");
    if (scanf("%d", pieces) != 1) {
        printf("Wrong input.\n");
        return 1;
    }

    printf("Express (y/n)? ");
    if (scanf("%c", &answer) = 0) {
        printf("Wrong input.\n");
        return 1;
    }

    printf("%d pieces, express: %d\n", pieces, answer = 'y');
    return 0;
}
```

::: hint
Begin with the messages of GCC. One is about a missing `&`. The other one, `lvalue required as left operand of assignment`, means: "you are trying to store something in a place where nothing can be stored". Somebody wrote `=` where a comparison was meant.
:::

::: hint
If the program does not wait for your second answer, remember the new line that is left over. And look at the last `printf`: there, `=` stores a `'y'`. Which operator asks whether two values are equal?
:::

::: solution
```c file=ex3.c input="3\ny\n"
#include <stdio.h>

int main(void)
{
    int pieces = 0;
    char answer = 'n';

    printf("Pieces: ");
    if (scanf("%d", &pieces) != 1) {
        printf("Wrong input.\n");
        return 1;
    }

    printf("Express (y/n)? ");
    if (scanf(" %c", &answer) != 1) {
        printf("Wrong input.\n");
        return 1;
    }

    printf("%d pieces, express: %d\n", pieces, answer == 'y');
    return 0;
}
```

```output for=ex3.c
Pieces: 3
Express (y/n)? y
3 pieces, express: 1
```

```output for=ex3.c input="12 n\n"
Pieces: 12 n
Express (y/n)? 12 pieces, express: 0
```

The mistakes: the missing `&`; `= 0` in the second check (`!= 1` also catches the end of the input); the missing space in front of `%c`; and `=` in place of `==` in the last line.
:::
:::

::: exercise 4 From an empty file
Write a program `ex4.c` for a garden. It asks for the length and the width in metres, which may have a decimal point. It accepts only numbers above 0. Then it prints the area and the length of the fence around it, both with one digit after the point. (There are two spaces after `Area:`.)

```
Length and width: 12.5 8
Area:  100.0
Fence: 41.0
```

For every wrong input, it prints `Please type two numbers above 0.` and returns 1.

::: hint
There are three reasons to refuse: fewer than two numbers, a length that is not above 0, and a width that is not above 0. One condition can cover all of them.
:::

::: hint
Use `%lf %lf` and compare the result with 2. Join the three questions with `||`, and begin with the `scanf`.
:::

::: solution
```c file=ex4.c input="12.5 8\n"
#include <stdio.h>

int main(void)
{
    double length = 0.0;
    double width = 0.0;

    printf("Length and width: ");
    if (scanf("%lf %lf", &length, &width) != 2 || length <= 0.0 || width <= 0.0) {
        printf("Please type two numbers above 0.\n");
        return 1;
    }

    printf("Area:  %.1f\n", length * width);
    printf("Fence: %.1f\n", 2 * (length + width));
    return 0;
}
```

```output for=ex4.c
Length and width: 12.5 8
Area:  100.0
Fence: 41.0
```

```output for=ex4.c input="12.5 -8\n" exit=1
Length and width: 12.5 -8
Please type two numbers above 0.
```

```output for=ex4.c input="12.5 m\n" exit=1
Length and width: 12.5 m
Please type two numbers above 0.
```
:::
:::

::: challenge 5 A pocket calculator
Write a program that reads a calculation such as `6 * 7` and prints the result. It knows `+`, `-`, `*` and `/`, and it works with whole numbers. The user may type spaces between the parts or leave them out.

```
Calculation: 6 * 7
= 42
```

- For a wrong input, print `I do not understand.` and return 1.
- For an unknown sign, such as `6 ? 7`, do the same.
- For a division by zero, print `Division by zero.` and return 1.

Everything you need is in this chapter, in [combining conditions](03-02-combining-conditions.md) and in [arithmetic](02-04-arithmetic.md).

::: hint
One `scanf` can read all three parts: a number, a character and a number. Think of the space in front of `%c`.
:::

::: hint
After the reading, use a chain of `if` and `else if` that tests the character. Handle the division by zero before you divide.
:::

::: solution
```c file=ex5.c input="6 * 7\n"
#include <stdio.h>

int main(void)
{
    int a = 0;
    int b = 0;
    char sign = '?';

    printf("Calculation: ");
    if (scanf("%d %c %d", &a, &sign, &b) != 3) {
        printf("I do not understand.\n");
        return 1;
    }

    int result = 0;
    if (sign == '+') {
        result = a + b;
    } else if (sign == '-') {
        result = a - b;
    } else if (sign == '*') {
        result = a * b;
    } else if (sign == '/' && b == 0) {
        printf("Division by zero.\n");
        return 1;
    } else if (sign == '/') {
        result = a / b;
    } else {
        printf("I do not understand.\n");
        return 1;
    }

    printf("= %d\n", result);
    return 0;
}
```

```output for=ex5.c
Calculation: 6 * 7
= 42
```

```output for=ex5.c input="20/6\n"
Calculation: 20/6
= 3
```

```output for=ex5.c input="5 / 0\n" exit=1
Calculation: 5 / 0
Division by zero.
```

```output for=ex5.c input="6 ? 7\n" exit=1
Calculation: 6 ? 7
I do not understand.
```
:::
:::

## Quiz [Core]

```quiz
Q: What does `scanf("%d %d", &a, &b)` hand back if the user types `5 five`?
- [ ] 5 :: That is the value that went into `a`. `scanf` hands back a count.
- [ ] 0 :: One value did work.
- [x] 1 :: Yes. The first value was read, and the second one was not.
why: The result is the number of values that were read successfully.

Q: You read an `int` and then a `char` with `"%c"`. The program does not wait for the letter. Why?
- [x] `%c` took the new line that was left over from the first input :: Yes. Write `" %c"`, with a space.
- [ ] The `&` is missing :: Then GCC would warn you, and something else would happen.
- [ ] One `scanf` after another is not allowed :: You can use as many as you like.
why: Pressing Enter leaves a `\n` in the input. `%d` skips it, and `%c` takes it.

Q: Which line reads a `double` correctly?
- [ ] `scanf("%f", &x)` :: That is for `float`. GCC warns you.
- [x] `scanf("%lf", &x)` :: Yes. The letters fit, and the `&` is there. You still have to check the result.
- [ ] `scanf("%lf", x)` :: `scanf` needs the place of the variable: `&x`.
why: `%lf` for reading, `%f` for printing.

Q: Why do you test `scanf(...) != 1` and not `age == 0`?
- [x] Because 0 could be a real input :: Yes. Only the result of `scanf` tells you whether something was read.
- [ ] It is shorter :: It is longer, in fact.
- [ ] Because `age` is always 0 :: It is 0 only if the reading failed, or if the user typed 0.
why: Do not use a possible value as the sign for "no value".
```

## Summary [Core]

::: summary
- `scanf` reads input into variables. It needs their places, so write `&` in front of them.
- It hands back how many values it read. Check that every time.
- Use `%d` for `int`, `%lf` for `double` and `" %c"` for `char`.
- What nobody reads stays in the queue and waits for the next `scanf`.
- A value that was read may still make no sense. Check its range as well.

| To do this | Write this |
|---|---|
| read an `int` | `if (scanf("%d", &n) != 1) { ... }` |
| read a `double` | `if (scanf("%lf", &x) != 1) { ... }` |
| read a character | `if (scanf(" %c", &c) != 1) { ... }` |
| read two numbers | `if (scanf("%d %d", &a, &b) != 2) { ... }` |
| read, and check the range | `if (scanf("%d", &n) != 1 \|\| n < 1) { ... }` |
:::

Your calculator had a long chain of `else if` for the four signs. For "one value, many possible cases", C has something better. It is the next chapter.
