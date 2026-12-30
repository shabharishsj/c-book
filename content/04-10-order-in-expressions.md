# Order in expressions

This line is popular on the internet, and sometimes even in job interviews. `i` is 3. What is `a`?

`int a = i++ + i++;`

People argue about it for pages. Some say 6: both times, the old value is taken, 3 + 3. Others say 7: the first `i++` gives 3, and the second one already gives 4. Each side has a program that proves it. The right answer is much shorter: *nobody can say, and nobody should write this.* C does not promise any result.

Why not? After this chapter, you will be able to explain it, and you will know which expressions are safe. You only have to keep two questions apart that sound the same: *what belongs to what?* and *what happens first?*

::: goals
- Read any expression with the table of operators
- Tell precedence apart from the order of evaluation
- Recognise expressions whose result C does not promise
- Know the places where C does guarantee an order
:::

## What belongs to what? [Core]

You know that `2 + 3 * 4` is 14, because `*` is stronger than `+`. This is called [precedence](02-04-arithmetic.md). It decides how an expression is *grouped*, as if somebody had written brackets: `2 + (3 * 4)`.

If two operators are equally strong, a second rule decides, the **associativity**: from the left or from the right. Most operators group from the left:

| Expression | Means | |
|---|---|---|
| `20 - 5 - 3` | `(20 - 5) - 3` | from the left |
| `100 / 10 * 2` | `(100 / 10) * 2` | from the left |
| `a = b = 5` | `a = (b = 5)` | assignments: from the right |
| `-!x` | `-(!x)` | signs in front: from the right |

Here is the table of all operators of C, from the strongest to the weakest. Some of them are still to come. The last column says where:

| Level | Operators | Groups from | |
|---|---|---|---|
| 1 | `x++` `x--` `f(...)` `a[i]` `.` `->` | left | `f(...)` is a call; the others in Parts 5 and 8 |
| 2 | `++x` `--x` `+x` `-x` `!` `~` `(type)` `*p` `&x` `sizeof` `_Alignof` | right | `~` in 04-12, `*p` and `&x` in Part 6, `_Alignof` in Part 7 |
| 3 | `*` `/` `%` | left | |
| 4 | `+` `-` | left | |
| 5 | `<<` `>>` | left | 04-12 |
| 6 | `<` `<=` `>` `>=` | left | |
| 7 | `==` `!=` | left | |
| 8 | `&` | left | 04-12 |
| 9 | `^` | left | 04-12 |
| 10 | `\|` | left | 04-12 |
| 11 | `&&` | left | |
| 12 | `\|\|` | left | |
| 13 | `? :` | right | |
| 14 | `=` `+=` `-=` `*=` `/=` `%=` and the others | right | |
| 15 | `,` | left | below |

You do not have to know this by heart. For your daily work, one sentence is enough: **signs in front, then multiplying, adding, comparing, "and", "or", and at the end assigning.** For everything else, write brackets. If a reader needs this table to understand your line, the line is too difficult.

```quiz
Q: How does C group `a + b > c && !d`?
- [ ] `a + (b > (c && !d))` :: `+` is stronger than `>`, and `>` is stronger than `&&`.
- [x] `((a + b) > c) && (!d)` :: Yes. First the sign in front, then `+`, then `>`, and then `&&`.
- [ ] `(a + b) > (c && (!d))` :: Comparisons are done before `&&`.
why: Follow the levels: 2, 4, 6, 11.
```

## What happens first? [Core]

Now to the second question. Look at `f() + g() * h()`. The precedence says that the product is worked out before the sum. But in which order are the three *functions called*? You might think: `g` and `h` first, because of the `*`.

But C says nothing about that. The grouping is fixed, and the order in which the *parts* are worked out is left to the compiler. This is called the **order of evaluation**:

```c file=calls.c broken
#include <stdio.h>

int number(int n)
{
    printf("[%d] ", n);
    return n;
}

int main(void)
{
    int result = number(1) + number(2) * number(3);

    printf("\n%d\n", result);
    return 0;
}
```

```output for=calls.c
[1] [2] [3]
7
```

The precedence decides what belongs to what:

```flow tree alt="The plus has two sides: number(1), and the product. The times has two sides: number(2) and number(3)."
`+` adds its two sides -> `number(1)`
`+` adds its two sides -> `*` multiplies its two sides -> `number(2)`
`*` multiplies its two sides -> `number(3)`
```

