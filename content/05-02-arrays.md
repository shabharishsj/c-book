# Arrays

Seven temperatures, one week, and a picture of them in the terminal:

```c file=week.c
#include <stdio.h>

int main(void)
{
    int degrees[7] = {12, 15, 21, 24, 19, 14, 9};

    for (int day = 0; day < 7; day++) {
        printf("day %d %3d ", day + 1, degrees[day]);
        for (int i = 0; i < degrees[day]; i++) {
            printf("#");
        }
        printf("\n");
    }
    return 0;
}
```

```output for=week.c
day 1  12 ############
day 2  15 ###############
day 3  21 #####################
day 4  24 ########################
day 5  19 ###################
day 6  14 ##############
day 7   9 #########
```

With what you knew until now, this would need seven variables, `degrees1` to `degrees7`, and seven nearly equal lines. And what about a year? The line `int degrees[7] = {...};` creates all seven at once, and `degrees[day]` picks one of them. *Which* one is decided by a variable, while the program is running. That is the great step in this chapter.

::: goals
- Create an array, fill it, and go through it with a loop
- Explain why the first element has the number 0
- Let the compiler count the elements
- Recognise an access outside of the array, and avoid it
:::

## Many values under one name [Core]

An **array** is a row of variables of the same type, which lie directly next to each other in memory. Each one is called an **element**, and its number is the **index**.

```c
int degrees[7];
```

This says: `degrees` is an array of 7 elements of type `int`. The number in the brackets of the *declaration* is the size. Everywhere else, the number in the brackets is an index:

```c file=basics.c
#include <stdio.h>

int main(void)
{
    int points[4] = {10, 20, 30, 40};

    points[1] = 25;
    points[3] += 5;

    printf("%d %d %d %d\n", points[0], points[1], points[2], points[3]);
    return 0;
}
```

```output for=basics.c
10 25 30 45
```

`points[1]` is a normal variable of type `int`. You can do with it everything that you can do with an `int`: read, assign, print, or hand `&points[1]` to `scanf`.

```memory-diagram title="An array of four int"
# After both changes
[main]
points[0] | 1000 | 10
points[1] | 1004 | 25
points[2] | 1008 | 30
points[3] | 1012 | 45
```

The addresses go up in steps of 4, because an `int` has 4 bytes here. There are no gaps.

### Why does it begin with 0?

The index does not say "which one", but "**how far from the start**". The first element is 0 steps away from the start, and the second one is 1 step away. So the place of an element can be found with one small calculation: start + index x size of *one element* in bytes. In the picture, `points[2]` lies at 1000 + 2 x 4 = 1008. That is why access to element 5000 is just as fast as access to element 0.

```layers alt="The array points as a row. Index 0 holds 10, index 1 holds 25, index 2 holds 30, index 3 holds 45. Behind it, at 4, something else begins that does not belong to the array."
Index | `[0]` | `[1]` | `[2]` | `[3]` | (4)
Value | 10 | 25 | 30 | 45 | not yours
Steps from the start | 0 | 1 | 2 | 3 | 4
```

From this follows what you must always keep in mind: an array with 4 elements has the indexes 0, 1, 2 and 3. **There is no `points[4]`.** The last index is always the size minus 1.

::: mental-model Houses in a street
An array is a row of houses, built wall to wall, all of the same size. You need to know only where the street begins. House number 3 is "three houses further". The houses have no names, only this distance.

**Where this breaks down:** at the end of a real street, there is a sign, or a field. At the end of an array, there is nothing that stops you. After the last house, other things lie in memory, and C lets you walk on without a word.
:::

## Loops and arrays belong together [Core]

You have already met this loop in [Part 3](03-06-counting-with-for.md). Now you see why programmers count from 0 and write `<`:

```c
for (int i = 0; i < 7; i++) {
    /* use degrees[i] */
}
```

`i` takes exactly the values 0 to 6, and these are exactly the valid indexes. With `<=`, you would be one house too far. So keep this form in mind, letter by letter: *from 0, smaller than the size*.

The size appears twice now, in the declaration and in the loop. If you change only one of them, there will be trouble. So give it a name:

