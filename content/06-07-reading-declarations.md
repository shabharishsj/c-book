# Reading declarations

This line stands in the C standard itself. It is the declaration of a perfectly normal library function:

```c
void (*signal(int sig, void (*func)(int)))(int);
```

What is this? A function? A pointer? Two functions? And what does it hand back? Even people who have written C for many years stop here and think.

But you do not have to guess. For declarations, there is a rule that always works, and with it, reading becomes a matter of a few mechanical steps. At the end of this chapter, you will take exactly this line apart. And then you will learn how to write it so that nobody has to take it apart at all.

::: goals
- Read any C declaration aloud, step by step
- Tell apart an array of pointers and a pointer to an array
- Write such declarations yourself
- Make difficult declarations simple with `typedef`
:::

## The idea behind it [Core]

Why does one write `int *p` and not something like `p: pointer to int`? The makers of C had an idea for it: **a declaration looks like the use.**

`int *p;` says: "if you write `*p`, you get an `int`." `int a[5];` says: "if you write `a[i]`, you get an `int`." `int f(double);` says: "if you write `f(1.5)`, you get an `int`."

So on the left stands the type that you get at the end. On the right stands the name, together with everything that you have to do to it to get there. For simple cases, that is beautiful. For combined ones, you need to know which operator comes first. And you know that already: in [the table of precedence](04-10-order-in-expressions.md), the brackets `[ ]` and `( )` behind a name stand *above* the star.

## The rule [Core]

1. Find the **name**. Say: "(name) is ..."
2. Look to the **right**. `[5]` means "an array of 5 ...". `(...)` means "a function that takes ... and hands back ...". Go on to the right until you come to the end, or to a closing `)` that was opened on the *left* of the name, as in `(*a)`. (`[5]` or `(void)` is different: it is opened and closed on the right of the name, so you read it as a whole.)
3. Now look to the **left**. `*` means "a pointer to ...", and `*const` means "a constant pointer to ...". Go on to the left until you come to a `(` or to the type.
4. If you have stopped at a `(`, everything you have read so far stands in a pair of round brackets, as in `(*a)`. Go **out of this pair**, and begin again at step 2.
5. At the very end, say the **type** on the left.

In short: *right as far as possible, then left, then out.* It is called the **right-left rule**, or the spiral rule, because the path goes round the name like a spiral.

```flow alt="Begin at the name. First read everything on the right, square or round brackets. Then read the stars on the left. Is there a round bracket around all of this? Then go out of it, and look to the right again. If not, read the type. Finished."
Begin at the name -> Look right: read each `[ ]` and `( )` -> Look left: read each star -> Is there a pair of round brackets around all this?
Is there a pair of round brackets around all this? -yes-> Go out of it -> Look right: read each `[ ]` and `( )`
Is there a pair of round brackets around all this? -no-> Read the type on the left: finished
```

Try it with these, from easy to difficult:

| Declaration | Read |
|---|---|
| `int *p` | p is a pointer to int |
| `int a[5]` | a is an array of 5 int |
| `int *a[5]` | a is an array of 5 pointers to int |
| `int (*a)[5]` | a is a pointer to an array of 5 int |
| `int *f(void)` | f is a function that takes nothing and hands back a pointer to int |
| `int (*f)(void)` | f is a pointer to a function that takes nothing and hands back int |
| `const char *s[3]` | s is an array of 3 pointers to const char |

Let us take the third and the fourth one apart slowly.

**`int *a[5]`**: The name is `a`. On the right stands `[5]`: "an array of 5". Further to the right, there is nothing. On the left stands `*`: "pointers to". Then the type: "int". So: *a is an array of 5 pointers to int.*

**`int (*a)[5]`**: The name is `a`. On the right stands a closing bracket, so there is nothing for now. On the left stands `*`: "a pointer to". Then comes the opening bracket. Go out of it. On the right stands `[5]`: "an array of 5". On the left, the type: "int". So: *a is a pointer to an array of 5 int.*

Here are both of them once more, step by step:

```layers alt="int star a in brackets 5: right, array of 5. Left, star, pointers to. Type, int. And int, brackets star a, brackets 5: right, nothing. Left, star, a pointer to. Out of the brackets, right, an array of 5. Type, int."
Step | `int *a[5]` | `int (*a)[5]`
1 | `a`: a is | `a`: a is
2 | right, `[5]`: an array of 5 | right: nothing, there is a `)`
3 | left, `*`: pointers to | left, `*`: a pointer to
4 | no brackets around it | out of the brackets, right, `[5]`: an array of 5
5 | the type: int | the type: int
```

Only the order of "array" and "pointer" is different. And that makes them two completely different things.

::: mental-model Unpacking a parcel
A declaration is like a parcel with several layers of wrapping paper. The name lies in the innermost place. You unpack from the *inside to the outside*. Each `[5]`, each `(void)` and each star is one layer. Round brackets around a star and a name, as in `(*a)`, are no layer. They only say: "unpack this first".

**Where this breaks down:** a real parcel is unpacked from the outside. Whoever tries that with declarations, that is, whoever reads from left to right, gets lost.
:::

```quiz
Q: What is `char *names[10]`?
- [ ] A pointer to an array of 10 characters :: This would need round brackets: `char (*names)[10]`.
- [ ] A string with 10 letters :: The star would be missing, in this case: `char names[10]`.
- [x] An array of 10 pointers to char :: Yes. First right, then left.
why: The `[10]` on the right comes before the star on the left.
```

## Array of pointers, pointer to an array [Core]

These two look nearly the same and are completely different:

```c file=both.c
#include <stdio.h>

int main(void)
{
    int grid[3][4] = {{1, 2, 3, 4}, {5, 6, 7, 8}, {9, 10, 11, 12}};

    int *list[3] = {grid[0], grid[1], grid[2]};
    int (*row)[4] = grid;

    printf("list: %zu bytes, row: %zu bytes\n", sizeof list, sizeof row);
    printf("%d %d\n", list[2][1], (*row)[1]);

    row++;
    printf("%d %d\n", (*row)[1], row[1][1]);
    return 0;
}
```

```output for=both.c
list: 24 bytes, row: 8 bytes
10 2
6 10
```

| | `int *list[3]` | `int (*row)[4]` |
|---|---|---|
| is | 3 addresses | *one* address |
| `sizeof` | 24 | 8 |
| points to | single `int`s | a whole row of 4 `int`s |
| `+ 1` means | the next address in the list | one complete row further |

Now the second and the third line of the output. `list[2][1]` takes the address number 2 from the list, which leads to the third row, and there the element 1: that is 10. `*row` is the whole row to which `row` points, at first `{1, 2, 3, 4}`. So `(*row)[1]` is 2.

After `row++`, `row` points to the second row, `{5, 6, 7, 8}`, and `(*row)[1]` is 6. And `row[1]` means, as with every pointer, "one further from here". Here, one further is one *row* further, so it is the third row, and `row[1][1]` is 10.

You have been using a pointer to an array all the time without knowing it. If you hand a grid to a function, it turns into the address of its first element. The first element of a grid is a *row*. So these two parameters mean the same:

```c
void print_grid(int grid[][4], int rows);
void print_grid(int (*grid)[4], int rows);
```

Now you also know why the number of columns has to be there: it belongs to the type of what the pointer points to. Without it, `grid + 1` could not be calculated.

## Making it simple: typedef [Core]

With `typedef`, you give a type a name of your own. It is written exactly like the declaration of a variable, with the word `typedef` in front. What would be the name of the variable is then the name of the type:

```c file=names.c
#include <stdio.h>

typedef int Row[4];
typedef int (*Operation)(int, int);

int add(int a, int b)
{
    return a + b;
}

int multiply(int a, int b)
{
    return a * b;
}

int main(void)
{
    Row grid[2] = {{1, 2, 3, 4}, {5, 6, 7, 8}};
    Row *second = &grid[1];
    Operation steps[2] = {add, multiply};

    printf("%d\n", (*second)[3]);
    printf("%d %d\n", steps[0](3, 4), steps[1](3, 4));
    return 0;
}
```

```output for=names.c
8
7 12
```

`Row` is "an array of 4 int". `Row *second` can be read by anybody: second is a pointer to a Row. And `Operation steps[2]` is "an array of 2 Operations". Without `typedef`, the same line would be: `int (*steps[2])(int, int)`. (How one uses pointers to functions comes in [the next chapter](06-08-function-pointers.md).)