So the result is 7, on every computer. For the sum, both sides must be known, and for the product, too. But the picture does not say which of the three calls comes first. The output `[1] [2] [3]` shows only what GCC did here. Another compiler could print `[2] [3] [1]`, or any other order. As you know from [Part 2](02-08-when-c-makes-no-promise.md), this is *unspecified*.

| Question | Decided by | Fixed? |
|---|---|---|
| **Grouping**: what belongs to what? | precedence and associativity | yes, always |
| **Order**: which part is worked out first? | the compiler | mostly not |

::: mental-model A recipe with three bowls
"Mix the content of bowl B with that of bowl C, and then add bowl A." It is clear what is mixed with what. But it does not say in which order you *fill* the bowls. A good cook fills them in the order that is most convenient.

As long as filling one bowl has no influence on the others, it does not matter. It becomes a problem only if two bowls need the same egg.

**Where this breaks down:** a cook would notice the problem with the egg, and ask. A compiler does not ask. It assumes that you have taken care of it.
:::

For normal expressions, such as `a * b + c * d`, the order makes no difference, because looking at a variable changes nothing. It becomes interesting when a part of the expression *does* something: it prints, it reads input with `scanf`, or it changes a variable. That is called a **side effect**.

## Two changes, no order [Core]

Now back to `i++ + i++`. Both parts want to change the same variable, and C does not say which one comes first. It does not even say that one of them has to be finished before the other one begins. In the language of the standard, the two are **unsequenced**. And for this case, there is a strict rule:

> If a variable is changed in an expression, and in the same expression it is changed a second time, or read for another purpose, without a fixed order between the two, the behaviour is **undefined**.

"For another purpose" means: for something other than working out its own new value. In `i = i + 1`, `i` is read exactly for that, so it is fine. In `i++ * 2 + i`, the second `i` is read for the sum, and that is another purpose.

```c file=undefined-order.c broken
#include <stdio.h>

int main(void)
{
    int i = 3;
    int a = i++ + i++;

    i = i++ + 1;
    printf("%d %d\n", a, i);
    printf("%d %d\n", i, i++);
    return 0;
}
```

```output for=undefined-order.c tool=compiler
undefined-order.c: In function ‘main’:
undefined-order.c:6:20: warning: operation on ‘i’ may be undefined [-Wsequence-point]
    6 |     int a = i++ + i++;
      |                   ~^~
undefined-order.c:8:7: warning: operation on ‘i’ may be undefined [-Wsequence-point]
    8 |     i = i++ + 1;
      |     ~~^~~~~~~~~
undefined-order.c:10:27: warning: operation on ‘i’ may be undefined [-Wsequence-point]
   10 |     printf("%d %d\n", i, i++);
      |                          ~^~
```

Three lines, three warnings, and they are all justified. Do not run it to see "what comes out". You would only learn what your compiler does today.

These are the forms to look out for:

| Expression | Problem |
|---|---|
| `i++ + i++` | two changes of `i` |
| `i = i++` | two changes: by `++` and by `=` |
| `i++ * 2 + i` | one change, and one other reading |
| `printf("%d %d", i, i++)` | the same: the values after the commas have no order |

And these are fine:

| Expression | Why |
|---|---|
| `i = i + 1` | `i` is read *in order to* work out its new value; that is allowed |
| `i++ + j++` | two different variables |
| `a = i++ * 2` | `i` appears only once |

**The solution is always the same: change a variable in a statement of its own.** `a = i + (i + 1);` and then `i += 2;` are two statements in place of one, and everybody knows what they do.

## Where the order is fixed [Core]

At some places, C does guarantee that everything before them is finished before anything after them begins. Such a place is called a **sequence point**. These are the ones you need:

| Place | Guarantee |
|---|---|
| the `;` at the end of a statement | everything is finished |
| `a && b`, `a \|\| b` | first `a` completely, then perhaps `b` |
| `a ? b : c` | first `a` completely, then one of the two others |
| the condition of an `if` or a loop | finished before the body begins |
| a function call | all arguments are finished before the body begins. (Between the arguments themselves, there is *no* order.) |
| the comma operator `a, b` | first `a`, then `b` |

For `n++ == 1 && n == 2`, with 1 in `n` at the start, it looks like this:

```flow alt="n is 1. First the left side: n++ gives the old value 1, and 1 equals 1 is true. n becomes 2. Then the sequence point of the and operator: everything on the left is finished. Then the right side: n is 2, so n equals 2 is true."
`n` is 1 -> Left side: `n++` gives the old value, `1 == 1` is true, and `n` becomes 2 -> `&&`, a sequence point: everything on the left is finished -> Right side: `n` is 2, so `n == 2` is true
```