```c file=total.c
#include <stdio.h>

enum { DAYS = 7 };

int main(void)
{
    int degrees[DAYS] = {12, 15, 21, 24, 19, 14, 9};
    int total = 0;
    int warm_days = 0;

    for (int i = 0; i < DAYS; i++) {
        total += degrees[i];
        if (degrees[i] >= 20) {
            warm_days++;
        }
    }
    printf("average %.1f, %d warm days\n", (double)total / DAYS, warm_days);
    return 0;
}
```

```output for=total.c
average 16.3, 2 warm days
```

### Reading values into an array

```c file=reverse.c input="3 1 4 1 5\n"
#include <stdio.h>

enum { COUNT = 5 };

int main(void)
{
    int numbers[COUNT] = {0};

    printf("%d numbers: ", COUNT);
    for (int i = 0; i < COUNT; i++) {
        if (scanf("%d", &numbers[i]) != 1) {
            printf("That was not a number.\n");
            return 1;
        }
    }

    for (int i = COUNT - 1; i >= 0; i--) {
        printf("%d ", numbers[i]);
    }
    printf("\n");
    return 0;
}
```

```output for=reverse.c
5 numbers: 3 1 4 1 5
5 1 4 1 3
```

(`= {0}` makes all five elements 0 at the start. More about it in a moment.) Change `COUNT` to 500, and the program works for 500 numbers, without any other change. With single variables, that would be hopeless, because the program has to remember *all* values until it knows the last one.

## Initialising [Core]

| Declaration | Content |
|---|---|
| `int a[4] = {1, 2, 3, 4};` | 1 2 3 4 |
| `int a[4] = {1, 2};` | 1 2 0 0: the rest is filled with 0 |
| `int a[4] = {0};` | 0 0 0 0: the usual way to say "all zero" |
| `int a[] = {1, 2, 3};` | 1 2 3: the compiler counts, and the size is 3 |
| `int a[4];` | in a function: anything at all. You must not read it yet. |

The fourth line is practical if you will add more values later. But then how large is it? `sizeof` knows:

```c file=count.c
#include <stdio.h>

int main(void)
{
    int primes[] = {2, 3, 5, 7, 11, 13};
    size_t count = sizeof primes / sizeof primes[0];

    printf("%zu bytes in total\n", sizeof primes);
    printf("%zu bytes for each element\n", sizeof primes[0]);
    printf("%zu elements\n", count);

    for (size_t i = 0; i < count; i++) {
        printf("%d ", primes[i]);
    }
    printf("\n");
    return 0;
}
```

```output for=count.c
24 bytes in total
4 bytes for each element
6 elements
2 3 5 7 11 13
```

The size of all, divided by the size of one: that is the number of elements. If you write one more number into the braces, for example 17, everything else adapts by itself. (`size_t` is the unsigned type of `sizeof`, as you know from [Part 4](04-06-integer-types-and-limits.md). That is why `i` has this type here, too.)

One warning in advance: this works only in the function in which the array was declared. If you hand an array to another function, `sizeof` gives a wrong number there. The next chapter shows why.

```quiz
Q: `int a[10] = {5};` What does `a[9]` contain?
- [x] 0 :: Yes. As soon as there is an initialiser, the rest is filled with 0.
- [ ] 5 :: Only the first element gets the 5. The braces do not mean "fill with 5".
- [ ] Anything at all :: That would be so without any initialiser.
why: An initialiser that is too short is filled up with zeros.
```

## Going too far [Core]

What happens if you use `a[5]` in an array with 5 elements? Nothing checks it. C calculates the place, and uses what lies there. The behaviour is **undefined**, for reading *and* for writing.

```c file=too-far.c broken
#include <stdio.h>

int main(void)
{
    int a[5] = {1, 2, 3, 4, 5};
    int total = 0;

    for (int i = 0; i <= 5; i++) {
        total += a[i];
    }
    printf("The loop has ended.\n");
    return total > 1000000;    /* only so that total is used */
}
```

```output for=too-far.c exit=any
The loop has ended.
```

