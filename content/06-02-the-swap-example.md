# The swap example

Swapping two values sounds like a job for a three-line function. Most people's first attempt compiles without a warning, runs, and changes nothing. In this chapter you will find out why, and repair it with pointers.

::: goals
- Explain why a function cannot swap two plain `int` parameters for its caller
- Write a function that changes its caller's variables through pointers
- Follow a pointer from one function into another, step by step
- Return several results from one function
:::

## A swap that does nothing [Core]

You want to exchange the values of two variables. You cannot write `x = y;` and then `y = x;`, because the first line destroys the old value of `x`. You need a third place to keep it for a moment. It is like exchanging the drinks in two cups: you need an empty third cup.

So here is the first attempt. It has a `printf` inside the function as well, so that you can see what happens there. Predict all three lines of output.

```c file=swap-try.c broken
#include <stdio.h>

void swap(int x, int y)
{
    int temp = x;
    x = y;
    y = temp;
    printf("in swap: x = %d, y = %d\n", x, y);
}

int main(void)
{
    int a = 3;
    int b = 5;

    printf("before:  a = %d, b = %d\n", a, b);
    swap(a, b);
    printf("after:   a = %d, b = %d\n", a, b);
    return 0;
}
```

```output for=swap-try.c predict
before:  a = 3, b = 5
in swap: x = 5, y = 3
after:   a = 3, b = 5
```

Look at the middle line: inside `swap`, the exchange worked. Now look at the last line: in `main`, nothing happened. Both lines are true, because they talk about different variables.

Step through it and watch all five variables. As always, you see the values just *before* the marked line runs. `a` and `b` belong to `main`. The other three belong to `swap`.

```step-through for=swap-try.c vars="main::a, main::b, x, y, temp"
5 | The call has just happened. `x` and `y` started with copies of 3 and 5. | main::a = 3 ; main::b = 5 ; x = 3 ; y = 5 ; temp = ?
6 | The old value of `x` is now safe in `temp`. | main::a = 3 ; main::b = 5 ; x = 3 ; y = 5 ; temp = 3
7 | `x` has changed. Look at `a`: it has not. | main::a = 3 ; main::b = 5 ; x = 5 ; y = 5 ; temp = 3
8 | `x` and `y` are exchanged. `a` and `b` never moved. | main::a = 3 ; main::b = 5 ; x = 5 ; y = 3 ; temp = 3
```

When `swap` ends, `x`, `y` and `temp` end with it. The correct result existed for a moment, in variables that nobody will read again.

```memory-diagram for=swap-try.c title="Two sets of variables"
# Just after the call | 5
[main]
a | 0x7fffffffe568 | 3
b | 0x7fffffffe56c | 5
[swap]
x | 0x7fffffffe53c | 3
y | 0x7fffffffe538 | 5
temp | 0x7fffffffe54c | ?
# At the end of swap | 8
[main]
a | 0x7fffffffe568 | 3
b | 0x7fffffffe56c | 5
[swap]
x | 0x7fffffffe53c | 5
y | 0x7fffffffe538 | 3
temp | 0x7fffffffe54c | 3
```

Compare the addresses in the diagram. `a` and `x` hold the same value after the call, but their addresses are different, so they are two separate places in memory. This is **pass by value**, the rule from [Prototypes and copies](04-02-prototypes-and-copies.md).

```quiz
Q: Would the first attempt work if the parameters were called `a` and `b`, as in `main`?
- [ ] Yes, because then they are the same variables :: The same name in two functions still means two variables.
- [x] No, they would still be copies :: Right. The name does not connect them.
- [ ] No, because the compiler does not allow the same name twice :: It does. Each function has its own names.
why: A parameter is always a new variable. Its name has no effect on what the caller has.
```

## Send addresses instead [Core]

The function needs to reach the variables in `main`. What tells you where a variable is? Its address. So let `main` pass the addresses, and let `swap` follow them.

```c file=swap.c
#include <stdio.h>

void swap(int *x, int *y)
{
    int temp = *x;
    *x = *y;
    *y = temp;
}

int main(void)
{
    int a = 3;
    int b = 5;

    swap(&a, &b);
    printf("a = %d, b = %d\n", a, b);
    return 0;
}
```