`typedef` creates no new type and no memory. It is only a second name. In this book, such names begin with a capital letter.

Two things about functions are new here. First, `add` without round brackets does not call the function. It stands for the *address* of the function, just as the name of an array stands for the address of its first element. So `{add, multiply}` is a list of two addresses. Second, `steps[0](3, 4)` calls the function that lies at this address. Strictly by the rule, one would write `(*steps[0])(3, 4)`, with a star to follow the address. C allows both, and the short form is easier to read. The next chapter says more about it.

When is it worth it? Nearly always for pointers to functions, and for arrays that have a meaning of their own, such as a row or a board. For a simple `int *`, on the other hand, one should not hide the star. A reader has to see that it is a pointer.

::: in-firmware The table of interrupts
An *interrupt* is an event for which the chip interrupts its normal work for a moment. At the beginning of the memory of a small chip lies a table with the addresses of functions. Each event has its own place in this table. If a button is pressed or a timer runs out, the hardware takes the address from the place of this event and calls the function. In the source code, you find something like this:

`void (*const vectors[])(void) = {reset_handler, button_handler, timer_handler};`

Right-left: *vectors is an array of constant pointers to functions that take nothing and hand back nothing.* With `typedef void (*Handler)(void);`, it becomes `const Handler vectors[] = {...};`. You will write exactly this table in [Part 16](16-08-startup-code.md).
:::

## The monster from the beginning [Core]

`void (*signal(int sig, void (*func)(int)))(int);`

1. The name is `signal`.
2. On the right, `(int sig, void (*func)(int))`: "a function that takes an `int`, and a second thing". What is this second thing? For it, the rule begins anew, as if it were a declaration of its own. The name is `func`. On the right stands a `)`, so there is nothing for now. On the left stands a star: "a pointer to". Out of the brackets, on the right `(int)`: "a function that takes an int". On the left of it all stands the type `void`: "and hands back nothing".
3. Back to `signal`. On the left, a star: "it hands back a pointer to".
4. Out of the brackets. On the right, `(int)`: "a function that takes an int".
5. On the left, the type `void`: "and hands back nothing".

So all together: *signal is a function. It takes a number and a pointer to a function, and it hands back a pointer to a function, of the same type as `func`.*

With `typedef`, it looks like this, and it means exactly the same:

```c
typedef void (*Handler)(int);

Handler signal(int sig, Handler func);
```

In this form, it is understood by everybody. And what is it good for? With `signal`, you tell the system: "if the event with this number happens, call this function of mine." Such an event is, for example, that the user presses Ctrl+C. The result is the address of the function that was registered for this event *before*, so that you can register it again later. More about it comes in [Part 13](13-09-signals.md).

## Mistakes everyone makes [Core]

::: mistake Forgetting the round brackets
```c file=no-brackets.c should-fail
#include <stdio.h>

int main(void)
{
    int grid[2][3] = {{1, 2, 3}, {4, 5, 6}};
    int *row[3] = grid;

    printf("%d\n", row[1][0]);
    return 0;
}
```

```output for=no-brackets.c tool=compiler
no-brackets.c: In function ‘main’:
no-brackets.c:6:19: error: invalid initializer
    6 |     int *row[3] = grid;
      |                   ^~~~
```

**What you see:** "invalid initializer".

**Why:** without brackets, `row` is an array of three pointers, and an array cannot be filled with an address.

**Fixed:** `int (*row)[3] = grid;`

**How to avoid it:** if you want "pointer to ...", star and name must be alone in a pair of round brackets.
:::

::: mistake Following in the wrong order
```c file=order.c broken
#include <stdio.h>

int main(void)
{
    int grid[2][3] = {{1, 2, 3}, {4, 5, 6}};
    int (*row)[3] = grid;

    printf("%d\n", *row[1]);
    printf("%d\n", (*row)[1]);
    return 0;
}
```

```output for=order.c
4
2
```

**What you see:** 4 and 2. You wanted 2 in both cases.

**Why:** in `*row[1]`, the `[1]` comes first. That is one row further. Then the star takes the first element of it.

**Fixed:** `(*row)[1]`

**How to avoid it:** the use looks like the declaration. If there are brackets in `int (*row)[3]`, they are also there in `(*row)[1]`.
:::