No crash, no message. The array has five elements, and the program read a sixth `int` from the memory behind it. Whatever lay there was added to the sum. That is the dangerous thing about this mistake: *often, you notice nothing*. If the program printed the sum, it would be a little wrong. Or it would be right today, because there was a 0 by chance.

(The last line of `main` has nothing to do with arrays. GCC warns about a variable that is calculated and never used. With this small trick, `total` is used.)

Writing is even worse. `a[5] = 0;` changes whatever lies behind the array. That may be another variable, in a part of the program that has nothing to do with it. You then look for the mistake there, for hours.

With the tools of [the last chapter](05-01-find-your-crash.md), it takes a second:

```output for=too-far.c tool=sanitizer match="too-far\.c:9:\d+: runtime error: index 5 out of bounds for type 'int \[5\]'"
too-far.c:9:19: runtime error: index 5 out of bounds for type 'int [5]'
```

"index 5 out of bounds for type 'int [5]'". It cannot be said more clearly. So from now on, compile everything that uses arrays with `-g -fsanitize=address,undefined`. (This message comes from the part called `undefined`. It can check an index if the size of the array is written in the same function. The part called `address` watches the memory itself. It also finds the mistake in other functions, where the size is not known.)

If an index comes from outside, for example from a user, check it *before* you use it. People count from 1, so here, `day` goes from 1 to 7, and the index is `day - 1`, from 0 to 6:

```c
if (day >= 1 && day <= DAYS) {
    printf("%d\n", degrees[day - 1]);
} else {
    printf("There is no such day.\n");
}
```

```flow alt="An index comes from outside. Is it at least 0 and smaller than the size? If yes, use the element. If no, refuse it."
An index comes from outside -> Is it 0 or more, and smaller than the size? -yes-> Use the element [good]
Is it 0 or more, and smaller than the size? -no-> Refuse it, with a message [bad]
```

::: bug-story The letter that asked for too much
When your browser talks to a website, the two keep a connection open. From time to time, one of them asks: "Are you still there?" To test this, it sends a word and the length of the word, for example: "Answer with *bird*, 4 letters." The other side stores the word in an array, and sends 4 letters back from there.

Many websites used a program called OpenSSL for this. In 2014, two teams found out what it did when somebody lied about the length: "Answer with *bird*, 64,000 letters." It believed the number:

```layers alt="In the memory of the website: first the letters b, i, r, d. Directly behind them, other data: a password of another user, a secret key, and so on. Asked for 4 letters, it sends bird. Asked for 64000, it sends everything that lies behind it, too."
In the memory of the website | `bird` | a password of somebody else | a secret key | and so on
"4 letters": it sends | `bird` | | |
"64,000 letters": it sends | `bird` | the password | the key | 64,000 bytes in total
```

So anybody could read the memory of the website, piece by piece. It is the mistake of this chapter: reading beyond the end of an array, because nobody compared the number with the length of the word that had really arrived.

The mistake was called *Heartbleed*. It had been in the program for two years, on a large share of all websites in the world. Nothing had crashed, so nobody had noticed anything.
:::

## What an array cannot do [Core]

An array is a row of variables, and in most places, C works only with the single elements. So some things that work with an `int` do not work with a whole array:

| Not like this | But like this |
|---|---|
| `b = a;` (copy) | a loop: `b[i] = a[i];` |
| `if (a == b)` (compare) | a loop that compares each element |
| `printf("%d", a);` | a loop that prints each element |

The first one is a compiler error. The second one is allowed by the language, but it compares *where* the two lie and not what is in them, so it is always false for two arrays. GCC warns about it. For the third one, GCC warns, too: `%d` needs one `int`.

An array also cannot grow. The size is fixed for the whole life of the array. If you do not know how many values will come, declare it large enough and count in a second variable how many places are used:

```c file=some.c input="8 6 7 -1\n"
#include <stdio.h>

enum { MAX = 100 };

int main(void)
{
    int marks[MAX] = {0};
    int used = 0;
    int mark = 0;

    printf("Marks (-1 to end): ");
    while (used < MAX && scanf("%d", &mark) == 1 && mark >= 0) {
        marks[used] = mark;
        used++;
    }

    printf("%d marks, the last one is %d\n", used, used > 0 ? marks[used - 1] : 0);
    return 0;
}
```