```output for=swap.c
a = 5, b = 3
```

Three things changed, and they belong together:

1. **The parameters.** `int *x` says that `x` is a pointer to an `int`. It holds an address.
2. **The call.** `swap(&a, &b)` passes the address of `a` and the address of `b`.
3. **The body.** `*x` means "the variable that `x` points to". During this call, that is `a`.

Now read the body again with that in mind. You can replace `*x` by `a` and `*y` by `b`:

| The code | What it does in this call |
|---|---|
| `int temp = *x;` | copy the value of `a` into `temp` |
| `*x = *y;` | copy the value of `b` into `a` |
| `*y = temp;` | copy the saved value into `b` |

::: mental-model A slip of paper with a locker number
A variable is a locker with a number on the door: its address. A pointer is a slip of paper with a locker number written on it.

The first attempt gave `swap` a photocopy of what was *inside* each locker. Changing a photocopy does nothing to the locker. The second attempt gives `swap` the locker *numbers*, so it can walk to the lockers and change what is in them.

**Where this breaks down:** you carry the slip of paper in your hand. A pointer lies in a locker itself, because it is a variable too, with an address of its own.
:::

## Watch the pointers work [Core]

Here is the memory during the call. An arrow shows where a pointer points. The addresses are from a real run. They will be different on your computer, but the arrows will not.

```memory-diagram for=swap.c title="Memory while swap runs"
# Just after the call | 5
[main]
a | 0x7fffffffe560 | 3
b | 0x7fffffffe564 | 5
[swap]
x | 0x7fffffffe538 | 0x7fffffffe560 -> a
y | 0x7fffffffe530 | 0x7fffffffe564 -> b
temp | 0x7fffffffe54c | ?
# After int temp = *x; | 6
[main]
a | 0x7fffffffe560 | 3
b | 0x7fffffffe564 | 5
[swap]
x | 0x7fffffffe538 | 0x7fffffffe560 -> a
y | 0x7fffffffe530 | 0x7fffffffe564 -> b
temp | 0x7fffffffe54c | 3
# After *x = *y; | 7
[main]
a | 0x7fffffffe560 | 5
b | 0x7fffffffe564 | 5
[swap]
x | 0x7fffffffe538 | 0x7fffffffe560 -> a
y | 0x7fffffffe530 | 0x7fffffffe564 -> b
temp | 0x7fffffffe54c | 3
# After *y = temp; | 8
[main]
a | 0x7fffffffe560 | 5
b | 0x7fffffffe564 | 3
[swap]
x | 0x7fffffffe538 | 0x7fffffffe560 -> a
y | 0x7fffffffe530 | 0x7fffffffe564 -> b
temp | 0x7fffffffe54c | 3
```

Check two things as you move through the stages. The value stored in `x` is the address of `a`, digit for digit. And the arrows never move: `x` points to `a` from start to finish. What changes is the value at the *end* of the arrow.

The next view shows the same run, line by line, with `*x` and `*y` beside `a` and `b`.

```step-through for=swap.c vars="main::a, main::b, *x, *y, temp"
5 | `*x` shows the same value as `a`, and `*y` the same as `b`. They are the same places. | main::a = 3 ; main::b = 5 ; *x = 3 ; *y = 5 ; temp = ?
6 | The 3 is safe in `temp`. | main::a = 3 ; main::b = 5 ; *x = 3 ; *y = 5 ; temp = 3
7 | `*x = *y` wrote a 5 through the pointer. `a` changed at the same moment. | main::a = 5 ; main::b = 5 ; *x = 5 ; *y = 5 ; temp = 3
8 | `*y = temp` wrote the saved 3 into `b`. The swap is complete. | main::a = 5 ; main::b = 3 ; *x = 5 ; *y = 3 ; temp = 3
```

`*x` and `a` always change together, because they are two ways to say the same place in memory.

