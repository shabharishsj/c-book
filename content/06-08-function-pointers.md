# Function pointers

This program draws three curves with one and the same function. `plot` knows nothing about squares or steps. It is told what it should draw:

```c file=plot.c
#include <stdio.h>

int square(int x)
{
    return x * x / 4;
}

int falling(int x)
{
    return 16 - 2 * x;
}

int steps(int x)
{
    return x / 3 * 5;
}

void plot(const char *title, int (*curve)(int))
{
    printf("%s\n", title);
    for (int x = 0; x <= 8; x += 2) {
        for (int i = 0; i < curve(x); i++) {
            printf(" ");
        }
        printf("*\n");
    }
}

int main(void)
{
    plot("square", square);
    plot("falling", falling);
    plot("steps", steps);
    return 0;
}
```

```output for=plot.c
square
*
 *
    *
         *
                *
falling
                *
            *
        *
    *
*
steps
*
*
     *
          *
          *
```

Each curve lies on its side: x goes from the top to the bottom, and the value of the function goes to the right. The number of spaces is the value.

Now look at the calls: `plot("square", square)`. There are no round brackets behind `square`. So the function is not called here. It is *handed over*, like a number or a text. `plot` calls it later, whenever it needs a value.

Until now, you could hand over data to a function. From now on, you can also hand over behaviour.

::: goals
- Store the address of a function in a variable, and call the function through it
- Write functions that are told by the caller what to do
- Replace a long `switch` by a table of functions
- Avoid the calls that lead to nowhere
:::

## Functions have addresses, too [Core]

The machine code of a function lies in memory, just as data do. So it has an address: the place where its first instruction lies. A pointer to it is declared as you learned in [the last chapter](06-07-reading-declarations.md):

```c file=first.c
#include <stdio.h>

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
    int (*operation)(int, int) = add;

    printf("%d\n", operation(3, 4));
    operation = multiply;
    printf("%d\n", operation(3, 4));
    return 0;
}
```

```output for=first.c
7
12
```

`int (*operation)(int, int)` is read: *operation is a pointer to a function that takes two int and hands back an int.*

The call `operation(3, 4)` stands in the program twice, and both times it looks exactly the same. But the first one adds, and the second one multiplies. *Which* function runs is decided only while the program is running.

A few things about the notation:

| Written | Meaning |
|---|---|
| `operation = add;` | store the address. The name of a function, without brackets, turns into its address by itself. |
| `operation = &add;` | the same. The `&` is allowed, but not necessary. |
| `operation(3, 4)` | call the function to which it points |
| `(*operation)(3, 4)` | the same, in the older notation. You will find both. |
| `operation = add(3, 4);` | wrong! This calls `add`, and wants to store the 7. |

The *type* must match: the same parameters, and the same result. `operation` cannot take the address of a function that gets a `double` and hands back a `double`. The compiler checks it.

As always with such types, a name helps. Write the declaration of the variable, put `typedef` in front, and in the place of the variable stands the new name of the type:

```c
typedef int (*Operation)(int, int);

Operation operation = add;
```

::: mental-model A telephone number
A function is like a craftsman who works for you. If you write `add(3, 4)`, you call one certain craftsman. A function pointer is a slip of paper with a *telephone number*. Whoever has the slip can call, without knowing who will answer. If you write another number on it, somebody else comes next time, and the person who calls does not notice any difference.

**Where this breaks down:** if you dial a wrong number, somebody says "wrong number". If a function pointer contains a wrong address, the processor carries out whatever lies there, as if it were instructions.
:::

## Callbacks: "do this with each" [Core]

Suppose that you hand over a function A to a function B, and B calls A when it needs it. Then A is called a **callback**. The most frequent use: one function knows *how* to go through the data, and the other one knows *what* should happen with each element.

```c file=count-if.c
#include <stdbool.h>
#include <stdio.h>

typedef bool (*Test)(int);

int count_if(const int list[], size_t count, Test test)
{
    int found = 0;

    for (size_t i = 0; i < count; i++) {
        if (test(list[i])) {
            found++;
        }
    }
    return found;
}

bool is_even(int n)
{
    return n % 2 == 0;
}

bool is_frost(int celsius)
{
    return celsius < 0;
}

int main(void)
{
    const int degrees[] = {3, -2, 0, -7, 8, 5};

    printf("even: %d\n", count_if(degrees, 6, is_even));
    printf("frost: %d\n", count_if(degrees, 6, is_frost));
    return 0;
}
```