```output for=some.c
Marks (-1 to end): 8 6 7 -1
3 marks, the last one is 7
```

Look at the condition of the loop. `used < MAX` comes *first*. If the array is full, this part is false, and because of the [short circuit](03-02-combining-conditions.md) of `&&`, `scanf` is not called at all. So nothing is read for which there is no room. And `used` has two meanings at the same time: how many there are, and where the next one goes.

::: in-firmware Fixed sizes on purpose
In firmware, a fixed size is not a disadvantage. The chip has perhaps 20 KB of memory, and nobody can add more. An array such as `uint16_t samples[256];` occupies exactly 512 bytes, always, and you know this number before the device runs for the first time. The question "what do we do if it is full?" has to be answered in any case. With a fixed size, you cannot forget it.
:::

## Mistakes everyone makes [Core]

::: mistake One too many
```c file=one-more.c broken
#include <stdio.h>

int main(void)
{
    int squares[5];

    for (int i = 1; i <= 5; i++) {
        squares[i] = i * i;
    }
    printf("Five squares are stored.\n");
    return squares[1] - 1;     /* only so that squares is used */
}
```

```output for=one-more.c tool=sanitizer match="one-more\.c:8:\d+: runtime error: index 5 out of bounds for type 'int \[5\]'"
one-more.c:8:16: runtime error: index 5 out of bounds for type 'int [5]'
```

**What you see:** without the sanitizer, perhaps nothing. `squares[0]` was never filled, and `squares[5]` was written into foreign memory.

**Why:** the loop counts like a person, from 1 to 5.

**Fixed:** `for (int i = 0; i < 5; i++) { squares[i] = (i + 1) * (i + 1); }`

**How to avoid it:** let the *index* always run from 0. If people should see 1 to 5, add 1 when you print.
:::

::: mistake Mixing up index and value
```c file=index-value.c broken
#include <stdio.h>

int main(void)
{
    int heights[4] = {170, 182, 165, 178};
    int tallest = 0;

    for (int i = 1; i < 4; i++) {
        if (heights[i] > tallest) {
            tallest = i;
        }
    }
    printf("The tallest person has number %d.\n", tallest);
    return 0;
}
```

```output for=index-value.c
The tallest person has number 3.
```

**What you see:** number 3 with 178 cm, although number 1 has 182 cm.

**Why:** `tallest` contains an *index*, but it is compared with a *height*. Every height is larger than 0, 1 or 2, so the condition is true each time, and the last person always wins.

**Fixed:** `if (heights[i] > heights[tallest])`

**How to avoid it:** let the name say what it is: `tallest_index` for a number of a place, and `max_height` for a height in centimetres.
:::

Some shorter ones:

- **`int a[3] = {1, 2, 3, 4};`.** Too many values. GCC warns, and the 4 is lost.
- **`a[i++] = i;`.** The order is not fixed, so this is undefined. Write two lines.
- **A negative index.** `a[-1]` is just as wrong as `a[5]`. It happens when you compare each element with the one before it: for `i = 0`, `a[i - 1]` is `a[-1]`. So such a loop has to begin with `i = 1`.
- **`sizeof a` as the number of elements.** That is the number of *bytes*. For an `int`, it is four times too large.

::: wondering
**Why does C not check the index?** It would cost a comparison with every access. When C was made, around 1972, that was a lot, and in the innermost loops, it still counts today. Other languages check. In C, you have the sanitizer for testing and your own `if` for values from outside.

**Can I create an array whose size the user types in?** There is a way that is good only for small sizes. It comes in [the chapter on grids](05-04-grids.md), and a better one in [Part 7](07-02-dynamic-memory.md). Until then: large enough, and count what is used.

**Is `5[a]` really allowed?** Yes! It means the same as `a[5]`. You will understand why in Part 6. Please never use it.
:::

::: tip Draw boxes
If you are not sure about an index, draw the array as a row of boxes with the numbers 0, 1, 2, ... below. Put your finger on the first box and on the last one, and ask yourself for both: which value does `i` have here? This takes ten seconds, and it prevents most mistakes with arrays.
:::