Some shorter ones:

- **`int* a, b;`.** This looks like two pointers. But the star belongs to `a` only, and `b` is a normal `int`. For two pointers, write `int *a, *b;`.
- **`char *f(void)[5]`.** This says that f is a function that hands back an array, and that does not exist. The compiler reports it. A function can only hand back a *pointer* to an array: `char (*f(void))[5]`.
- **`typedef int *IntPtr;`.** It hides the star. And `const IntPtr p` is then `int *const p`: the pointer is protected, and not the target, as most people would think.
- **Confusing `int *(*f)(void)` with `int (*f)(void)`.** In both, f is a pointer to a function. But the function in the first one hands back a pointer to int, and in the second one an int. The star outside the brackets belongs to the result.

::: wondering
**Do people really write such declarations?** Arrays of pointers: every day. Pointers to functions: often. Pointers to arrays: sometimes. Anything beyond that is nearly always hidden behind a `typedef`. But you have to be able to read it, because it does occur in error messages and in old code.

**Is there a tool for it?** Yes, `cdecl`. It translates both ways between C and English, and there is a web page with the same name. It has been around since the 1980s. That such a tool exists at all says enough about the notation.

**How do I write the type without a name, for example in a cast?** Write the declaration and leave out the name. `int (*row)[4]` becomes `int (*)[4]`, and `int *list[3]` becomes `int *[3]`. When you read such a type, first look for the place where the name is missing: it is directly behind the stars.
:::

::: tip Write it the other way round
If you have to write a difficult declaration, begin with the name and go through your sentence from the front to the back. "steps is an array of 3": `steps[3]`. "of pointers to": `*steps[3]`. "functions that take an int": the `(int)` must be read *after* the star, so now the brackets are needed, `(*steps[3])(int)`. "and hand back double": `double (*steps[3])(int)`. Each part of the sentence adds one layer on the outside.
:::

::: fun-fact Two inventors, two opinions
In 1993, Dennis Ritchie looked back at the history of C. He wrote openly that beginners stumble over two things in particular: arrays and pointers, and the declarations that look like the use. If the star stood *behind* the name and not in front, many brackets would not be needed. A colleague had pointed that out, but it was too late to change it. Nevertheless, Ritchie was still content with his idea.

Bjarne Stroustrup, who developed C++ from C, and so had to take over the notation, was less kind. He called this way of writing declarations an experiment that failed.

Newer languages do it differently. In Go, whose makers include Ken Thompson from the original Unix team, one writes `var a [5]*int`, and reads it from left to right: a, array of 5, pointers to int.
:::

## Pointers to a whole array [Deeper]

A pointer to an array carries the length in its type. So a function can insist on exactly 3 elements:

```c file=exact.c
#include <stdio.h>

double length_squared(const double (*v)[3])
{
    double total = 0.0;

    for (size_t i = 0; i < sizeof *v / sizeof (*v)[0]; i++) {
        total += (*v)[i] * (*v)[i];
    }
    return total;
}

int main(void)
{
    const double point[3] = {1.0, 2.0, 2.0};

    printf("%.1f\n", length_squared(&point));
    return 0;
}
```

```output for=exact.c
9.0
```

Here, `sizeof *v` works in the function, because `*v` is a real array. If you hand over the address of an array with 2 elements, GCC reports `incompatible-pointer-types`. The price is the unusual notation, `&point` in the call and `(*v)[i]` in the function. One sees it seldom, but it is the only way in C to have the exact length checked.

## Sizes that are variables [Expert]

In [the chapter on grids](05-04-grids.md), you saw a parameter such as `char grid[rows][cols]`. As a parameter, a grid is a pointer to its first row, so this means `char (*grid)[cols]`. Its type depends on a *variable*. Such types are called **variably modified types**.

```c file=variable.c
#include <stdio.h>

long total(int rows, int cols, int (*grid)[cols])
{
    long sum = 0;

    for (int r = 0; r < rows; r++) {
        for (int c = 0; c < cols; c++) {
            sum += grid[r][c];
        }
    }
    return sum;
}

int main(void)
{
    int small[2][2] = {{1, 2}, {3, 4}};
    int wide[1][5] = {{1, 2, 3, 4, 5}};

    printf("%ld %ld\n", total(2, 2, small), total(1, 5, wide));
    return 0;
}
```