::: wondering
**So does C still copy the arguments?** Yes, always. `x` is a copy of the address `&a`. But a copy of an address leads to the same place as the original, just as a photocopied slip leads to the same locker.

**The star is in the parameter `int *x` and in the line `*x = *y`. Is it the same star?** It is the same symbol with two jobs. In a declaration, `int *x` says what `x` *is*: a pointer to an `int`. In a statement, `*x` *uses* the pointer: go to the place it points to.
:::

```quiz
Q: In `swap(int *x, int *y)`, what does the statement `*x = 10;` change?
- [ ] The pointer `x`, which now holds 10 :: That would be `x = 10;`, without the star. The compiler would object.
- [x] The variable that `x` points to :: Yes. The pointer still points to the same place, and the value there is now 10.
- [ ] A copy that disappears when `swap` ends :: The pointer is a copy, but the place it leads to is the caller's own variable.
why: A star in front of a pointer, in a statement, means the place it points to.
```

## You have used this before [Core]

You have been passing addresses to a function [since Part 3](03-03-reading-input-with-scanf.md):

```c
scanf("%d", &n)
```

Now you know what the `&` is for there. `scanf` has to put a number into *your* variable. A copy of `n` would be useless to it, so it needs to know where `n` is.

`printf("%d", n)` has no `&`, because printing only needs the value. That gives you a rule for your own functions:

- The function only **reads** a value: pass the value.
- The function must **change** the caller's variable: pass its address.

Arrays need no `&`. When you pass an array, C already passes the address of its first element, as you saw in [Arrays and functions](05-03-arrays-and-functions.md). That is why a function can change your array.

## Return several results [Core]

`return` gives back one value. Sometimes you need more. Dividing 17 by 5, for example, gives 3, and a remainder of 2. (The result of a division is called the *quotient*.)

Pointers solve this as well. The caller makes the variables and passes their addresses, and the function fills them in. A parameter used like this is called an **out parameter**, because the result comes *out* of the function through it.

```c file=divide.c
#include <stdbool.h>
#include <stdio.h>

bool divide(int number, int by, int *quotient, int *remainder)
{
    if (by == 0) {
        return false;
    }
    *quotient = number / by;
    *remainder = number % by;
    return true;
}

int main(void)
{
    int q = 0;
    int r = 0;

    if (divide(17, 5, &q, &r)) {
        printf("17 / 5 is %d, remainder %d\n", q, r);
    }
    if (!divide(17, 0, &q, &r)) {
        printf("17 / 0 is not possible\n");
    }
    return 0;
}
```

```output for=divide.c
17 / 5 is 3, remainder 2
17 / 0 is not possible
```

Notice how the jobs are divided. `number` and `by` go in, so they are plain values. `quotient` and `remainder` come out, so they are pointers. The `return` value is left free to answer another question: did it work?

When `divide` returns `false`, it has not written to `q` or `r`. They still hold 3 and 2 from the first call. So check the return value first, and use the results only if it is `true`.

### Passing a pointer on

Sometimes a function that received a pointer calls another function that needs one. Then there is no `&`, because the pointer already holds the address:

```c file=pass-on.c
#include <stdio.h>

void add_one(int *p)
{
    *p = *p + 1;
}

void add_two(int *q)
{
    add_one(q);
    add_one(q);
}

int main(void)
{
    int n = 5;

    add_two(&n);
    printf("%d\n", n);
    return 0;
}
```

```output for=pass-on.c
7
```

In `main`, `n` is an `int`, so the call needs `&n`. In `add_two`, `q` already is the address of `n`, so the call is `add_one(q)`. Writing `&q` there would pass the address of the pointer itself, and not that of `n`. GCC reports it, because the type does not fit.

### The pattern in real code

You will see out parameters everywhere in C. `scanf` works the same way: the values that it reads go through the pointers, and the return value tells you how many values it managed to read.

::: in-firmware Two answers from a sensor
A sensor is a part that measures something, for example the temperature. The function that asks it often looks like `bool read_temperature(int *result)`. A sensor can be unplugged or too slow to answer, so the function has to report two things: whether the reading worked, and what it was. The caller checks the first before it trusts the second.
:::

