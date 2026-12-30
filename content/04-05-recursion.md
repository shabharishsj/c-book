# Recursion

In 1883, a new toy appeared in French shops: three pegs, and on one of them eight wooden discs, the largest at the bottom and the smallest at the top. Move the whole tower to another peg. You may move only one disc at a time, and you may never put a larger disc on a smaller one.

With the toy came a story. In a temple, there is the same puzzle with 64 golden discs. Priests move them day and night, and when they have finished, the world will end.

Try to describe how to move *eight* discs. It is quite hard to do it step by step. But there is a description in three lines, and it works for any number of discs. It has only one strange property: it uses itself. At the end of this chapter, you will turn it into a function, and you will know how much time the world has left.

::: goals
- Read and write a function that calls itself
- Find the two parts that every such function needs
- Picture what happens in memory during the calls
- Decide whether a loop would be better
:::

## A function that calls itself [Core]

How much is 4 + 3 + 2 + 1? You could use a loop. But you can also say it like this:

> The sum up to 4 is 4 plus the sum up to 3.

And the sum up to 3? That is 3 plus the sum up to 2. Each time, the problem is the same, only smaller. In C, you can write this down directly:

```c file=sum.c
#include <stdio.h>

int sum_up_to(int n)
{
    if (n == 0) {
        return 0;
    }
    return n + sum_up_to(n - 1);
}

int main(void)
{
    printf("%d\n", sum_up_to(4));
    return 0;
}
```

```output for=sum.c
10
```

In line 8, the function calls itself. This is called **recursion**. Such a call works like any other. The arguments are worked out, and the function begins with new variables. At the end, it hands back a value.

Every recursive function needs two parts:

| Part | In the example | Why |
|---|---|---|
| the **base case**: a case so simple that no further call is needed | `n == 0` gives 0 | otherwise it would never end |
| the **recursive case**: the same problem, but *smaller* | `n + sum_up_to(n - 1)` | so that the base case is reached at some point |

The second part follows a rule that you know from [the last chapter of Part 3](03-08-loops-you-can-trust.md): something has to get smaller, and it cannot do so for ever.

::: mental-model Asking down the line
You stand in a long queue in the dark and want to know your position. You cannot see the front. So you ask the person in front of you: "What is your number?" They do not know either, so they ask the next one. This goes on until the first person says: "I am number 1." Then the answer comes back, and each one adds 1 to it.

Nobody had to know the whole queue. Everybody only asked one question, and added 1.

**Where this breaks down:** in a queue, there are many people. In a program, it is always the same function. But each call has its own variables, as if it were a person of its own.
:::

## What happens during the calls [Core]

Let us follow the program. While a call waits for the result of the next one, it is not finished. Its variable `n` stays alive:

```step-through for=sum.c vars="n"
5 | The first call. | n = 4
8 | It needs the sum up to 3. So it calls the function, and waits. | n = 4
5 | The second call, with an `n` of its own. | n = 3
8 | It needs the sum up to 2, and waits. | n = 3
5 | The third call. | n = 2
8 | It waits. | n = 2
5 | The fourth call. | n = 1
8 | It waits. | n = 1
5 | The fifth call. Now the condition is true. | n = 0
6 | The base case hands back 0. From here on, the waiting calls go on, one after the other. | n = 0
```

At this moment, five calls of the function exist at the same time, each with its own `n`: 4, 3, 2, 1 and 0. They lie on top of each other, like a stack of plates:

```memory-map top="the newest call, on top" bottom="the first function, at the bottom" alt="The call stack at its highest point: main at the bottom, and above it the calls with n equal to 4, 3, 2, 1 and 0. The one at the top is running and hands back 0. All others wait. On the way back, the results are 1, 3, 6 and 10."
stack | sum_up_to | is running | n = 0 | hands back 0
stack | sum_up_to | waits | n = 1 | then hands back 1 + 0 = 1
stack | sum_up_to | waits | n = 2 | then hands back 2 + 1 = 3
stack | sum_up_to | waits | n = 3 | then hands back 3 + 3 = 6
stack | sum_up_to | waits | n = 4 | then hands back 4 + 6 = 10
stack | main | waits for the final result | | prints 10
```