```output for=count-if.c
even: 3
frost: 2
```

Without a callback, you would write the loop twice, once with `% 2 == 0` and once with `< 0`. If you also wanted to count the numbers above 5, you would write it a third time. Now the loop exists once and for all, and each new test costs only one small function.

You remember the [sorting of texts](06-06-pointers-to-pointers.md) with a `bool by_length` for the order. Here is a better solution, shown with numbers: the caller hands over the *rule*. (`rules` in `main` is an array with the addresses of three functions, so the loop can use one after the other.)

```c file=sort-rule.c
#include <stdbool.h>
#include <stdio.h>

typedef bool (*Before)(int a, int b);

bool smaller(int a, int b)
{
    return a < b;
}

bool larger(int a, int b)
{
    return a > b;
}

bool by_last_digit(int a, int b)
{
    return a % 10 < b % 10;
}

void sort(int list[], size_t count, Before before)
{
    for (size_t i = 0; i < count; i++) {
        size_t first = i;

        for (size_t k = i + 1; k < count; k++) {
            if (before(list[k], list[first])) {
                first = k;
            }
        }

        int kept = list[i];

        list[i] = list[first];
        list[first] = kept;
    }
}

void print_list(const int list[], size_t count)
{
    for (size_t i = 0; i < count; i++) {
        printf("%d ", list[i]);
    }
    printf("\n");
}

int main(void)
{
    int list[] = {31, 4, 15, 92, 65, 38};
    const Before rules[] = {smaller, larger, by_last_digit};

    for (size_t r = 0; r < 3; r++) {
        sort(list, 6, rules[r]);
        print_list(list, 6);
    }
    return 0;
}
```

```output for=sort-rule.c
4 15 31 38 65 92
92 65 38 31 15 4
31 92 4 65 15 38
```

Each rule sorts the list that the rule before has left behind. That is why, in the last line, 65 stands before 15: both end with a 5, and in the line above, 65 came first, too.

`sort` is the selection sort that you know. It does not know in which order it sorts. It only asks: "does this one come before that one?" The library function `qsort` works in the same way. You will meet it in [Part 10](10-06-sorting-and-searching-with-the-library.md).

```flow alt="main calls sort and hands over a rule. To find the element for the next place, sort takes the first remaining one as the best so far, and compares it with each of the others by calling the rule. If the rule says yes, the other one is the best so far. When all are compared, the best one is exchanged into its place. This is repeated for each place, and then sort returns to main."
`main` calls `sort(list, 6, larger)` and hands over the address of `larger` -> `sort` compares an element with the best one so far -> `sort` calls the rule: does `larger(element, best)` say yes?
`sort` calls the rule: does `larger(element, best)` say yes? -yes-> The element is now the best one so far -> Are there more elements?
`sort` calls the rule: does `larger(element, best)` say yes? -no-> Are there more elements?
Are there more elements? -yes-> `sort` compares an element with the best one so far
Are there more elements? -no-> The best one goes to its place. The same again for the next place
```

```quiz
Q: What does `count_if(list, 6, is_even)` hand over as the third argument?
- [x] The address of the function `is_even` :: Yes. `count_if` calls it by itself, once for each element.
- [ ] The result of `is_even` :: For that, there would have to be round brackets with an argument behind it.
- [ ] The text "is_even" :: Names of functions do not exist as texts while the program is running.
why: Without round brackets, a function is not called, and its address is meant.
```

## Tables of functions [Core]

Function pointers are values, so they can lie in an array. This replaces a long `switch`. Here is a calculator, in which each operation is one line in a table:

```c file=table.c input="17 % 5\n"
#include <stdio.h>

typedef int (*Operation)(int, int);

int add(int a, int b) { return a + b; }
int subtract(int a, int b) { return a - b; }
int multiply(int a, int b) { return a * b; }
int divide(int a, int b) { return b != 0 ? a / b : 0; }
int rest(int a, int b) { return b != 0 ? a % b : 0; }

int main(void)
{
    static const char signs[] = "+-*/%";
    static const Operation operations[] = {add, subtract, multiply, divide, rest};
    int a = 0;
    int b = 0;
    char sign = '?';

    printf("> ");
    if (scanf("%d %c %d", &a, &sign, &b) != 3) {
        return 1;
    }

    for (size_t i = 0; signs[i] != '\0'; i++) {
        if (signs[i] == sign) {
            printf("%d\n", operations[i](a, b));
            return 0;
        }
    }
    printf("Unknown sign.\n");
    return 1;
}
```