```flow alt="Does the function have to change a variable of the caller? If it only reads it, hand over the value, f(n). If it changes it: do you already have a pointer to it? If no, hand over its address, f(&n). If yes, hand over the pointer as it is, f(p)."
Does the function have to change a variable of the caller? -no, it only reads it-> Hand over the value: `f(n)`
Does the function have to change a variable of the caller? -yes-> Do you already have a pointer to it? -no-> Hand over its address: `f(&n)`
Do you already have a pointer to it? -yes-> Hand over the pointer as it is: `f(p)`
```

## Mistakes everyone makes [Core]

::: mistake Forgetting the & in the call
```c file=no-ampersand.c should-fail
#include <stdio.h>

void swap(int *x, int *y)
{
    int temp = *x;
    *x = *y;
    *y = temp;
}

int main(void)
{
    int a = 3;
    int b = 5;

    swap(a, b);
    printf("a = %d, b = %d\n", a, b);
    return 0;
}
```

```output for=no-ampersand.c tool=compiler lines=1-6
no-ampersand.c: In function ‘main’:
no-ampersand.c:15:10: error: passing argument 1 of ‘swap’ makes pointer from integer without a cast [-Wint-conversion]
   15 |     swap(a, b);
      |          ^
      |          |
      |          int
[...]
```

**Why:** `swap` wants an address, and it was given the number 3. The message calls this "makes pointer from integer". (Do not try to silence it with a cast. The 3 would still not be an address.) Older GCC versions, before GCC 14, only warn here. The program would then treat 3 as an address, which is undefined behaviour and usually ends in a crash.

**Fixed:**

```c
    swap(&a, &b);
```

**How to avoid it:** when a parameter has a star, the call needs an address. For a plain variable, that means `&`. If you already have a pointer, pass it as it is.
:::

::: mistake Swapping the pointers themselves
```c file=swap-slips.c broken
#include <stdio.h>

void swap(int *x, int *y)
{
    int *temp = x;
    x = y;
    y = temp;
}

int main(void)
{
    int a = 3;
    int b = 5;

    swap(&a, &b);
    printf("a = %d, b = %d\n", a, b);
    return 0;
}
```

It compiles without a warning, and nothing is swapped:

```output for=swap-slips.c
a = 3, b = 5
```

**Why:** look at `int *temp = x;`. This star belongs to the declaration. It says that `temp` is a pointer, and it does not follow `x`. The next two lines have no star at all. So all three lines only move addresses around, and no line goes to the place an address leads to. At the end, `x` points to `b` and `y` points to `a`. But `x` and `y` are copies that belong to `swap`. In the picture of the lockers, you exchanged your two slips of paper and never opened a locker.

**Fixed:**

```c
    int temp = *x;
    *x = *y;
    *y = temp;
```

**How to avoid it:** ask what you want to change. To change the value at the end of the arrow, you need the star. Here `temp` should hold an `int`. So if you see `int *temp` in a swap, something is wrong.
:::

::: mistake A pointer that points nowhere
```c file=wild-temp.c broken
#include <stdio.h>

void swap(int *x, int *y)
{
    int *temp;
    *temp = *x;
    *x = *y;
    *y = *temp;
}

int main(void)
{
    int a = 3;
    int b = 5;

    swap(&a, &b);
    printf("a = %d, b = %d\n", a, b);
    return 0;
}
```

This one the compiler can see:

```output for=wild-temp.c tool=compiler lines=1-4
wild-temp.c: In function ‘swap’:
wild-temp.c:6:11: warning: ‘temp’ is used uninitialized [-Wuninitialized]
    6 |     *temp = *x;
      |     ~~~~~~^~~~
[...]
```

**Why:** `temp` is a pointer that was never given an address. `*temp = *x` writes a number to an unknown place. This is undefined behaviour: it may crash, it may damage other data, and it may even seem to work.

**Fixed:** a plain `int` is all you need to keep an `int`: `int temp = *x;`

**How to avoid it:** never write through a pointer before you have made it point to something.
:::