That is why you could write `i-- > 0` as the condition of a loop in [the last chapter](04-09-safe-conversions.md). The change of `i` is finished before the body begins.

And it is why this is well defined, although `n` is changed and read again:

```c file=defined-order.c
#include <stdio.h>

int main(void)
{
    int n = 1;

    if (n++ == 1 && n == 2) {
        printf("n is now %d\n", n);
    }
    return 0;
}
```

```output for=defined-order.c
n is now 2
```

Between the two parts of the `&&`, there is a sequence point. So `n++` is completely finished when `n == 2` is worked out. It is correct C. Whether it is *good* C is another question.

::: bug-story A mistake that could not be repaired
In the table, the operator `&` stands *below* `==`. That is unfortunate. `&` works on single bits, and you will learn it in [04-12](04-12-bitwise-basics.md). For now, you only have to know this: programmers want to write `flags & 4 == 4` and mean `(flags & 4) == 4`. But because `==` is stronger, C reads `flags & (4 == 4)`, and that is something completely different.

Dennis Ritchie, who made C, told in 1993 how this happened:

1. In the older language B, there was only one "and", the `&`. People also used it in conditions, such as `a == b & c == d`. That should mean `(a == b) & (c == d)`: first the two comparisons, then the "and". So `&` had to be weaker than `==`, and it stood below it in the table.
2. When B became C, the language got a second "and", the `&&`, for conditions. Now `&` was only needed for bits, and there it should have been stronger than `==`.
3. But there were already programs with the old form. If he had moved the `&`, they would have changed their meaning. So he left it where it was.

Twenty years later, he wrote that it would have been better to move it. But by then, far too many programs existed.

So every C programmer still writes this extra pair of brackets today.
:::

## The comma operator [Core]

You know the comma as a separator: between arguments, and between declarations. There it is only a punctuation mark. But there is also a comma *operator*. It works out its left side, throws the result away, and then works out the right side:

```c file=comma.c
#include <stdio.h>

int main(void)
{
    for (int low = 0, high = 5; low < high; low++, high--) {
        printf("%d %d\n", low, high);
    }
    return 0;
}
```

```output for=comma.c
0 5
1 4
2 3
```

In `low++, high--`, it is an operator. (The one in `int low = 0, high = 5` is not. It only separates two declarations.) This is practically the only place where you will need it: the step of a `for` loop with two counters.

Because it stands at the very bottom of the table, it can surprise you. `x = 1, 2;` means `(x = 1), 2;`, so `x` becomes 1. And an expression in brackets, such as `(3, 5)`, has the value 5.

::: in-firmware Reading that changes something
For normal variables, reading has no effect. In a chip, it can have one. Suppose that another device sends numbers to the chip, byte by byte. The program fetches each byte with a function `read_byte`. After that, the byte is gone, and the next call gives the next byte.

A number with 16 bits arrives as two bytes: first the high one, then the low one. The number is high x 256 + low. But if you write `read_byte() * 256 + read_byte()`, it depends on the compiler which call comes first, and the two bytes may be exchanged. In firmware, one therefore always writes separate statements:

```c
int high = read_byte();
int low = read_byte();
int number = high * 256 + low;
```
:::

## Mistakes everyone makes [Core]

::: mistake Two inputs in one expression
```c file=two-reads.c broken input="10 4\n"
#include <stdio.h>

int read_number(void)
{
    int n = 0;

    if (scanf("%d", &n) != 1) {
        return 0;
    }
    return n;
}

int main(void)
{
    printf("difference: %d\n", read_number() - read_number());
    return 0;
}
```

```output for=two-reads.c
10 4
difference: 6
```

**What you see:** 6. With another compiler, the same program may give -6. There is no warning.

**Why:** C does not say which of the two calls comes first. (It is unspecified, not undefined: one of the two calls runs to its end, and then the other one. So you get one of two possible results, and not just anything.)

**Fixed:**

```c
int first = read_number();
int second = read_number();
printf("difference: %d\n", first - second);
```

**How to avoid it:** if a function has a side effect, call it in a statement of its own.
:::

::: mistake Trusting the precedence of && and ||
```c file=and-or.c broken
#include <stdbool.h>
#include <stdio.h>

int main(void)
{
    bool is_member = true;
    bool is_child = true;
    bool has_ticket = false;

    if (is_member || is_child && has_ticket) {
        printf("Come in!\n");
    }
    return 0;
}
```