```output for=table.c
> 17 % 5
2
```

```output for=table.c input="2 ^ 3\n" exit=1
> 2 ^ 3
Unknown sign.
```

The two arrays belong together. The place of the sign in the first one is the place of the function in the second one:

```layers alt="Two arrays, place by place: plus and add at 0, minus and subtract at 1, star and multiply at 2, slash and divide at 3, percent and rest at 4."
`i` | 0 | 1 | 2 | 3 | 4
`signs[i]` | `+` | `-` | `*` | `/` | `%`
`operations[i]` | `add` | `subtract` | `multiply` | `divide` | `rest`
```

For `17 % 5`, the loop finds the `%` at place 4. `operations[i](a, b)`: take the address number `i` from the table, and call what lies there. So `rest(17, 5)` is called. For a new operation, you write one function, and add one sign and one entry. The program itself does not change any more.

With commands such as those of your thermostat, it is the same: a table with the names, and next to it a table with the functions. In Part 8, you will learn how to keep a name and its function together in one variable, so that they cannot get mixed up.

When is a `switch` better? If there are only a few cases, or if each one needs different variables. A table is worth it if there are many cases that all look alike from the outside.

::: in-firmware "Call me when something happens"
A program on a chip cannot stand there and wait until somebody presses a button. So it uses a *driver*, a ready-made part of the program that looks after the button, and says to it: "if the button is pressed, call *this* function." In the source code, it looks like this: `button_on_press(&door_button, open_door);`. Here, `door_button` is a variable that says which button is meant, and `open_door` is a function of your own. The driver stores its address, and calls it when the time has come. It was perhaps written by another company, years before, and it knows nothing about doors.

And the hardware itself does exactly the same with the [table of interrupts](06-07-reading-declarations.md): a row of function addresses, one for each event.
:::

## Mistakes everyone makes [Core]

::: mistake Calling in place of handing over
```c file=call.c should-fail
#include <stdio.h>

int twice(int x)
{
    return 2 * x;
}

int apply(int (*f)(int), int x)
{
    return f(x);
}

int main(void)
{
    printf("%d\n", apply(twice(5), 5));
    return 0;
}
```

```output for=call.c tool=compiler
call.c: In function ‘main’:
call.c:15:26: error: passing argument 1 of ‘apply’ makes pointer from integer without a cast [-Wint-conversion]
   15 |     printf("%d\n", apply(twice(5), 5));
      |                          ^~~~~~~~
      |                          |
      |                          int
call.c:8:17: note: expected ‘int (*)(int)’ but argument is of type ‘int’
    8 | int apply(int (*f)(int), int x)
      |           ~~~~~~^~~~~~~
```

**What you see:** "makes pointer from integer".

**Why:** `twice(5)` is called immediately and gives 10. The 10 is then supposed to be the address of a function.

**Fixed:** `apply(twice, 5)`

**How to avoid it:** with round brackets: "do it now". Without them: "this one here".
:::

::: mistake Calling a pointer that is NULL
```c file=null-call.c broken exit=SIGSEGV
#include <stdio.h>

typedef void (*Handler)(void);

int main(void)
{
    Handler on_alarm = NULL;

    printf("An alarm!\n");
    on_alarm();
    return 0;
}
```

```output for=null-call.c exit=SIGSEGV
An alarm!
```

**What you see:** a crash. In GDB, the first line of `backtrace` is `#0 0x0000000000000000 in ?? ()`. That is typical: the processor has jumped to the address 0, and there is no function. The line below it, `#1 ... in main`, shows you who made the call.

**Why:** nobody has stored the address of a function in `on_alarm`.

**Fixed:** `if (on_alarm != NULL) { on_alarm(); }`

**How to avoid it:** decide whether "nothing" is allowed. If yes, check before each call. If no, write an `assert` where the address is stored.
:::

Some shorter ones:

- **Forgetting the brackets of a call.** Let `is_ready` be a function that hands back a `bool`. `if (is_ready)` does not call it. It asks whether its *address* is something other than `NULL`, and that is always true. Right is `if (is_ready())`. GCC warns.
- **A cast to make the types match.** Calling a function through a pointer of another type is undefined behaviour, even if it "seems to work". If `count_if` wants a function with an `int`, and yours has a `double`, write a small third function that has an `int` and calls yours: `bool test_int(int n) { return test_double(n); }`. Then hand over this one.
- **Forgetting the brackets around the star.** `int *f(int);` declares a function that hands back a pointer to int. A pointer to a function is `int (*f)(int);`.
- **A table with a hole.** In `{[0] = add, [2] = multiply}`, nothing is said about the entry 1. All entries that you leave out are set to zero, and for pointers, that means `NULL`. So check the index *and* the entry: `if (i < 3 && table[i] != NULL)`.

::: wondering
**Is a call through a pointer slower?** A little. The processor has to fetch the address first. And with a normal call of a small function, the compiler often leaves out the call and copies the instructions of the function to this place. Through a pointer, it mostly cannot do that. For nearly all programs, it does not matter. It does matter in a loop that runs many millions of times, for example once for each point of a picture.

**Can I print or compare a function pointer?** Compare with `==`: yes. Print with `%p`: the standard does not guarantee it, because on some machines, addresses of functions are of a different kind.

**Can a function get additional information in the callback?** The function `is_frost` has a fixed limit. If the limit should be variable, one gives the callback type a second parameter for such information, and `count_if` passes it on. [The next chapter](06-09-void-pointers.md) shows how.
:::

::: tip Give the function type a name that describes its task
`Test`, `Before`, `Handler`, `Operation`: with a good name in the `typedef`, `void sort(int list[], size_t count, Before before)` nearly reads like a sentence. And you write the complicated part exactly once.
:::

::: fun-fact A game that plays a different game
In the game *Super Mario World* from 1990, the program often jumps to a piece of code through an address. With certain tricks, the game can be confused so much that it jumps to an address that nobody intended.

There, no code lies, but data: for example, a table with the positions of the objects on the screen. The processor does not know that. It takes these numbers for instructions. And players found out that they can choose them: they put certain objects in certain places, exact to the pixel. In 2015, the player known as SethBling managed by hand, on a real game machine, to make the game jump directly to its end. Later, he went a step further. With hundreds of precisely calculated movements, he wrote a program into the memory of the console, byte by byte, and then let the game jump there. After that, the television showed a small version of *Flappy Bird*, a completely different game.

It is funny, as long as it is a game. But with the same method, a stranger can take over a computer on the internet: they send it data that are really instructions, and make a program there jump to them. Then it is called an attack.
:::

## State machines with functions [Deeper]

You know [state machines](03-04-choosing-with-switch.md) from the traffic light. There is a form in which each state is a *function*. It does its work and hands back the *number* of the next state. With this number, the main loop finds the next function in a table:

```c file=states.c
#include <stdio.h>

typedef enum { GREEN, YELLOW, RED, STATES } State;
typedef State (*StateFunction)(int seconds);

State green(int seconds)
{
    printf("green %d s\n", seconds);
    return YELLOW;
}

State yellow(int seconds)
{
    printf("yellow %d s\n", seconds / 10);
    return RED;
}

State red(int seconds)
{
    printf("red %d s\n", seconds * 2);
    return GREEN;
}

int main(void)
{
    static const StateFunction table[STATES] = {
        [GREEN] = green, [YELLOW] = yellow, [RED] = red
    };
    State now = GREEN;

    for (int i = 0; i < 4; i++) {
        now = table[now](30);
    }
    return 0;
}
```

```output for=states.c
green 30 s
yellow 3 s
red 60 s
green 30 s
```

The main loop has one single line, no matter how many states there are. `table[now](30)` takes the function of the present state from the table and calls it with 30, a basic time in seconds. From it, each state calculates how long it lasts: yellow a tenth of it, and red twice as long. The last constant, `STATES`, is no state. Since the constants are numbered from 0, it has the value 3, the number of states. (`typedef enum { ... } State;` gives a name to the type of the constants. You learn it properly in [Part 8](08-04-enums-and-flags.md).)

## The exact rules [Expert]