One more broken version. After it, both variables have the same value, so one of the two numbers got lost. In which line does it get lost?

```c file=lost.c broken hidden
#include <stdio.h>

void swap(int *x, int *y)
{
    *x = *y;
    *y = *x;
}

int main(void)
{
    int a = 3;
    int b = 5;

    swap(&a, &b);
    printf("a = %d, b = %d\n", a, b);
    return 0;
}
```

```find-bug for=lost.c line=5
line 5: Right. This line overwrites the 3, and nobody kept a copy of it. That is why you need `temp`.
line 6: This line does what it says, but it is too late. `*x` is already 5, so 5 is copied back to where it came from.
line 14: The call is fine. It passes both addresses.
```

Instead of `a = 5, b = 3`, it prints this:

```output for=lost.c
a = 5, b = 5
```

Some shorter ones:

- **`swap(&a, &7)`.** A constant has no address. There must be a variable for the function to write to.
- **Using an out parameter before checking the result.** If the function says `false`, the variables contain whatever was there before.
- **`*p++` in place of `*p += 1`.** You want to make the value 1 larger. But `++` is stronger than the star, so it changes the *pointer* `p` and not the value. Afterwards, `p` contains another address, and nothing has changed in the caller. (What it means to add 1 to an address is the topic of [the next chapter](06-03-pointer-arithmetic.md).)
- **Pointers for everything.** If a function has only one result, `return` it. A call such as `n = twice(n);`, with a function `int twice(int n)`, shows the reader at once what changes.

::: tip Make the results easy to spot
Many programmers put the out parameters at the end of the list and give them names that say what they are for, such as `result` or `length_out`. Then a reader of the prototype sees at once what goes in and what comes out. In a call, watch out for a `&`: such a variable will probably be different afterwards. (Arrays, and pointers that are handed on, can be changed without a `&`. There, look for a missing `const` in the prototype.)
:::

::: fun-fact The instruction that does nothing
Swapping is so common that the processors in most PCs have an instruction for it, `xchg`. It exchanges two registers, the small storage places in the processor itself, at one stroke, without a third place. And there is an instruction that does nothing at all, `nop`. What is it good for? A processor runs a piece of code faster if it begins at certain addresses. So the compiler fills the space in front of it with instructions that do no harm.

Each instruction has a number. For `nop`, it is 90 in hex. And what does 90 mean, if you look into the list of all instructions of the older, 32-bit processors? "Exchange register A with register A." So the instruction for "do nothing" is really a swap that changes nothing, like our first attempt. But this time it is on purpose.
:::

## When both pointers are the same [Deeper]

What does `swap(&a, &a)` do? Both pointers lead to one variable. `temp` keeps its value, the second line copies the variable to itself, and the third puts the saved value back. Nothing is lost, so our `swap` is safe.

You may meet a "clever" version that needs no `temp`. You saw it in [Bitwise basics](04-12-bitwise-basics.md). It uses the exclusive-or operator, `^`:

```c file=xor-swap.c broken
#include <stdio.h>

void swap(int *x, int *y)
{
    *x = *x ^ *y;
    *y = *x ^ *y;
    *x = *x ^ *y;
}

int main(void)
{
    int a = 3;
    int b = 5;

    swap(&a, &b);
    printf("a = %d, b = %d\n", a, b);
    swap(&a, &a);
    printf("a = %d\n", a);
    return 0;
}
```

```output for=xor-swap.c
a = 5, b = 3
a = 0
```

It works for two different variables. With the same variable twice, the first line computes `a ^ a`, which is 0. Now `*x` and `*y` are both 0, because they are the same variable, and the other two lines can only compute `0 ^ 0`. The old value is gone. This really happens. Think of [selection sort](05-03-arrays-and-functions.md): if the smallest element is already in its place, the program swaps it with itself. Use `temp`. It is easier to read, and there is no reason to expect the trick to be faster on a modern compiler.

## Guarding against NULL [Deeper]

`swap` trusts its caller. If someone passes `NULL`, the function follows a pointer that leads nowhere, which is undefined behaviour. An `assert` turns that into a clear message while you are still testing:

```c
#include <assert.h>
#include <stdio.h>     /* for NULL */

void swap(int *x, int *y)
{
    assert(x != NULL && y != NULL);
    int temp = *x;
    *x = *y;
    *y = temp;
}
```

There is a second possibility. Suppose that somebody needs only the quotient and calls `divide(17, 5, &q, NULL)`. You can allow that: `NULL` then means "I do not need this result". For this, the function must check before it writes: `if (remainder != NULL) { *remainder = number % by; }`.

So decide for each function: is `NULL` forbidden (`assert`), or does it mean "not needed" (`if`)? And write it into a comment above the function.

## C only copies [Expert]

Some languages have **pass by reference**, where a parameter really is the caller's variable under a second name. C++ has it, for example. C does not. People often call `swap(&a, &b)` "pass by reference", but the exact description is that C passes a pointer by value.

Arrays look like an exception, because a function can change the elements of an array it receives. They follow the same rule: what is passed is a copy of the address of the first element, as you saw in Part 5.

## Exercises [Core]

Save your answers in `my-work/06-02/`, and check them from there with `python3 ../../tools/try.py 06-02 1`.

::: exercise 1 Predict, then change
Predict the output of this program.

```c file=ex1-start.c
#include <stdio.h>

void add_ten(int *p)
{
    *p = *p + 10;
}

int main(void)
{
    int n = 1;

    add_ten(&n);
    add_ten(&n);
    printf("%d\n", n);
    return 0;
}
```

```output for=ex1-start.c predict
21
```

Save it as `ex1.c`, and change `add_ten` into `add`, a function that adds any number. `add(&n, 5);` should add 5 to `n`. Start `n` at 1, add 5, then add 100, and print the result.

::: hint
The amount to add is only read by the function. Does it need to be a pointer?
:::

::: solution
```c file=ex1.c
#include <stdio.h>

void add(int *p, int amount)
{
    *p = *p + amount;
}

int main(void)
{
    int n = 1;

    add(&n, 5);
    add(&n, 100);
    printf("%d\n", n);
    return 0;
}
```

```output for=ex1.c
106
```

`amount` is a plain `int`, because `add` only reads it. `p` is a pointer, because `add` has to change the caller's variable.
:::
:::

::: exercise 2 Complete the function
`order` should put two numbers in order, so that the smaller one ends up in the first variable. If they are already in order, it should do nothing. Save this as `ex2.c`, and complete the function.

```c file=ex2-starter.c starter
#include <stdio.h>

void order(int *small, int *large)
{
    if (*small > *large) {
        /* your code here */
    }
}

int main(void)
{
    int a = 9;
    int b = 4;
    int c = 1;
    int d = 2;

    order(&a, &b);
    order(&c, &d);
    printf("%d %d\n", a, b);
    printf("%d %d\n", c, d);
    return 0;
}
```

::: hint
The `if` has already found out that the numbers are in the wrong order. What do you do with two values that should change places?
:::

::: hint
You need the three lines from the body of `swap`, with the names `small` and `large`.
:::

::: solution
```c file=ex2.c
#include <stdio.h>

void order(int *small, int *large)
{
    if (*small > *large) {
        int temp = *small;
        *small = *large;
        *large = temp;
    }
}

int main(void)
{
    int a = 9;
    int b = 4;
    int c = 1;
    int d = 2;

    order(&a, &b);
    order(&c, &d);
    printf("%d %d\n", a, b);
    printf("%d %d\n", c, d);
    return 0;
}
```

```output for=ex2.c
4 9
1 2
```

You could also call `swap(small, large);` here, if the file contains `swap`. There is no `&` in that call, because `small` and `large` already are addresses.
:::
:::

::: exercise 3 Repair the program
`min_max` should find the smaller and the larger of two numbers, but this program prints `0 0` instead of `3 8`. The compiler gives a clue: it warns that the parameters `min` and `max` are "set but not used". Save it as `ex3.c`.