This pile is called the **call stack**. Each call puts a new layer on top. When it returns, its layer is removed, and the one below goes on. So the results come back in the opposite order: 0, then 1, 3, 6 and 10.

The call stack exists in every program, also without recursion. When `main` calls `printf`, there are two layers. With recursion, you just notice it more. You will see it up close in [Part 7](07-05-the-stack-up-close.md).

To understand a recursive function, you do *not* have to follow all calls in your head. Two questions are enough:

1. Is the base case right?
2. If the call with the smaller value gives the right result, is my result right as well?

If both answers are yes, the function is right for 0, so also for 1, so also for 2, and for every larger value. (For -1, it is not: from there, the base case is never reached.) That is the same thinking as with the [invariant](03-08-loops-you-can-trust.md): it is right at the start, and each step keeps it right.

```quiz
Q: `int f(int n) { if (n <= 1) { return 1; } return n * f(n - 1); }` What is `f(4)`?
- [ ] 10 :: That would be the sum, 4 + 3 + 2 + 1. Here the values are multiplied.
- [ ] 4 :: The result of the inner call is multiplied by `n`, too.
- [x] 24 :: Yes. 4 * 3 * 2 * 1.
why: f(1) is 1, f(2) is 2, f(3) is 6 and f(4) is 24.
```

## Before or after the call? [Core]

What do these two functions print?

```c file=order.c
#include <stdio.h>

void down(int n)
{
    if (n == 0) {
        return;
    }
    printf("%d ", n);
    down(n - 1);
}

void up(int n)
{
    if (n == 0) {
        return;
    }
    up(n - 1);
    printf("%d ", n);
}

int main(void)
{
    down(5);
    printf("\n");
    up(5);
    printf("\n");
    return 0;
}
```

```output for=order.c predict
5 4 3 2 1
1 2 3 4 5
```

They differ only in the order of two lines. In `down`, each call first prints and then goes on. In `up`, it first lets the smaller problem be solved *completely*, and prints on the way back. So what stands after the call comes out in the opposite order.

For `up(2)`, this is the order:

```flow alt="up(2) begins and calls up(1). up(1) begins and calls up(0). up(0) hands back at once. up(1) goes on and prints 1. up(2) goes on and prints 2."
`up(2)` begins, and first calls `up(1)` -> `up(1)` begins, and first calls `up(0)` -> `up(0)`: base case, back at once -> `up(1)` goes on: prints 1 -> `up(2)` goes on: prints 2
```

This is useful. Do you remember how to find the bits of a number? `number % 2` gives the *last* bit first, so in [the exercise on arithmetic](02-04-arithmetic.md), they came out in the wrong order. With recursion, they come out right:

```c file=binary.c
#include <stdio.h>

void print_binary(int number)
{
    if (number >= 2) {
        print_binary(number / 2);
    }
    printf("%d", number % 2);
}

int main(void)
{
    for (int i = 0; i <= 5; i++) {
        print_binary(i * i);
        printf(" ");
    }
    printf("\n");
    return 0;
}
```

```output for=binary.c
0 1 100 1001 10000 11001
```

In words: to print a number in binary, first print its half in binary, and then its last bit. Where is the base case? It is a number below 2, so 0 or 1. Then the `if` is skipped, no further call is made, and only the one digit is printed.

## Recursion or a loop? [Core]

Everything you can do with a loop, you can also do with recursion, and the other way round. Which one should you take?

| | Loop | Recursion |
|---|---|---|
| Memory | the same few variables all the time | a new layer for each call that is still waiting |
| How often? | as many iterations as you like | limited: each waiting call needs room on the stack |
| Good for | counting, adding up, repeating the same step | problems that consist of smaller problems of the same kind |

For a sum such as 4 + 3 + 2 + 1 or a product such as 4 * 3 * 2 * 1, a loop is better: it is just as short, and it needs hardly any memory. These examples are only for learning.

Recursion shows its strength when a problem *branches*: when it falls into *several* smaller ones. A folder contains files and other folders, and those contain folders again. There, a loop is complicated, and recursion is a few lines. In Part 14, you will write such programs.

But be careful. Here is a function that looks elegant and is terribly slow. The Fibonacci numbers are 1, 1, 2, 3, 5, 8 and so on. The first two are 1, and each later one is the sum of the two before it. `fibonacci(6)` is the sixth number in this list, so 8:

```c file=fibonacci.c
#include <stdio.h>

int calls = 0;    /* global, only to count */

int fibonacci(int n)
{
    calls++;
    if (n <= 2) {
        return 1;
    }
    return fibonacci(n - 1) + fibonacci(n - 2);
}

int main(void)
{
    for (int n = 10; n <= 30; n += 10) {
        calls = 0;
        int result = fibonacci(n);
        printf("fibonacci(%d) = %d with %d calls\n", n, result, calls);
    }
    return 0;
}
```

```output for=fibonacci.c
fibonacci(10) = 55 with 109 calls
fibonacci(20) = 6765 with 13529 calls
fibonacci(30) = 832040 with 1664079 calls
```

More than a million calls for a result that you can find with 28 additions on paper. The reason: the same values are worked out again and again. You can see it with a small number, 5:

```flow tree alt="fibonacci(5) calls fibonacci(4) and fibonacci(3). fibonacci(4) calls fibonacci(3) again, and fibonacci(2). Each fibonacci(3) calls fibonacci(2) and fibonacci(1). So fibonacci(3) is worked out twice, and fibonacci(2) three times."
`fibonacci(5)` -> `fibonacci(4)` -> `fibonacci(3)`, with its calls for 2 and 1
`fibonacci(4)` -> `fibonacci(2)`
`fibonacci(5)` -> `fibonacci(3)` once more, again with its calls for 2 and 1
```

`fibonacci(3)` is worked out twice, and `fibonacci(2)` three times. For 30, this grows to more than a million calls. With a loop that remembers the last two values, it is done at once.

::: in-firmware Usually forbidden
On a PC, the stack is normally about 8 million bytes in size, enough for many thousands of layers. On a small chip, it may be only about 1,000 bytes. If a function calls itself as often as the input demands, nobody can say in advance how much memory it needs. If the stack grows into other data, the device fails in strange ways. For this reason, many rules for safe firmware forbid recursion altogether. The best-known collection of such rules, MISRA C, does so, too.
:::

## The towers [Core]

Now back to the toy. How do you move 8 discs from peg A to peg C? The trick is not to think about all of them. Think only about the largest one. It lies at the bottom, and it can be moved only if all the others are out of the way. So:

1. Move the 7 smaller discs from A to B.
2. Move the largest disc from A to C.
3. Move the 7 smaller discs from B to C.

But how do you move 7 discs? In the same way, with 6. And so on, down to a tower with no discs, where there is nothing to do. That is the base case.

```c file=hanoi.c
#include <stdio.h>

void move_tower(int discs, char from, char to, char spare)
{
    if (discs == 0) {
        return;
    }
    move_tower(discs - 1, from, spare, to);
    printf("disc %d: %c -> %c\n", discs, from, to);
    move_tower(discs - 1, spare, to, from);
}

int main(void)
{
    move_tower(3, 'A', 'C', 'B');
    return 0;
}
```

```output for=hanoi.c
disc 1: A -> C
disc 2: A -> B
disc 1: C -> B
disc 3: A -> C
disc 1: B -> A
disc 2: B -> C
disc 1: A -> C
```

The discs are numbered from 1, the smallest, to 3, the largest. So in a tower of 3 discs, the largest one has the number 3. That is why the `printf` can use `discs` as the number of the disc.

Now look at the arguments. They always mean: how many discs, from which peg, to which peg, and which peg may be used as a help. The call `move_tower(3, 'A', 'C', 'B')` does this:

| Step | In the code | With our values | Means |
|---|---|---|---|
| 1 | `move_tower(discs - 1, from, spare, to)` | `move_tower(2, 'A', 'B', 'C')` | 2 discs from A to B, with C as a help |
| 2 | `printf(...)` | `disc 3: A -> C` | the largest disc goes to C |
| 3 | `move_tower(discs - 1, spare, to, from)` | `move_tower(2, 'B', 'C', 'A')` | the 2 discs from B to C, with A as a help |

Check it with three coins of different sizes. It works, and nobody had to think about more than one step.