## Naming single places [Deeper]

In an initialiser, you can say which element a value is for. This is called a **designated initialiser**:

```c file=designated.c
#include <stdio.h>

enum { MONDAY, TUESDAY, WEDNESDAY, THURSDAY, FRIDAY, SATURDAY, SUNDAY, DAYS };

int main(void)
{
    int opening_hours[DAYS] = {
        [MONDAY] = 8,
        [THURSDAY] = 11,
        [SATURDAY] = 5
    };

    for (int day = 0; day < DAYS; day++) {
        printf("%d ", opening_hours[day]);
    }
    printf("\n");
    return 0;
}
```

```output for=designated.c
8 0 0 11 0 5 0
```

All others become 0. This fits well with `enum` constants: if somebody changes the order of the names, each value still belongs to the right name. And you know that an `enum` counts by itself: `MONDAY` is 0, `SUNDAY` is 6, and `DAYS` is 7. That is exactly the number of days, for free. You will see this pattern in many real programs.

After `[5] = 1`, you can go on with a simple value. It goes to the next place: `{[5] = 1, 2}` puts the 1 at place 5 and the 2 at place 6. And in `int a[] = {[9] = 1};`, the highest index decides the size, so there are 10 elements.

## The exact rules [Expert]

- Only the elements from `a[0]` to `a[n - 1]` may be read or written. The *address* of the place directly behind the last one, `&a[n]`, may be calculated, but nothing may be read or written there. This is important for pointers, in [Part 6](06-03-pointer-arithmetic.md).
- The size must be a constant expression above 0. An array of size 0 is an extension of GCC, and `-Wpedantic` warns about it. If the size is a variable, it is a variable-length array, with rules of its own.
- `{}` as an initialiser, with nothing in it, is allowed only from C23 on. In C17, write `{0}`.
- The order in which the expressions in an initialiser are worked out is not specified. So do not put anything with a side effect there.
- The largest possible array is limited by `size_t`, and practically by the place where it lies. A local array of 10 million `int`s is too much for the [stack](04-05-recursion.md), the memory for local variables, which usually has 8 MB on Linux. They need 40 MB, and the program crashes when it enters the function. For large tables, use `static`, or the dynamic memory of Part 7.
- An index can have any integer type. But be careful with unsigned types: with `unsigned int`, `i - 1` for `i = 0` gives a huge number and not -1.

## Exercises [Core]

Save your answers in `my-work/05-02/`, and check them from there with
`python3 ../../tools/try.py 05-02 1`.

::: exercise 1 Predict, then change
What does this program print? Draw the boxes.

```c file=ex1-start.c
#include <stdio.h>

int main(void)
{
    int a[5] = {4, 3};

    a[2] = a[0] + a[1];
    a[a[1]] = 9;
    a[4]++;

    for (int i = 0; i < 5; i++) {
        printf("%d ", a[i]);
    }
    printf("\n");
    return 0;
}
```

```output for=ex1-start.c predict
4 3 7 9 1
```

Save it as `ex1.c`, and change only the initialiser, so that it prints `1 2 9 0 1`.

::: hint
In `a[a[1]] = 9`, the inner part comes first. What is `a[1]`?
:::

::: hint
The 9 has to go to place 2. So which value must `a[1]` have? `a[2]` is overwritten in this case.
:::

::: solution
```c file=ex1.c
#include <stdio.h>

int main(void)
{
    int a[5] = {1, 2};

    a[2] = a[0] + a[1];
    a[a[1]] = 9;
    a[4]++;

    for (int i = 0; i < 5; i++) {
        printf("%d ", a[i]);
    }
    printf("\n");
    return 0;
}
```

```output for=ex1.c
1 2 9 0 1
```
:::
:::

::: exercise 2 Complete the change of temperature
The program should print how much each day differs from the day before, with a sign. `%+d` prints one. Save it as `ex2.c`. Its only output should be the line `+3 +6 +3 -5 -5 -5`, with a space after each number. (So the `printf` with the days has to go.)