```output for=and-or.c
Come in!
```

```output for=and-or.c tool=compiler
and-or.c: In function ‘main’:
and-or.c:10:31: warning: suggest parentheses around ‘&&’ within ‘||’ [-Wparentheses]
   10 |     if (is_member || is_child && has_ticket) {
      |                      ~~~~~~~~~^~~~~~~~~~~~~
```

**Why:** the writer wanted "a member or a child, *and* with a ticket". But `&&` is stronger, so C reads "a member, or a child with a ticket".

**Fixed:** `(is_member || is_child) && has_ticket`

**How to avoid it:** never mix the two without brackets.
:::

Some shorter ones:

- **"Brackets fix the order."** They fix the grouping. In `(i++) + (i++)`, nothing has become better.
- **"`++i` is finished at once, so `++i + ++i` is fine."** It is undefined in the same way.
- **Relying on the fact that a compiler works from left to right.** Many do, often. None has to.
- **`a[i] = i++`.** You will meet this with arrays, in Part 5. `i` is changed on the right and read on the left, without a fixed order. It is the same mistake.

::: wondering
**Why does C not simply fix the order from left to right?** Some languages do, for example Java. In C, the compiler may choose the order that is fastest on its processor. That gives faster programs, but you have to be more careful.

**Does GCC find all these mistakes?** The simple ones, yes, with `-Wall`. If the two changes are hidden in functions, it cannot see them.

**Is code with many `++` in one line faster?** No. The compiler makes the same machine code from two simple lines.
:::

::: tip One statement, one change
If you follow this single rule, you can forget nearly everything else in this chapter: *write each change of a variable, and each call with a side effect, as a statement of its own.* `a = i++ * 2` is correct C, but `a = i * 2;` and then `i++;` can be read without thinking.
:::

## Unsequenced and indeterminately sequenced [Deeper]

Since C11, the standard describes the order more exactly, with three words:

| Word | Meaning | Example |
|---|---|---|
| sequenced before | first this, then that | the two sides of `&&` |
| indeterminately sequenced | one after the other, but nobody says which first | two function calls in one expression |
| **unsequenced** | no order at all; the steps may even be mixed | the two sides of `+`, if they contain no function calls |

A conflict between unsequenced parts is undefined. Between indeterminately sequenced ones, it is only unspecified: you get one of the possible results. That is why `number(1) + number(2)` with its two `printf`s is harmless, and `i++ + i++` is not.

For an assignment, the new value is stored after the right side has been *worked out*. For `i++`, "worked out" means only that its value, the old one, is known. The adding of 1 is a side effect, and it may happen a little earlier or later. So in `i = i++`, two things are stored in `i`, and nobody says which one comes last. In `i = i + 1`, only one thing is stored.

One more place where the order is fixed is a declaration of two variables: in `int a = f(), b = g();`, `f` is certainly called first. Here, the comma is not an operator. But the standard says that each first value in a declaration is finished before the next one begins.

## More about the order [Expert]

The grouping is always fixed. But a compiler may do anything whose *result* is the same. For whole numbers, it may therefore add `a + b + c` in another order, because you cannot notice any difference. For `double`s, `(a + b) + c` and `a + (b + c)` can differ in the last digits, because each step is rounded. So GCC keeps the grouping of the source code. With the option `-ffast-math`, you allow it to rearrange. Then the programs become faster, and the results are no longer exactly predictable.

A `sizeof` works out only the type of its expression. So `sizeof(i++)` does not change `i`, and there is no side effect that could collide with anything.

C++ guarantees an order at some places where C does not. If you move between the two languages, do not rely on it.

## Exercises [Core]

Save your answers in `my-work/04-10/`, and check them from there with
`python3 ../../tools/try.py 04-10 1`.

::: exercise 1 Predict, then change
First write down the expressions with all the brackets that C adds in its mind. Then predict the six numbers.

```c file=ex1-start.c
#include <stdio.h>

int main(void)
{
    int a = 2;
    int b = 3;
    int c = 4;

    printf("%d\n", a + b * c - 1);
    printf("%d\n", c - b - a);
    printf("%d\n", a * b == 6 && !(c > 9));
    printf("%d\n", -a + b);
    printf("%d\n", c / b * b + c % b == c);
    printf("%d\n", a > b ? a : b + 10);
    return 0;
}
```