How many moves are that? For one disc more, you move the smaller tower twice, and the new disc once. So the number doubles, plus one: 1, 3, 7, 15. For 3 discs, that is 2 x 2 x 2 - 1 = 7, and for `n` discs, you multiply `n` twos and subtract 1. For 64 discs, there are more than 18 billion billion moves. At one move per second, the priests need about 585 billion years. The universe is not even 14 billion years old. We have time.

::: fun-fact A professor who never existed
The box of the toy named "Professor N. Claus (of Siam)" as its inventor. In reality, it was the French mathematician Édouard Lucas. "N. Claus de Siam" has the same letters as "Lucas d'Amiens", and Amiens was the town he came from. The story of the priests was his invention as well.

By the way, it was also Lucas who gave the Fibonacci numbers their name.
:::

## Mistakes everyone makes [Core]

::: mistake No base case
```c file=no-base.c broken exit=SIGSEGV
#include <stdio.h>

int sum_up_to(int n)
{
    return n + sum_up_to(n - 1);
}

int main(void)
{
    printf("%d\n", sum_up_to(4));
    return 0;
}
```

```output for=no-base.c tool=compiler
no-base.c: In function ‘sum_up_to’:
no-base.c:3:5: warning: infinite recursion detected [-Winfinite-recursion]
    3 | int sum_up_to(int n)
      |     ^~~~~~~~~
no-base.c:5:16: note: recursive call
    5 |     return n + sum_up_to(n - 1);
      |                ^~~~~~~~~~~~~~~~
```

**What you see:** GCC warns you. If you run it anyway, it ends after a moment with `Segmentation fault`. This is the message for "the program has touched memory that does not belong to it".

**Why:** the calls never stop. After 0 come -1, -2 and so on. Each call puts a layer on the stack, until its memory is used up. This is called a **stack overflow**. The well-known website Stack Overflow, where programmers ask questions, has its name from it.

**Fixed:** `if (n == 0) { return 0; }` at the beginning.

**How to avoid it:** always write the base case first.
:::

::: mistake A base case that is jumped over
```c file=missed-base.c broken exit=SIGSEGV
#include <stdio.h>

/* How many pairs can you make of n things? Of 7 things: 3 pairs, and 1 is left. */
int count_pairs(int n)
{
    if (n == 0) {
        return 0;
    }
    return 1 + count_pairs(n - 2);
}

int main(void)
{
    printf("%d\n", count_pairs(10));
    printf("%d\n", count_pairs(7));
    return 0;
}
```

```output for=missed-base.c tool=sanitizer match="stack-overflow" lines=1-4
5
AddressSanitizer:DEADLYSIGNAL
=================================================================
==105018==ERROR: AddressSanitizer: stack-overflow on address 0x7ffeb6082ffc (pc 0x57455ca4b215 bp 0x7ffeb6083000 sp 0x7ffeb6082ff0 T0)
[...]
```

**What you see:** for 10, it works. For 7, the program crashes, and there was no warning. The report above comes from `-fsanitize=address`.

**Why:** 7, 5, 3, 1, -1, -3: the 0 is never met.

**Fixed:** `if (n <= 1) { return 0; }`

**How to avoid it:** use `<=` and not `==` in the base case, and test values that do not lead to 0 exactly, here the odd ones. An `assert(n >= 0);` at the beginning also catches negative arguments.
:::

Some shorter ones:

- **Forgetting the `return` in front of the recursive call.** `sum_up_to(n - 1);` alone works out the value and throws it away. Then the function hands back nothing useful, and GCC warns with `-Wall`: `control reaches end of non-void function`.
- **Not getting smaller.** `return n + sum_up_to(n);` calls itself with the same value for ever.
- **`sum_up_to(n--)`.** It hands over the *old* value of `n`, so nothing gets smaller. Write `n - 1`.
- **Using a global variable for the result.** Each call should hand back its own part. That is the whole idea.

::: wondering
**How deep can I go?** It depends on how many variables the function has. On a PC, ten thousand layers are usually fine. A million are often too many, and the program crashes. If the depth grows with the input, use a loop.

**Can two functions call each other?** Yes. That is called *mutual recursion*. One of them needs a [prototype](04-02-prototypes-and-copies.md), because it is used before it is defined.

**Can `main` call itself?** In C, yes. There is no good reason to do it.
:::