```output for=variable.c
10 15
```

They have nothing to do with the danger of large arrays on the stack, because only a pointer is created here. Since C11, a compiler may leave out both, these types and the arrays of variable length. C23 has changed that for the types: every compiler must know them again, because they are useful and not dangerous. Creating variable-length arrays on the stack remains optional.

In a prototype without names, one writes a star in place of the size: `long total(int, int, int (*)[*]);`.

More details:

- An array of functions, a function that hands back a function, and a function that hands back an array do not exist. (*Pointers* to functions and to arrays may stand in all these places, as in `steps` and `signal`.) If you arrive at one of them when reading, you have read wrongly, or the declaration is invalid.
- `int f()` means in C17: a function whose parameters are not said. From C23 on, it means the same as `int f(void)`.
- Words such as `const` belong to what stands directly to their *left*. Only if there is nothing on the left, they belong to what stands on their right. So `const int *` and `int const *` are the same.

## Exercises [Core]

Save your answers in `my-work/06-07/`, and check them from there with
`python3 ../../tools/try.py 06-07 1`.

::: exercise 1 Predict, then change
Which sizes does this program print? (An `int` has 4 bytes, a pointer 8, and a `char` 1.) Read each declaration aloud first.

```c file=ex1-start.c
#include <stdio.h>

int main(void)
{
    char *a[6];
    char (*b)[6];
    int c[2][3];
    int (*d)[3] = c;

    printf("%zu\n", sizeof a);
    printf("%zu\n", sizeof b);
    printf("%zu\n", sizeof *b);
    printf("%zu %zu %zu\n", sizeof c, sizeof d, sizeof *d);
    return 0;
}
```

```output for=ex1-start.c predict
48
8
6
24 8 12
```

Save it as `ex1.c`, and change only the declaration of `a`, so that the first line is `6`.

::: hint
`sizeof` does not carry out the expression behind it. So `sizeof *b` is allowed, although `b` has no value. It asks only for the type.
:::

::: hint
How does an array look that contains 6 characters, and not 6 addresses?
:::

::: solution
```c file=ex1.c
#include <stdio.h>

int main(void)
{
    char a[6];
    char (*b)[6];
    int c[2][3];
    int (*d)[3] = c;

    printf("%zu\n", sizeof a);
    printf("%zu\n", sizeof b);
    printf("%zu\n", sizeof *b);
    printf("%zu %zu %zu\n", sizeof c, sizeof d, sizeof *d);
    return 0;
}
```

```output for=ex1.c
6
8
6
24 8 12
```
:::
:::

::: exercise 2 Complete the declarations
In this program, five declarations are missing. Replace each comment by the declaration that it describes. The program should print `7 30 2 b 9`. Save it as `ex2.c`.

```c file=ex2-starter.c starter
#include <stdio.h>

int seven(void)
{
    return 7;
}

int main(void)
{
    int numbers[3] = {10, 20, 30};
    int grid[2][2] = {{1, 2}, {8, 9}};

    /* f is a pointer to a function that takes nothing and hands back int */
    /* p is a pointer to int */
    /* row is a pointer to an array of 2 int */
    /* texts is an array of 2 pointers to const char */
    /* whole is a pointer to an array of 3 int */

    f = seven;
    p = numbers;
    row = grid;
    texts[0] = "a";
    texts[1] = "b";
    whole = &numbers;

    printf("%d %d %d %s ", f(), (*whole)[2], (*row)[1], texts[1]);
    row++;
    printf("%d\n", (*row)[1]);
    return p[0] - 10;
}
```

::: hint
For which three of them do you need round brackets around star and name?
:::

::: hint
Wherever the sentence says "is a pointer to a function" or "is a pointer to an array".
:::

::: solution
```c file=ex2.c
#include <stdio.h>

int seven(void)
{
    return 7;
}

int main(void)
{
    int numbers[3] = {10, 20, 30};
    int grid[2][2] = {{1, 2}, {8, 9}};

    int (*f)(void);
    int *p;
    int (*row)[2];
    const char *texts[2];
    int (*whole)[3];

    f = seven;
    p = numbers;
    row = grid;
    texts[0] = "a";
    texts[1] = "b";
    whole = &numbers;

    printf("%d %d %d %s ", f(), (*whole)[2], (*row)[1], texts[1]);
    row++;
    printf("%d\n", (*row)[1]);
    return p[0] - 10;
}
```