- The name of a function turns into its address everywhere, except behind `sizeof` and `&`. If you put a star in front of this address, you get the function again, and that turns into its address at once. So `(*add)(3, 4)` is the same as `add(3, 4)`, and even `(***add)(3, 4)` is correct C, and useless.
- Function pointers and data pointers are different worlds. The conversion of a function pointer to `void *` is not defined in standard C. The rules for Unix systems (POSIX) demand it nevertheless, because programs there can load additional functions while they are running, and get their addresses as a `void *`. With `-Wpedantic`, GCC warns.
- You may cast a function pointer to another function type and back again. The result is the original. You must not *call* it with the wrong type in between.
- For calls through a pointer, the compiler can mostly not check whether the pointer is valid. Modern processors help: they allow a jump through a pointer only to places that are marked as the beginning of a function (Intel calls it CET, and Arm calls it BTI). GCC sets these marks with `-fcf-protection` or `-mbranch-protection`.
- `static` in front of a function and its address do not disturb each other: a function that is only visible in its file can still be called from everywhere through a pointer. This is how libraries hide their insides.

## Exercises [Core]

Save your answers in `my-work/06-08/`, and check them from there with
`python3 ../../tools/try.py 06-08 1`.

::: exercise 1 Predict, then change
What does this program print?

```c file=ex1-start.c
#include <stdio.h>

int plus_one(int x) { return x + 1; }
int twice(int x) { return 2 * x; }

int both(int (*f)(int), int (*g)(int), int x)
{
    return g(f(x));
}

int main(void)
{
    int (*h)(int) = twice;

    printf("%d\n", both(plus_one, twice, 5));
    printf("%d\n", both(h, plus_one, 5));
    h = plus_one;
    printf("%d\n", both(h, h, 5));
    return 0;
}
```

```output for=ex1-start.c predict
12
11
7
```

Save it as `ex1.c`, and change only the line `h = plus_one;`, so that the last number is 20.

::: hint
In `both`, which of the two functions is called first?
:::

::: hint
Which function, applied twice to 5, gives 20?
:::

::: solution
```c file=ex1.c
#include <stdio.h>

int plus_one(int x) { return x + 1; }
int twice(int x) { return 2 * x; }

int both(int (*f)(int), int (*g)(int), int x)
{
    return g(f(x));
}

int main(void)
{
    int (*h)(int) = twice;

    printf("%d\n", both(plus_one, twice, 5));
    printf("%d\n", both(h, plus_one, 5));
    h = twice;
    printf("%d\n", both(h, h, 5));
    return 0;
}
```

```output for=ex1.c
12
11
20
```
:::
:::

::: exercise 2 Complete "change each one"
`change_all` should apply a function to each element of a list and store the result there. Complete it, and write the two functions that are missing: `square` hands back x times x, and `negate` hands back the number with the opposite sign. The second call works on the list that the first one has changed. The program should print `1 4 9 16` and then `-1 -4 -9 -16`. Save it as `ex2.c`.

```c file=ex2-starter.c starter
#include <stdio.h>

typedef int (*Change)(int);

void change_all(int list[], size_t count, Change change)
{
    /* your code */
}

void print_list(const int list[], size_t count)
{
    for (size_t i = 0; i < count; i++) {
        printf("%d ", list[i]);
    }
    printf("\n");
}

int main(void)
{
    int list[] = {1, 2, 3, 4};

    change_all(list, 4, square);
    print_list(list, 4);
    change_all(list, 4, negate);
    print_list(list, 4);
    return 0;
}
```

::: hint
In the loop: `list[i] = ...`. What stands on the right?
:::

::: hint
`list[i] = change(list[i]);`. And `square` and `negate` must have exactly the type that `Change` describes.
:::

::: solution
```c file=ex2.c
#include <stdio.h>

typedef int (*Change)(int);

int square(int x)
{
    return x * x;
}

int negate(int x)
{
    return -x;
}

void change_all(int list[], size_t count, Change change)
{
    for (size_t i = 0; i < count; i++) {
        list[i] = change(list[i]);
    }
}

void print_list(const int list[], size_t count)
{
    for (size_t i = 0; i < count; i++) {
        printf("%d ", list[i]);
    }
    printf("\n");
}

int main(void)
{
    int list[] = {1, 2, 3, 4};

    change_all(list, 4, square);
    print_list(list, 4);
    change_all(list, 4, negate);
    print_list(list, 4);
    return 0;
}
```

```output for=ex2.c
1 4 9 16
-1 -4 -9 -16
```

In many languages, this function is called *map*, and `count_if` and similar ones are called *filter*.
:::
:::