```c file=ex3-starter.c starter
#include <stdio.h>

void min_max(int a, int b, int *min, int *max)
{
    if (a < b) {
        min = &a;
        max = &b;
    } else {
        min = &b;
        max = &a;
    }
}

int main(void)
{
    int low = 0;
    int high = 0;

    min_max(8, 3, &low, &high);
    printf("%d %d\n", low, high);
    return 0;
}
```

::: hint
What does `min = &a;` change: the pointer, or the variable at the end of the arrow?
:::

::: hint
You want to put a number into the place that `min` points to. You need a star on the left, and a plain value on the right.
:::

::: solution
```c file=ex3.c
#include <stdio.h>

void min_max(int a, int b, int *min, int *max)
{
    if (a < b) {
        *min = a;
        *max = b;
    } else {
        *min = b;
        *max = a;
    }
}

int main(void)
{
    int low = 0;
    int high = 0;

    min_max(8, 3, &low, &high);
    printf("%d %d\n", low, high);
    return 0;
}
```

```output for=ex3.c
3 8
```

The broken version made `min` and `max` point somewhere else. They are copies that belong to `min_max`, so `low` and `high` never heard about it.
:::
:::

::: exercise 4 From an empty file
In a new file `ex4.c`, write a function `split_time` that turns a number of seconds into hours, minutes and seconds. In `main`, use it to split 3725 seconds and print the result in exactly this form:

`1 h 2 min 5 s`

::: hint
One value goes in and three come out. Which parameters are pointers?
:::

::: hint
An hour has 3600 seconds, so `total / 3600` gives the hours and `total % 3600` gives what is left. Do the same again with 60.
:::

::: solution
```c file=ex4.c
#include <stdio.h>

void split_time(int total, int *hours, int *minutes, int *seconds)
{
    *hours = total / 3600;
    *minutes = total % 3600 / 60;
    *seconds = total % 60;
}

int main(void)
{
    int h = 0;
    int m = 0;
    int s = 0;

    split_time(3725, &h, &m, &s);
    printf("%d h %d min %d s\n", h, m, s);
    return 0;
}
```

```output for=ex4.c
1 h 2 min 5 s
```
:::
:::

::: challenge 5 Fractions
Nobody writes 18/24. One writes 3/4. Write a function `bool reduce(int *top, int *bottom)` that reduces a fraction as far as possible, *in the variables of its caller*. If the lower number is 0, it hands back `false` and changes nothing. A negative sign should always stand at the top at the end: 3/-4 becomes -3/4.

For this, you need the greatest number that divides both. You know the method from [the chapter on `while`](03-05-repeating-with-while.md). Euclid found it more than 2000 years ago: as long as the second number is not 0, replace the pair (a, b) by (b, a % b). (Work out `a % b` first and keep it in a third variable. Otherwise, one of the two values is lost, as in a swap.) At the end, the result is in a. Write a function `int gcd(int a, int b)` for it.

`main` reads two numbers, calls `reduce`, and prints the reduced fraction. If the input does not consist of two numbers, or if `reduce` hands back `false`, it prints `Not a fraction.` and returns 1. Save it as `ex5.c`:

```
Fraction: 18 24
3/4
```

::: hint
Trace `gcd(18, 24)` on paper: (18, 24), (24, 18), (18, 6), (6, 0). What happens in the first step if the smaller number comes first?
:::

::: hint
In `reduce`, first check, then calculate the divisor, and then write through the pointers: `*top /= divisor;`. In C, a remainder of a negative number can be negative, and so the result of `gcd` can be negative, too. Let `gcd` hand back the value without its sign: `a < 0 ? -a : a`. And if the lower number is negative, use `-divisor`. Then the lower number becomes positive, and the sign moves to the top by itself.
:::