```output for=ex2.c
7 30 2 b 9
```
:::
:::

::: exercise 3 Repair the table
This program should print the sum of each row, `6`, `15` and `24`. There are three mistakes: one in the declaration of the parameter, one where the function uses it, and one in the call. Save it as `ex3.c`.

```c file=ex3-starter.c starter
#include <stdio.h>

int row_sum(const int *row[3])
{
    int sum = 0;

    for (int i = 0; i < 3; i++) {
        sum += *row[i];
    }
    return sum;
}

int main(void)
{
    const int grid[3][3] = {{1, 2, 3}, {4, 5, 6}, {7, 8, 9}};

    for (int r = 0; r < 3; r++) {
        printf("%d\n", row_sum(grid[r]));
    }
    return 0;
}
```

::: hint
The function wants "a pointer to an array of 3 int". What does the parameter say at the moment?
:::

::: hint
If the parameter is `const int (*row)[3]`, how do you get to the element `i`? And what is the address of a whole row, `grid[r]` or `&grid[r]`?
:::

::: solution
```c file=ex3.c
#include <stdio.h>

int row_sum(const int (*row)[3])
{
    int sum = 0;

    for (int i = 0; i < 3; i++) {
        sum += (*row)[i];
    }
    return sum;
}

int main(void)
{
    const int grid[3][3] = {{1, 2, 3}, {4, 5, 6}, {7, 8, 9}};

    for (int r = 0; r < 3; r++) {
        printf("%d\n", row_sum(&grid[r]));
    }
    return 0;
}
```

```output for=ex3.c
6
15
24
```

In real life, `int row_sum(const int row[], int count)` would be simpler. This exercise is about reading.
:::
:::

::: exercise 4 From an empty file
Write a program `ex4.c` in which you name three types with `typedef`:

- `Text`: a pointer to `const char` (only for practice, because normally one does not hide this star)
- `Board`: an array of 3 rows with 3 `char` each
- `Test`: a pointer to a function that takes an `int` and hands back a `bool`

Then create a variable of each type (a text, a board filled with `.`, and a test that points to a function `is_even`), and print:

```
tic-tac-toe
...
.X.
...
4 is even: 1
```

The X stands in the middle.

::: hint
Write each one first as the declaration of a variable: `char board[3][3];`. Then put `typedef` in front, and replace the name.
:::

::: hint
`typedef bool (*Test)(int);`. You call it like a function: `test(4)`.
:::

::: solution
```c file=ex4.c
#include <stdbool.h>
#include <stdio.h>

typedef const char *Text;
typedef char Board[3][3];
typedef bool (*Test)(int);

bool is_even(int n)
{
    return n % 2 == 0;
}

int main(void)
{
    Text title = "tic-tac-toe";
    Board board = {{'.', '.', '.'}, {'.', '.', '.'}, {'.', '.', '.'}};
    Test test = is_even;

    board[1][1] = 'X';

    printf("%s\n", title);
    for (int r = 0; r < 3; r++) {
        for (int c = 0; c < 3; c++) {
            printf("%c", board[r][c]);
        }
        printf("\n");
    }
    printf("4 is even: %d\n", test(4));
    return 0;
}
```

```output for=ex4.c
tic-tac-toe
...
.X.
...
4 is even: 1
```
:::
:::

::: challenge 5 A small translator
Write a program that explains simple declarations. It reads one line in a simplified form: first the type as one word, then one space, and then a second word without any spaces. This second word consists of the stars (or none), a name of one letter, and at the end `[number]`, `()` or nothing. The program prints the prompt `Declaration: `, the user types the declaration, and the program answers with a sentence. For each star, print `pointer to`, always in the singular, even if that is not perfect English:

```
Declaration: int **p[7]
p is an array of 7 pointer to pointer to int
```

Further examples: `char *f()` gives `f is a function returning pointer to char`, `double x` gives `x is a double`, and `int *p` gives `p is a pointer to int`. You need not check the grammar. Only if one of the two words or the name is missing, print `I cannot read that.` and return 1.