```output for=ex1-start.c predict
13
-1
1
1
1
13
```

Save it as `ex1.c`. Add one pair of brackets in the first, the second and the last line, so that these print 19, 3 and 13. (In the last line, the 13 does not change. There, the brackets should only make the meaning clear.)

::: hint
19 is not far from 20, which is 5 * 4. And for the second line: 4 - (3 - 2).
:::

::: hint
In the last line, does the `+ 10` belong to `b` alone, or to the whole choice?
:::

::: solution
```c file=ex1.c
#include <stdio.h>

int main(void)
{
    int a = 2;
    int b = 3;
    int c = 4;

    printf("%d\n", (a + b) * c - 1);
    printf("%d\n", c - (b - a));
    printf("%d\n", a * b == 6 && !(c > 9));
    printf("%d\n", -a + b);
    printf("%d\n", c / b * b + c % b == c);
    printf("%d\n", a > b ? a : (b + 10));
    return 0;
}
```

```output for=ex1.c
19
3
1
1
1
13
```
:::
:::

::: exercise 2 Complete the clean version
Somebody wrote `x = n++ * 2 + n--;` and wanted: "x becomes twice `n`, plus the number after `n`. In the end, `n` is unchanged." Save this program as `ex2.c`, and replace the comment by statements that do this without any doubt. For `n` equal to 5, `x` is 10 + 6 = 16.

```c file=ex2-starter.c starter
#include <stdio.h>

int next_sum(int n)
{
    int x = 0;

    /* twice n, plus the number after n */

    return x;
}

int main(void)
{
    printf("%d %d %d\n", next_sum(5), next_sum(0), next_sum(-3));
    return 0;
}
```

::: hint
Do you need to change `n` at all?
:::

::: hint
"The number after `n`" is `n + 1`.
:::

::: solution
```c file=ex2.c
#include <stdio.h>

int next_sum(int n)
{
    return 2 * n + (n + 1);
}

int main(void)
{
    printf("%d %d %d\n", next_sum(5), next_sum(0), next_sum(-3));
    return 0;
}
```

```output for=ex2.c
16 1 -8
```

Most complicated expressions with `++` become simple as soon as you say what you want.
:::
:::

::: exercise 3 Repair the interview question
This program contains three expressions whose result C does not promise. The author wanted this output:

```
sum: 7
next: 6
pair: 6 7
```

Save it as `ex3.c`, and rewrite the lines so that they are well defined and give this output. GCC shows you the places. (Some of the lines may already print the right thing on your computer. That is luck.)

```c file=ex3-starter.c starter
#include <stdio.h>

int main(void)
{
    int i = 3;

    int sum = i++ + i++;
    printf("sum: %d\n", sum);

    i = i++ + 1;
    printf("next: %d\n", i);

    printf("pair: %d %d\n", i, i++);
    return 0;
}
```

::: hint
For the sum: which two numbers should be added, and what should `i` be after that?
:::

::: hint
Write the output first with `i` and `i + 1`, and change `i` in a statement of its own.
:::

::: solution
```c file=ex3.c
#include <stdio.h>

int main(void)
{
    int i = 3;

    int sum = i + (i + 1);
    i += 2;
    printf("sum: %d\n", sum);

    i++;
    printf("next: %d\n", i);

    printf("pair: %d %d\n", i, i + 1);
    return 0;
}
```

```output for=ex3.c
sum: 7
next: 6
pair: 6 7
```
:::
:::

::: exercise 4 From an empty file
Write a program `ex4.c` that reads three numbers and works out `first - second * third`. The numbers are read by a function `int read_number(int position)`, which prints `Number 1: `, `Number 2: ` and so on, and hands back the number. The questions must appear in the right order with *every* compiler. For a wrong input, the function hands back 0.

```
Number 1: 100
Number 2: 6
Number 3: 7
Result: 58
```

::: hint
What could happen if you call the function three times in one expression?
:::

::: hint
Three statements, three variables, and only then the calculation.
:::

::: solution
```c file=ex4.c input="100\n6\n7\n"
#include <stdio.h>

int read_number(int position)
{
    int number = 0;

    printf("Number %d: ", position);
    if (scanf("%d", &number) != 1) {
        return 0;
    }
    return number;
}

int main(void)
{
    int first = read_number(1);
    int second = read_number(2);
    int third = read_number(3);

    printf("Result: %d\n", first - second * third);
    return 0;
}
```