::: solution
```c file=ex5.c input="18 24\n"
#include <assert.h>
#include <stdbool.h>
#include <stdio.h>

int gcd(int a, int b)
{
    while (b != 0) {
        int rest = a % b;

        a = b;
        b = rest;
    }
    return a < 0 ? -a : a;
}

/* Changes the caller's fraction. Hands back false if bottom is 0. */
bool reduce(int *top, int *bottom)
{
    if (*bottom == 0) {
        return false;
    }

    int divisor = gcd(*top, *bottom);

    if (*bottom < 0) {
        divisor = -divisor;
    }
    *top /= divisor;
    *bottom /= divisor;
    return true;
}

void test_reduce(void)
{
    int top = 3;
    int bottom = -4;
    bool ok = reduce(&top, &bottom);

    assert(ok && top == -3 && bottom == 4);

    top = 0;
    bottom = 5;
    ok = reduce(&top, &bottom);
    assert(ok && top == 0 && bottom == 1);

    top = 7;
    bottom = 0;
    ok = reduce(&top, &bottom);
    assert(!ok && top == 7 && bottom == 0);
}

int main(void)
{
    int top = 0;
    int bottom = 0;

    test_reduce();

    printf("Fraction: ");
    if (scanf("%d %d", &top, &bottom) != 2 || !reduce(&top, &bottom)) {
        printf("Not a fraction.\n");
        return 1;
    }
    printf("%d/%d\n", top, bottom);
    return 0;
}
```

```output for=ex5.c
Fraction: 18 24
3/4
```

```output for=ex5.c input="-100 -250\n"
Fraction: -100 -250
2/5
```

```output for=ex5.c input="5 0\n" exit=1
Fraction: 5 0
Not a fraction.
```

In `scanf`, `&top` stands for "put it here", and in `reduce`, it stands for "change it here". It is the same tool.
:::
:::

## Quiz [Core]

```quiz
Q: Why does `void swap(int x, int y)` have no effect on the caller?
- [ ] Because `temp` disappears when the function ends :: It does disappear, but it has done its job by then.
- [ ] Because the function has no `return` :: Our working `swap` has no `return` either.
- [x] Because `x` and `y` are copies of the caller's values :: Yes. The copies are exchanged, and then they are gone.
why: C passes arguments by value, so a function gets copies.

Q: `low` is an `int`, and a function is declared as `void reset(int *p)`. Which call is correct?
- [x] `reset(&low);` :: Right. `&low` is the address of `low`.
- [ ] `reset(low);` :: This passes the value of `low`, but the function needs an address.
- [ ] `reset(*low);` :: `low` is not a pointer, so there is nothing for the star to follow.
why: The parameter is a pointer to `int`, so the call must supply the address of an `int`.

Q: Inside `void f(int *p)`, what does the caller notice after `p = NULL;`?
- [x] Nothing :: Right. `p` is a copy of an address, and only the copy changed.
- [ ] Its variable becomes 0 :: That would take `*p = 0;`.
- [ ] Its variable is deleted :: A pointer cannot delete a variable. It only says where one is.
why: Changing the pointer changes the function's own slip of paper. Changing `*p` changes what is in the locker.

Q: A function should report a temperature and also whether the reading worked. Which declaration fits best?
- [ ] `bool read(int result);` :: `result` is a copy here, so the temperature could never get out.
- [ ] `void read(int result, bool worked);` :: Both parameters are copies, so nothing gets out.
- [x] `bool read(int *result);` :: Yes. The answer to "did it work?" is returned, and the temperature goes through the pointer.
why: One result can be returned. Any further result needs a pointer to a variable of the caller.
```

## Summary [Core]

::: summary
- C copies every argument. A function that receives plain values cannot change the caller's variables.
- Pass an address, and the function can follow it to the caller's variable.
- `*x = 5;` changes the variable that `x` points to. `x = y;` only changes the pointer, which is the function's own copy.
- Out parameters let a function give back several results. Keep `return` free to say whether it worked.

| To do this | Write this |
|---|---|
| let a function change an `int` | parameter `int *p` |
| call it for the variable `n` | `f(&n)` |
| call it when you already have a pointer `q` | `f(q)` |
| read the caller's variable | `*p` |
| change the caller's variable | `*p = 5;` |
| swap two values | `int temp = *x; *x = *y; *y = temp;` |
:::

A pointer can do one more thing that a slip of paper cannot: you can calculate with it. `p + 1` is the next element of an array. How that works, and where it ends, is the topic of the next chapter.