::: tip Trust the smaller call
When you write a recursive function, do not follow the calls into the depth. Say to yourself: "Suppose that it already works for the smaller value. How do I get my result from that?" That one step is all you have to write.
:::

## When the call comes last [Deeper]

In `down`, the recursive call is the very last thing that the function does. After it, there is nothing left to do, so the layer on the stack is no longer needed. This is called a *tail call*. A compiler may use the same layer again for the next call. Then the machine code is the same as that of a loop: change the values, and jump back to the beginning.

GCC does this with `-O2`, the option for faster programs, but the C standard does not require it. So do not rely on it: a program that works only with a certain option has a problem. In `sum_up_to`, the call is *not* the last step, because `n +` is still to be done.

Euclid's algorithm from [the chapter on `while`](03-05-repeating-with-while.md) is a beautiful example of a tail call:

```c file=gcd.c
#include <assert.h>
#include <stdio.h>

int gcd(int a, int b)
{
    return b == 0 ? a : gcd(b, a % b);
}

int main(void)
{
    assert(gcd(12, 0) == 12);
    assert(gcd(7, 13) == 1);
    printf("%d\n", gcd(1071, 462));
    return 0;
}
```

```output for=gcd.c
21
```

One line, and it says exactly what Euclid said. (*gcd* stands for "greatest common divisor".) The remainder gets smaller very quickly, so the calls never go deep.

## How large is one layer? [Expert]

A layer on the call stack is called a *stack frame*. It contains the variables of the call, the place in the code to which the function has to return, and some values that the processor needs. The C standard does not mention a stack at all. It only says how long variables live. A stack is simply the usual way to do it.

On Linux, you can ask for the size of the stack with `ulimit -s`. The answer is in units of 1024 bytes. With `-fstack-usage`, GCC writes a small text file with the ending `.su`. It says how many bytes each function needs. In firmware, one adds up these numbers along the deepest chain of calls. For that, there must be no recursion.

A stack overflow is not detected reliably. On a PC, there is a protected area next to the end of the stack, and touching it ends the program. But a function with very large variables can need so much memory at once that it lands on the other side of this area, without touching it. On a chip without such a protection, the stack simply overwrites other data.

## Exercises [Core]

Save your answers in `my-work/04-05/`, and check them from there with
`python3 ../../tools/try.py 04-05 1`.

::: exercise 1 Predict, then change
What does this program print? Draw the layers of the call stack if you are not sure.

```c file=ex1-start.c
#include <stdio.h>

void mirror(int n)
{
    if (n > 3) {
        return;
    }
    printf("%d ", n);
    mirror(n + 1);
    printf("%d ", n);
}

int main(void)
{
    mirror(1);
    printf("\n");
    return 0;
}
```

```output for=ex1-start.c predict
1 2 3 3 2 1
```

Save it as `ex1.c`, and change the function so that it prints `1 2 3 4 3 2 1`: up to 4, and the 4 only once.

::: hint
Which call prints the 4? This call should print only once, and make no further call.
:::

::: hint
Give 4 a base case of its own: print it, and return.
:::

::: solution
```c file=ex1.c
#include <stdio.h>

void mirror(int n)
{
    if (n == 4) {
        printf("%d ", n);
        return;
    }
    printf("%d ", n);
    mirror(n + 1);
    printf("%d ", n);
}

int main(void)
{
    mirror(1);
    printf("\n");
    return 0;
}
```

```output for=ex1.c
1 2 3 4 3 2 1
```
:::
:::

::: exercise 2 Complete the digit sum
The digit sum is all digits added together. For 2047, that is 2 + 0 + 4 + 7 = 13. You can also say: it is 7 plus the digit sum of 204. Save this program as `ex2.c`, and complete the function with a base case and a recursive case, without a loop.

```c file=ex2-starter.c starter
#include <assert.h>
#include <stdio.h>

int digit_sum(int number)
{
    assert(number >= 0);
    return number;
}

int main(void)
{
    assert(digit_sum(0) == 0);
    assert(digit_sum(8) == 8);
    assert(digit_sum(10) == 1);
    assert(digit_sum(2047) == 13);
    assert(digit_sum(999999999) == 81);
    printf("All tests passed.\n");
    return 0;
}
```