```output for=ex4.c
Number 1: 100
Number 2: 6
Number 3: 7
Result: 58
```
:::
:::

::: challenge 5 Find out what your compiler does
In which order does your compiler work out the parts? Write a program with a function `int trace(int id, int value)`. It prints its `id` and hands back the value. With it, `main` tests three expressions and prints the order and the result of each:

- `trace(1, 5) - trace(2, 3)`
- `trace(1, 0) && trace(2, 1)`
- `trace(1, 2) + trace(2, 3) * trace(3, 4)`

Then write as a comment next to each of them whether the *order* is guaranteed, and whether the *result* is.

The order may differ from computer to computer, so `try.py` cannot check it. When you have seen it, change the program into the version that `try.py` expects, and save it as `ex5.c`: `trace` prints nothing any more, but counts its calls, and `main` prints the three results and the number of calls. (Here, [a global variable](04-03-scope-and-lifetime.md) is all right.)

```
2
0
14
6 calls
```

::: hint
Why 6 calls and not 7? Look at the second expression.
:::

::: hint
Print the results in statements of their own, and the number of calls at the very end.
:::

::: solution
```c file=ex5.c
#include <stdio.h>

int calls = 0;    /* counts the calls of trace */

int trace(int id, int value)
{
    (void)id;     /* only needed for printing */
    calls++;
    return value;
}

int main(void)
{
    /* order: not guaranteed; result: guaranteed */
    int difference = trace(1, 5) - trace(2, 3);
    printf("%d\n", difference);

    /* order: guaranteed, and trace(2, 1) is never called */
    int both = trace(1, 0) && trace(2, 1);
    printf("%d\n", both);

    /* order: not guaranteed; result: guaranteed */
    int sum = trace(1, 2) + trace(2, 3) * trace(3, 4);
    printf("%d\n", sum);

    printf("%d calls\n", calls);
    return 0;
}
```

```output for=ex5.c
2
0
14
6 calls
```

`(void)id;` is a usual way to say "I know that I do not use this parameter". It keeps GCC from warning.
:::
:::

## Quiz [Core]

```quiz
Q: What does precedence decide?
- [ ] Which part of an expression is worked out first in time :: That is the order of evaluation, and it is mostly open.
- [x] Which operands belong to which operator :: Yes. It is as if C put in the brackets.
- [ ] Which operator is faster :: Speed has nothing to do with it.
why: Grouping is one thing, and order is another.

Q: Which of these is well defined?
- [ ] `i = i++;` :: Two changes of the same variable without an order.
- [ ] `x = i + i++;` :: One change, and another reading without an order.
- [x] `i = i * 2 + 1;` :: Yes. `i` is read to work out its own new value.
why: Changed once, and read only for that purpose: this is always fine.

Q: `if (count > 0 && total / count > 5)` Can the division happen before the comparison `count > 0`?
- [ ] Yes, because division has the higher precedence :: Precedence only groups. It does not decide what happens first.
- [ ] That depends on the compiler :: For `&&`, the standard fixes the order.
- [x] No. `&&` is a sequence point, and the left side is finished first :: Yes, and if it is false, the right side is not worked out at all.
why: `&&`, `||` and `? :` are the operators with a guaranteed order.

Q: `printf("%d %d\n", f(), g());` Which function is called first?
- [ ] `f`, because it stands on the left :: Often, but nobody promises it.
- [x] That is unspecified :: Yes. If it matters, call them in two statements before.
- [ ] `g`, because arguments are worked out from right to left :: Some compilers do that. It is not a rule.
why: All arguments are finished before `printf` begins. More is not promised.
```

## Summary [Core]

::: summary
- Precedence and associativity decide what belongs to what. They do not decide what happens first.
- The order in which the parts of an expression are worked out is mostly unspecified.
- Changing a variable twice, or changing it and reading it for another purpose, without a fixed order, is undefined behaviour.
- `;`, `&&`, `||`, `? :`, the comma operator and a function call are sequence points.
- Write each change as a statement of its own. Then you never have to think about it.

| Instead of | Write |
|---|---|
| `a = i++ + i++;` | `a = i + (i + 1); i += 2;` |
| `i = i++ + 1;`, if `i` should become 1 larger | `i++;` |
| `d = f() - f();` with side effects | `x = f(); y = f(); d = x - y;` |
| `a \|\| b && c` | `a \|\| (b && c)` |
:::

You have now seen what an expression can do. The next chapter asks what it *is*: a place in memory or only a value? And how do you give a name to a value that must never change?