```c file=ex2-starter.c starter
#include <stdio.h>

int main(void)
{
    int degrees[] = {12, 15, 21, 24, 19, 14, 9};
    int days = (int)(sizeof degrees / sizeof degrees[0]);

    printf("%d days\n", days);
    return 0;
}
```

::: hint
Seven days, but only six differences. Where does the loop have to begin or end?
:::

::: hint
If you calculate `degrees[i] - degrees[i - 1]`, the first possible `i` is 1. Remove the old `printf`, and print a space after each number.
:::

::: solution
```c file=ex2.c
#include <stdio.h>

int main(void)
{
    int degrees[] = {12, 15, 21, 24, 19, 14, 9};
    int days = (int)(sizeof degrees / sizeof degrees[0]);

    for (int i = 1; i < days; i++) {
        printf("%+d ", degrees[i] - degrees[i - 1]);
    }
    printf("\n");
    return 0;
}
```

```output for=ex2.c
+3 +6 +3 -5 -5 -5
```
:::
:::

::: exercise 3 Repair the copy
This program should copy an array in reverse order and print `5 4 3 2 1`. There are three mistakes. (Think of it like this: the last element of an array has the index `SIZE - 1`, and the one before it `SIZE - 2`. So counted from the end, element `i` is `SIZE - 1 - i`.) Save it as `ex3.c`, and use the sanitizers.

```c file=ex3-starter.c starter
#include <stdio.h>

enum { SIZE = 5 };

int main(void)
{
    int from[SIZE] = {1, 2, 3, 4, 5};
    int to[SIZE] = {0};

    for (int i = 0; i < SIZE; i++) {
        to[i] = from[SIZE - i];
    }
    for (int i = 0; i <= sizeof to; i++) {
        printf("%d ", to[i]);
    }
    printf("\n");
    return 0;
}
```

::: hint
Which index does `from` get in the first iteration, for `i` equal to 0?
:::

::: hint
What does `sizeof to` count? And should there be `<` or `<=`?
:::

::: solution
```c file=ex3.c
#include <stdio.h>

enum { SIZE = 5 };

int main(void)
{
    int from[SIZE] = {1, 2, 3, 4, 5};
    int to[SIZE] = {0};

    for (int i = 0; i < SIZE; i++) {
        to[i] = from[SIZE - 1 - i];
    }
    for (int i = 0; i < SIZE; i++) {
        printf("%d ", to[i]);
    }
    printf("\n");
    return 0;
}
```

```output for=ex3.c
5 4 3 2 1
```

`SIZE - 1 - i` is a formula worth remembering: it counts from the end.
:::
:::

::: exercise 4 From an empty file
Write a program `ex4.c` that counts how often each number was thrown with a dice. It reads numbers from 1 to 6. Anything else, such as 0, 7 or a word, ends the input. Then it prints a line for each number, with one `*` for each throw:

```
Throws (0 to end): 3 6 3 1 0
1: *
2: 
3: **
4: 
5: 
6: *
```

There is exactly one space after the colon. Use an array of six counters: the number that was thrown decides which counter grows. So a *value* becomes an *index*. Do not write an `if` for each single number.

::: hint
The number that was thrown tells you which counter to increase. That is the whole idea.
:::

::: hint
Either use an array with 7 places and leave place 0 empty, or use `count[number - 1]`. Check the range before you use the number as an index.
:::

::: solution
```c file=ex4.c input="3 6 3 1 0\n"
#include <stdio.h>

enum { SIDES = 6 };

int main(void)
{
    int count[SIDES] = {0};
    int number = 0;

    printf("Throws (0 to end): ");
    while (scanf("%d", &number) == 1 && number >= 1 && number <= SIDES) {
        count[number - 1]++;
    }

    for (int i = 0; i < SIDES; i++) {
        printf("%d: ", i + 1);
        for (int k = 0; k < count[i]; k++) {
            printf("*");
        }
        printf("\n");
    }
    return 0;
}
```

```output for=ex4.c
Throws (0 to end): 3 6 3 1 0
1: *
2:
3: **
4:
5:
6: *
```

```output for=ex4.c input="7\n"
Throws (0 to end): 7
1:
2:
3:
4:
5:
6:
```