::: hint
For which numbers is the function already right as it stands?
:::

::: hint
`number % 10` is the last digit, and `number / 10` is the smaller number.
:::

::: solution
```c file=ex2.c
#include <assert.h>
#include <stdio.h>

int digit_sum(int number)
{
    assert(number >= 0);
    if (number < 10) {
        return number;
    }
    return number % 10 + digit_sum(number / 10);
}

int main(void)
{
    assert(digit_sum(0) == 0);
    assert(digit_sum(8) == 8);
    assert(digit_sum(10) == 1);
    assert(digit_sum(2047) == 13);
    assert(digit_sum(999999999) == 81);
    printf("All tests passed.\n");
    return 0;
}
```

```output for=ex2.c
All tests passed.
```
:::
:::

::: exercise 3 Repair the power
`power` should work out `base` to the power of `exponent`: `exponent` tells how often `base` is multiplied. 2 to the power of 10 is ten times the 2, multiplied, so 1024. And any number to the power of 0 is 1. It has three mistakes, and one of them makes it crash. Save it as `ex3.c`. Do not change `main`.

```c file=ex3-starter.c starter
#include <assert.h>
#include <stdio.h>

int power(int base, int exponent)
{
    if (exponent == 0) {
        return 0;
    }
    power(base, exponent) * base;
}

int main(void)
{
    assert(power(2, 0) == 1);
    assert(power(5, 1) == 5);
    assert(power(2, 10) == 1024);
    assert(power(-3, 3) == -27);
    printf("All tests passed.\n");
    return 0;
}
```

::: hint
Check the two parts one after the other. What should come out for the exponent 0?
:::

::: hint
In the recursive case, something has to get smaller, and the result has to be handed back.
:::

::: solution
```c file=ex3.c
#include <assert.h>
#include <stdio.h>

int power(int base, int exponent)
{
    if (exponent == 0) {
        return 1;
    }
    return power(base, exponent - 1) * base;
}

int main(void)
{
    assert(power(2, 0) == 1);
    assert(power(5, 1) == 5);
    assert(power(2, 10) == 1024);
    assert(power(-3, 3) == -27);
    printf("All tests passed.\n");
    return 0;
}
```

```output for=ex3.c
All tests passed.
```
:::
:::

::: exercise 4 From an empty file
In [binary](01-06-binary-and-hex.md), the places of a number are worth 1, 2, 4, 8 and so on. The base is 2. With the base 7, they are worth 1, 7, 49 (7 x 7) and so on, and the digits go from 0 to 6.

Write a program `ex4.c` that reads a number from 0 to 1,000,000 and then a base from 2 to 10. It prints the number in this base. It uses a recursive function `void print_in_base(int number, int base)`:

```
Number and base: 100 7
202
```

(2 x 49 + 0 x 7 + 2 x 1 = 100.) If the input is not two numbers, or if one of them is outside of its range, print `Wrong input.` and return 1.

::: hint
`binary.c` does it for base 2. At which places does it contain a 2?
:::

::: hint
If the number is at least as large as the base, first print `number / base`. After that comes the last digit, `number % base`.
:::

::: solution
```c file=ex4.c input="100 7\n"
#include <stdio.h>

void print_in_base(int number, int base)
{
    if (number >= base) {
        print_in_base(number / base, base);
    }
    printf("%d", number % base);
}

int main(void)
{
    int number = 0;
    int base = 0;

    printf("Number and base: ");
    if (scanf("%d %d", &number, &base) != 2 || number < 0 || number > 1000000
        || base < 2 || base > 10) {
        printf("Wrong input.\n");
        return 1;
    }

    print_in_base(number, base);
    printf("\n");
    return 0;
}
```

```output for=ex4.c
Number and base: 100 7
202
```

```output for=ex4.c input="0 2\n"
Number and base: 0 2
0
```

```output for=ex4.c input="255 2\n"
Number and base: 255 2
11111111
```

```output for=ex4.c input="5 1\n" exit=1
Number and base: 5 1
Wrong input.
```
:::
:::

::: challenge 5 How many ways up the stairs?
You climb a staircase, and with each step you take either one stair or two. For 3 stairs, there are 3 ways: 1+1+1, 1+2 and 2+1. How many are there for 30?