Hint for the reading: `scanf("%15s %19s", type, rest)` reads both words.

::: hint
Go through `rest` with a pointer. First count the stars. Then comes the name. What follows decides about the first part of the sentence.
:::

::: hint
Exactly the right-left rule: print the name, then what is on the *right* of it, and only then the stars, once for each. The number between the square brackets can be printed character by character up to the `]`.
:::

::: solution
```c file=ex5.c input="int **p[7]\n"
#include <stdio.h>

int main(void)
{
    char type[16] = "";
    char rest[20] = "";
    const char *p = rest;
    int stars = 0;

    printf("Declaration: ");
    if (scanf("%15s %19s", type, rest) != 2) {
        printf("I cannot read that.\n");
        return 1;
    }

    while (*p == '*') {
        stars++;
        p++;
    }
    if (*p == '\0') {
        printf("I cannot read that.\n");
        return 1;
    }

    printf("%c is ", *p);
    p++;

    if (*p == '[') {
        printf("an array of ");
        for (p++; *p != ']' && *p != '\0'; p++) {
            printf("%c", *p);
        }
        printf(" ");
    } else if (*p == '(') {
        printf("a function returning ");
    } else {
        printf("a ");
    }

    for (int i = 0; i < stars; i++) {
        printf("pointer to ");
    }
    printf("%s\n", type);
    return 0;
}
```

```output for=ex5.c
Declaration: int **p[7]
p is an array of 7 pointer to pointer to int
```

```output for=ex5.c input="char *f()\n"
Declaration: char *f()
f is a function returning pointer to char
```

```output for=ex5.c input="double x\n"
Declaration: double x
x is a double
```

```output for=ex5.c input="int **\n" exit=1
Declaration: int **
I cannot read that.
```

For round brackets around a star, the program would have to go "out" and look to the right again. If you like a real challenge, build it in. A recursive function is well suited for it.
:::
:::

## Quiz [Core]

```quiz
Q: Where do you begin when you read a declaration?
- [ ] On the far left, with the type :: The type comes last.
- [ ] At the star :: Where the star comes in depends on what is on the right of the name.
- [x] At the name :: Yes. Then right, then left, then out of the brackets.
why: A declaration is unpacked from the inside to the outside.

Q: What is `int (*f)(double)`?
- [ ] A function that hands back a pointer to int :: This would be `int *f(double)`.
- [x] A pointer to a function that takes a double and hands back an int :: Yes. The brackets around `*f` make the star come first.
- [ ] A pointer to an int, multiplied by a double :: Nothing is calculated in a declaration.
why: With round brackets, star and name are read first.

Q: `int (*row)[8];` An `int` has 4 bytes. By how many bytes does `row + 1` move?
- [x] 32 :: Yes, a whole row of 8 `int`s.
- [ ] 4 :: This would be so for an `int *`.
- [ ] 8 :: This is the size of the pointer itself.
why: A pointer moves by the size of what it points to.

Q: What does `typedef` do?
- [x] It gives an existing type a second name :: Yes. For difficult types, that helps a lot.
- [ ] It creates a new variable :: The word looks like a declaration, but no memory is used.
- [ ] It creates a completely new type that fits no other one :: `Row` and `int [4]` are the same type.
why: It is only a name, and it is for the reader.
```

## Summary [Core]

::: summary
- A declaration looks like the use. The type on the left is what you get at the end.
- Reading: begin at the name, go right, then left, then out of the brackets.
- `int *a[5]` is an array of pointers. `int (*a)[5]` is a pointer to an array.
- As a parameter, a grid is a pointer to a row. That is why the number of columns is needed.
- With `typedef`, you give difficult types a name. Do not hide simple stars.

| To declare this | Write this |
|---|---|
| array of 5 pointers to int | `int *a[5];` |
| pointer to an array of 5 int | `int (*a)[5];` |
| pointer to a function that takes an int and hands back an int | `int (*f)(int);` |
| array of 3 such pointers | `int (*f[3])(int);` |
| a name for it | `typedef int (*Rule)(int);` |
:::

In this chapter, you have already put functions into variables, just in passing, as if that were nothing special. It is something special. In the next chapter, you find out what one can do with it: hand over not only data to a function, but also *what it should do*.