This is called a *histogram*. A value becomes an index: you will meet this trick again and again.
:::
:::

::: challenge 5 The sieve
More than 2000 years ago, the Greek scholar Eratosthenes had an idea for finding [prime numbers](03-07-nested-loops-break-continue.md) without a single division. Write down all numbers from 2 to 100. Take the first one, 2, and cross out all its multiples: 4, 6, 8 and so on. Take the next one that is not crossed out, 3, and do the same. Go on in this way. What is left at the end are the primes.

Write a program that does this with an array of `bool` and prints the primes up to 100 in one line, each followed by a space. On a second line, it prints how many there are, as in `25 primes`.

::: hint
The index is the number itself. `crossed[15]` says whether 15 has been crossed out. How large must the array be, so that `crossed[100]` exists?
:::

::: hint
Two nested loops: the outer one goes through the numbers from 2. If the number is not crossed out, it is a prime, and the inner loop crosses out its multiples: begin with twice the number, and go up in steps of the number.
:::

::: solution
```c file=ex5.c
#include <stdbool.h>
#include <stdio.h>

enum { LIMIT = 100 };

int main(void)
{
    bool crossed[LIMIT + 1] = {false};
    int primes = 0;

    for (int n = 2; n <= LIMIT; n++) {
        if (crossed[n]) {
            continue;
        }
        printf("%d ", n);
        primes++;
        for (int k = 2 * n; k <= LIMIT; k += n) {
            crossed[k] = true;
        }
    }
    printf("\n%d primes\n", primes);
    return 0;
}
```

```output for=ex5.c
2 3 5 7 11 13 17 19 23 29 31 37 41 43 47 53 59 61 67 71 73 79 83 89 97
25 primes
```
:::
:::

## Quiz [Core]

```quiz
Q: `int a[8];` What is the last valid element?
- [x] `a[7]` :: Yes. Size minus 1.
- [ ] `a[8]` :: The 8 is the size. Counting begins with 0.
- [ ] `a[9]` :: This would be even further outside.
why: 8 elements have the indexes 0 to 7.

Q: A program reads `a[8]` from this array. What happens?
- [x] The behaviour is undefined :: Yes. A wrong value, a crash, or nothing that you notice.
- [ ] The compiler reports an error :: At most a warning, and often nothing.
- [ ] It always crashes :: Mostly not. That is what makes it so dangerous.
why: C does not check. The sanitizer does.

Q: What is `sizeof a / sizeof a[0]` for `double a[12];`?
- [ ] 96 :: That is `sizeof a`, the number of bytes.
- [ ] 8 :: That is `sizeof a[0]`, the size of one element.
- [x] 12 :: Yes. 96 bytes, divided by 8 bytes for each.
why: All bytes divided by the bytes of one element.

Q: How do you copy an array `a` with 10 elements into `b`?
- [ ] `b = a;` :: Not allowed. An array cannot be assigned as a whole.
- [x] `for (int i = 0; i < 10; i++) { b[i] = a[i]; }` :: Yes, element by element.
- [ ] `b[10] = a[10];` :: This is a single element, and one that does not even exist.
why: An array is a row of variables, and each one has to be assigned.
```

## Summary [Core]

::: summary
- An array is a row of variables of the same type, without gaps. Its size is fixed.
- The index says how far an element is from the start. It goes from 0 to size - 1.
- The loop that fits is `for (int i = 0; i < size; i++)`.
- Outside of the array, the behaviour is undefined, and mostly you notice nothing. Test with the sanitizers.
- With a short initialiser, the rest is 0. Without any, a local array contains anything.

| To do this | Write this |
|---|---|
| 7 whole numbers, all 0 | `int a[7] = {0};` |
| let the compiler count | `int a[] = {2, 3, 5};` |
| number of elements | `sizeof a / sizeof a[0]` |
| from the end | `a[size - 1 - i]` |
| value as an index | `count[number - 1]++;` |
:::

You have now written the same loop many times: for the sum, for the largest value, for printing. It is time to put them into functions. But when you hand an array to a function, something happens that does not fit with what you know about copies.