1. Write a recursive function `int ways(int stairs)`. Think about the *first* step: after it, how many stairs are left? The base case is 0 stairs. For that, there is one way: do nothing.
2. Write a second function, `int ways_fast(int stairs)`, that does the same with [a loop](03-06-counting-with-for.md).
3. `main` first checks with `assert` that both give the same result for 1 to 20 stairs. Then it prints this:

```
4 stairs: 5
30 stairs: 1346269
40 stairs: 165580141
```

Use the fast function for the output.

::: hint
If the first step takes one stair, `stairs - 1` are left, and if it takes two, `stairs - 2`. How do you get the total number from that? For 0 stairs, there is exactly one way: do nothing. For a negative number, there is none.
:::

::: hint
The numbers look familiar: 1, 2, 3, 5, 8. For the loop, you need two variables that remember the last two values.
:::

::: solution
```c file=ex5.c
#include <assert.h>
#include <stdio.h>

int ways(int stairs)
{
    if (stairs < 0) {
        return 0;
    }
    if (stairs == 0) {
        return 1;
    }
    return ways(stairs - 1) + ways(stairs - 2);
}

int ways_fast(int stairs)
{
    int before = 0;
    int current = 1;

    /* Invariant: current is the number of ways for i stairs */
    for (int i = 0; i < stairs; i++) {
        int next = before + current;
        before = current;
        current = next;
    }
    return current;
}

int main(void)
{
    for (int stairs = 1; stairs <= 20; stairs++) {
        assert(ways(stairs) == ways_fast(stairs));
    }
    printf("4 stairs: %d\n", ways_fast(4));
    printf("30 stairs: %d\n", ways_fast(30));
    printf("40 stairs: %d\n", ways_fast(40));
    return 0;
}
```

```output for=ex5.c
4 stairs: 5
30 stairs: 1346269
40 stairs: 165580141
```

This is a useful way to work: write the simple, slow version first. Then write the fast one, and test it against the simple one.
:::
:::

## Quiz [Core]

```quiz
Q: What are the two parts of every recursive function that works?
- [x] A base case without a further call, and a call with a smaller problem :: Yes.
- [ ] A loop and a counter :: Recursion takes the place of the loop.
- [ ] Two functions that call each other :: That is possible, but one function is enough.
why: Something must get smaller, and at some point it must stop.

Q: `void f(int n) { if (n > 0) { f(n - 1); printf("%d", n); } }` What does `f(3)` print?
- [ ] `321` :: That would be right if the `printf` stood in front of the call.
- [x] `123` :: Yes. The printing comes after the call, so it happens on the way back.
- [ ] `3` :: Each of the calls prints its own `n`.
why: What stands after the recursive call runs in the opposite order.

Q: A recursive function works for 100, and it crashes for 1,000,000. What is the most likely reason?
- [ ] The number does not fit into an `int` :: A million fits easily.
- [ ] The base case is missing :: Then it would crash for 100, too.
- [x] The stack is too small for so many open calls :: Yes. Use a loop for such depths.
why: Each open call needs memory on the stack.

Q: When is recursion the better choice?
- [ ] Always, because it is shorter :: For counting and adding up, a loop is just as short and needs less memory.
- [ ] Never :: For branching problems, it is much clearer than a loop.
- [x] When a problem consists of several smaller ones of the same kind :: Yes, as with folders, trees or the towers.
why: Choose the form that fits the problem.
```

## Summary [Core]

::: summary
- A recursive function calls itself with a smaller problem.
- It needs a base case, and the problem must really get smaller each time.
- Each open call has its own variables. They lie in layers on the call stack.
- What stands after the call runs on the way back, in the opposite order.
- For counting, use a loop. For problems that branch, recursion is often simpler.

| To do this | Write this |
|---|---|
| base case first | `if (n == 0) { return 0; }` |
| recursive case | `return n + sum_up_to(n - 1);` |
| print on the way back, in the opposite order | first the call, then the `printf` |
| protect yourself | `assert(n >= 0);` |
:::

That is all you need to know about functions for a long time. The next chapters go back to the number types from Part 2 and look at them more closely. They begin with the question that you have met several times: how large is an `int`, really?