::: exercise 3 Repair the alarm
A device should call a function when a limit is exceeded. It should print:

```
75: ok
95: ALARM at 95
80: ok
```

There are three mistakes. Save the program as `ex3.c`.

```c file=ex3-starter.c starter
#include <stdio.h>

typedef void (*Handler)(int);

static Handler on_alarm = NULL;

void set_handler(Handler handler)
{
    handler = on_alarm;
}

void check(int value)
{
    printf("%d: ", value);
    if (value > 90 && on_alarm == NULL) {
        on_alarm(value);
    } else {
        printf("ok\n");
    }
}

void shout(int value)
{
    printf("ALARM at %d\n", value);
}

int main(void)
{
    set_handler(shout(0));
    check(75);
    check(95);
    check(80);
    return 0;
}
```

::: hint
GCC finds the mistake in `main`. What does the call `shout(0)` hand back?
:::

::: hint
In which direction does the assignment in `set_handler` go? And when may `on_alarm` be called: if it is `NULL`, or if it is not?
:::

::: solution
```c file=ex3.c
#include <stdio.h>

typedef void (*Handler)(int);

static Handler on_alarm = NULL;

void set_handler(Handler handler)
{
    on_alarm = handler;
}

void check(int value)
{
    printf("%d: ", value);
    if (value > 90 && on_alarm != NULL) {
        on_alarm(value);
    } else {
        printf("ok\n");
    }
}

void shout(int value)
{
    printf("ALARM at %d\n", value);
}

int main(void)
{
    set_handler(shout);
    check(75);
    check(95);
    check(80);
    return 0;
}
```

```output for=ex3.c
75: ok
95: ALARM at 95
80: ok
```

One weakness remains: without a handler, a value above 90 would be called "ok". How would you solve that?
:::
:::

::: exercise 4 From an empty file
Write a program `ex4.c` that finds a zero of a function: a place `x` at which it crosses the value 0. The method: you know two places `low` and `high`. At one of them, the function is below 0, and at the other one above. Look in the middle, and keep the half at whose two ends the function still has different signs. Repeat this 50 times.

An example with `x * x - 2` between 0 and 2: at 0, the value is -2, and at 2, it is +2. In the middle, at 1, it is -1. So the zero lies between 1 and 2. In the middle of these, at 1.5, the value is +0.25. So it lies between 1 and 1.5, and so on.

`double find_zero(double (*f)(double), double low, double high)`

Test it with `x * x - 2` between 0 and 2, and with `x * x * x - x - 1` between 1 and 2. Print both with 6 digits after the point:

```
1.414214
1.324718
```

::: hint
The change of sign lies in the left half if `f(low)` and `f(middle)` have different signs. So if their product is below 0.
:::

::: hint
50 halvings are enough for a `double`. A loop with a counter is safer than "until they are equal", as you know from [the chapter on floating point](04-13-how-floating-point-works.md).
:::

::: solution
```c file=ex4.c
#include <assert.h>
#include <stdio.h>

typedef double (*Function)(double);

double find_zero(Function f, double low, double high)
{
    assert(f(low) * f(high) <= 0.0);

    for (int i = 0; i < 50; i++) {
        double middle = (low + high) / 2.0;

        if (f(low) * f(middle) <= 0.0) {
            high = middle;
        } else {
            low = middle;
        }
    }
    return (low + high) / 2.0;
}

double square_minus_two(double x)
{
    return x * x - 2.0;
}

double cubic(double x)
{
    return x * x * x - x - 1.0;
}

int main(void)
{
    printf("%.6f\n", find_zero(square_minus_two, 0.0, 2.0));
    printf("%.6f\n", find_zero(cubic, 1.0, 2.0));
    return 0;
}
```

```output for=ex4.c
1.414214
1.324718
```

`find_zero` works for every function with a change of sign, also for those that somebody will invent only next year.
:::
:::

::: challenge 5 A menu from a table
Build a small command interpreter in which the main program does not know any command. There are two arrays of equal length: one with the names, and one with the functions. Each command is a function without parameters, such as `bool up(void)`, and it hands back `false` if the program should end. The type for the table is `typedef bool (*Command)(void);`.

Build in these commands: `up` adds 1 to a counter, `down` takes 1 away, `show` prints it, `help` prints all names in one line, and `quit` ends. An unknown word gives `Unknown: ` and the word, and then the program goes on. There is no prompt. The counter is a `static` variable at the top of the file.

For the input `up up down show jump help quit`, the output is:

```
1
Unknown: jump
up down show help quit 
```

::: hint
`help` needs the array with the names. So this array has to stand above the functions. The array with the functions has to stand below them.
:::

::: hint
A function `bool run(const char *word)` looks for the word in the table and hands back what the command hands back. The main loop is then: `while (scanf("%15s", word) == 1 && run(word)) { }`.
:::

::: solution
```c file=ex5.c input="up up down show jump help quit\n"
#include <stdbool.h>
#include <stdio.h>

typedef bool (*Command)(void);

static const char *const names[] = {"up", "down", "show", "help", "quit"};
enum { COMMANDS = sizeof names / sizeof names[0] };

static int counter = 0;

static bool up(void)
{
    counter++;
    return true;
}

static bool down(void)
{
    counter--;
    return true;
}

static bool show(void)
{
    printf("%d\n", counter);
    return true;
}

static bool help(void)
{
    for (int i = 0; i < COMMANDS; i++) {
        printf("%s ", names[i]);
    }
    printf("\n");
    return true;
}

static bool quit(void)
{
    return false;
}

static const Command functions[] = {up, down, show, help, quit};

_Static_assert(sizeof functions / sizeof functions[0] == COMMANDS, "one function per name");

static bool same_text(const char *a, const char *b)
{
    while (*a != '\0' && *a == *b) {
        a++;
        b++;
    }
    return *a == *b;
}

static bool run(const char *word)
{
    for (int i = 0; i < COMMANDS; i++) {
        if (same_text(names[i], word)) {
            return functions[i]();
        }
    }
    printf("Unknown: %s\n", word);
    return true;
}

int main(void)
{
    char word[16] = "";

    while (scanf("%15s", word) == 1 && run(word)) {
        /* everything happens in run */
    }
    return 0;
}
```

```output for=ex5.c
up up down show jump help quit
1
Unknown: jump
up down show help quit
```

```output for=ex5.c input="down down show\n"
down down show
-2
```
:::
:::

## Quiz [Core]

```quiz
Q: `int (*f)(int) = twice;` How do you call the function with the value 4?
- [ ] `f = 4` :: This would try to store the number 4 as an address.
- [x] `f(4)` :: Yes. `(*f)(4)` would also be allowed.
- [ ] `twice(f)` :: This hands over an address as a number.
why: A function pointer is called like a function.

Q: What is a callback?
- [x] A function that you hand over, so that it is called by somebody else :: Yes, for example for each element, or if something happens.
- [ ] A function that calls itself :: That is recursion.
- [ ] A function that hands back a pointer :: That is a normal function with a pointer as its result.
why: You give your number, and the other one calls you.

Q: What is the difference between `sort(list, 6, larger)` and `sort(list, 6, larger(1, 2))`?
- [ ] None :: The second one hands over a truth value.
- [ ] The second one is faster :: It is wrong, however fast it may be.
- [x] The first one hands over the function, and the second one only its result :: Yes, and the second one does not even compile.
why: The round brackets mean "carry it out now".

Q: What is an advantage of a table of functions over a long `switch`?
- [ ] The functions run faster :: They are the same functions, and the call is even a tiny bit slower.
- [ ] No functions need to be written :: You need one for each case.
- [x] For a new case, one only adds an entry, and the main program stays the same :: Yes.
why: The knowledge of the cases lies in the data and not in the code.
```

## Summary [Core]

::: summary
- The name of a function without round brackets is its address. It can be stored, handed over and put into arrays.
- `int (*f)(int)` is a pointer to a function. A `typedef` makes it readable.
- A callback is a function that you hand over, so that it is called from there.
- A table of functions replaces a long `switch` with many similar cases.
- Before a call, the pointer must have a valid value. Check for `NULL` if "nothing" is allowed.

| To do this | Write this |
|---|---|
| name the type | `typedef bool (*Test)(int);` |
| store | `Test test = is_even;` |
| call | `test(4)` |
| hand over | `count_if(list, n, is_even)` |
| table | `static const Operation table[] = {add, subtract};` |
:::

`sort` can now sort in every order, but only whole numbers. For texts and for `double`s, you would have to write it again. Is there a pointer that can point to *anything*? There is, and you have already used it in a `printf`.
