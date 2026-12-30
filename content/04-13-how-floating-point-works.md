# How floating point works

At a stock exchange, people buy and sell parts of companies. Many exchanges publish an *index*: one number that says how much all the companies together are worth. In January 1982, the stock exchange in Vancouver started a new index at 1000 points. In the following months, the companies in it did not do badly at all, but the index fell and fell. In November 1983, it stood at about 524.
Nobody could explain it.

Then the reason was found:

1. After each sale, a computer calculated the new index from the old one. There were thousands of sales every day.
2. The index was stored with three digits after the point. The digits behind them were not rounded, but *cut off*. For example, 568.9586 became 568.958.
3. Each time, a little was lost: at most a thousandth of a point, and half of that on average. But it was always a loss, never a gain.
4. With about 3,000 sales a day, that makes about 3,000 x 0.0005 = 1.5 points each day, and more than twenty in a month.

Over a weekend, everything was calculated again properly, and on Monday the index stood at 1098, more than twice as high.

So a mistake of less than a thousandth, repeated often enough, had taken away half of the value. A `double` has the same basic problem: it, too, has room for only a certain number of digits, and the rest is lost in each calculation. To judge when that matters, you have to know how a floating-point number is made.

::: goals
- Explain how a `double` is stored, with a sign, digits and an exponent
- Say how precise a `float` and a `double` are, and choose between them
- Predict where rounding errors arise, and how they grow
- Compare two floating-point values sensibly
:::

## Digits and an exponent [Core]

How do scientists write very large and very small numbers? Not like this: 299792458 or 0.00000000067. They write a few digits and a power of ten:

- 2.99792458 x 10^8
- 6.7 x 10^-11

(`^` means "to the power of" here, not the operator of C.) The point always stands after the first digit, and the *exponent*, the small number at the end, says how far it has to be moved: 8 means 8 places to the right, and -11 means 11 places to the left. In C, you write these numbers as `2.99792458e8` and `6.7e-11`. So the same few digits serve for huge and for tiny numbers.

A `double` does the same, only in binary. You know that the places in front of the point are worth 1, 2, 4 and so on, from right to left. Behind the point, it goes on in the same way: the first place is worth 1/2, the second one 1/4, the third one 1/8. So 6.5 is `110.1` in binary: 4 + 2 + 1/2. Moving the point by one place to the left halves the number, so one has to multiply by 2 again. Move the point until there is only one digit in front of it, and you get `1.101` x 2^2. Exactly three things are stored:

| Part | For 6.5 | Bits in a `double` | Says |
|---|---|---|---|
| **sign** | + | 1 | positive or negative |
| **exponent** | 2 | 11 | how large, roughly |
| **mantissa** | `1.101`, stored as `101` | 52 | the digits |

```layers alt="6.5 in binary is 110.1. With the point moved two places to the left, it is 1.101 times 2 to the power of 2. Stored are: the sign, plus. The exponent, 2. And the digits after the point, 101 and then only zeros."
The number | 6.5
in binary | 110.1
with the point behind the first 1 | 1.101 x 2^2, because the point was moved by 2 places
Stored: the sign | +
Stored: the exponent | 2
Stored: the digits after the point | 101, and then only zeros
```

The point is moved until the first 1 stands in front of it. So the digit in front of the point is always a 1, and it is not stored at all. Everybody knows that it is there. (Only the number 0 has no 1. For it, a special exponent is reserved.) A `double` therefore has 53 binary digits: 52 that are stored, and the 1 in front. How many decimal digits is that? Ten binary digits (1024 patterns) are worth about three decimal ones (1000). So 53 of them are worth nearly 16. Remember it like this: **15 digits are always reliable**, counted from the first digit that is not 0. For 0.00123, you begin to count at the 1, and for 1230000.5 as well.

From these three parts, the two limits of every floating-point type follow:

- The **exponent** limits the *range*: how large and how small can a number be?
- The **mantissa** limits the *precision*: how many digits are right?

::: mental-model A ruler that changes its marks
In [Part 2](02-05-numbers-with-a-decimal-point.md), a `double` was a ruler with fine marks. Now you can see how the marks are arranged. Between 1 and 2, there are 2^52 marks, because there are 52 stored digits. Between 2 and 4, there are just as many, so they are twice as far apart. Between 4 and 8 again as many, and again twice as far apart.

Near 1, the marks are 0.0000000000000002 apart. The larger the numbers, the farther apart they are: at 10^15, a 1 with 15 zeros, it is already 0.125. And above 2^53, about 9 x 10^15, not even every whole number has a mark.

**Where this breaks down:** on a real ruler, the marks are the same distance apart everywhere. Here, the distance grows with the numbers. What stays the same is the number of *digits* that are right: about 16, for the thickness of a hair and for the distance to a star. This is called the *relative* precision, because it is measured in relation to the size of the number.
:::

## float, double and long double [Core]

C has three floating-point types. They differ in the number of bits:

```c file=types.c
#include <stdio.h>

int main(void)
{
    float f = 1.0F / 3.0F;
    double d = 1.0 / 3.0;
    long double l = 1.0L / 3.0L;

    printf("float       %2zu bytes: %.20f\n", sizeof f, f);
    printf("double      %2zu bytes: %.20f\n", sizeof d, d);
    printf("long double %2zu bytes: %.20Lf\n", sizeof l, l);
    return 0;
}
```

```output for=types.c
float        4 bytes: 0.33333334326744079590
double       8 bytes: 0.33333333333333331483
long double 16 bytes: 0.33333333333333333334
```

Count the 3s. A `float` is right to about 7 digits, a `double` to about 16, and a `long double` on this computer to about 19.

The endings `F` and `L` give a number in the source code the type `float` or `long double`, and `%Lf` prints a `long double`.

| Type | Bits | Reliable digits | Largest value | Smallest value above 0 | Literal | `printf` | `scanf` |
|---|---|---|---|---|---|---|---|
| `float` | 32 | about 7 | 3.4 x 10^38 | 1.2 x 10^-38 | `1.5F` | `%f` | `%f` |
| `double` | 64 | about 15 | 1.8 x 10^308 | 2.2 x 10^-308 | `1.5` | `%f` | `%lf` |
| `long double`, Linux on a PC | 80 | about 18 | 1.2 x 10^4932 | 3.4 x 10^-4932 | `1.5L` | `%Lf` | `%Lf` |
| `long double`, Cortex-M | 64 | like `double` | like `double` | like `double` | `1.5L` | `%Lf` | `%Lf` |

A `long double` on a PC with Linux uses 80 bits, which are 10 bytes. `sizeof` says 16, because 6 unused bytes are added.

Unlike with whole numbers, there is no unsigned version. Each type reaches just as far on the negative side: a `float` goes from -3.4 x 10^38 to 3.4 x 10^38. The column "Smallest value above 0" shows how close to 0 a number can come and still have all its digits. (The [next chapter](04-14-strange-floating-point-values.md) shows what comes below it, and the names of these limits.) C has even more floating-point types, for special purposes. They are in [the complete list in Part 13](13-23-all-types-and-specifiers.md).

(The numbers in the table are the values of the usual format, called IEEE 754. The C standard does not require it, but you will hardly find a computer without it.)

**Use `double`.** It is the normal case in C, and seven digits are fewer than you think. A `float` stores 23 digits of the mantissa, and with the 1 in front, it has 24 binary digits. So beyond 2^24, or 16,777,216, it does not have every whole number any more:

```c file=float-limit.c
#include <stdio.h>

int main(void)
{
    float f = 16777216.0F;

    printf("%.1f\n", f);
    printf("%.1f\n", f + 1.0F);
    printf("%.1f\n", f + 2.0F);
    return 0;
}
```

```output for=float-limit.c
16777216.0
16777216.0
16777218.0
```

You add 1, and nothing changes. At this size, the marks of a `float` are 2 apart: 16,777,216, then 16,777,218. The right result lies exactly in the middle. In such a case, the rule of the format decides for one of the two neighbours, and here, it is the lower one. (The rule comes at the end of the chapter.)

There are two good reasons for `float`: very large amounts of data, such as pictures or 3D models, for which half of the memory is worth a lot, and chips that can calculate with `float` in hardware, but not with `double`. `long double` is rarely needed, and it differs from system to system.

```quiz
Q: What limits how many digits of a floating-point number are right?
- [x] The mantissa :: Yes. More bits for the digits mean more precision.
- [ ] The exponent :: It limits how large or small the number can be.
- [ ] The sign :: It has only one bit, and it only says plus or minus.
why: Range comes from the exponent, and precision from the mantissa.
```

## Where rounding errors come from [Core]

Every result that has no mark on the ruler is moved to the nearest one. That is called **rounding**, and the small difference is the **rounding error**. It can arise in every calculation, for example in `1.0 / 3.0`. Three situations are especially important. The third one is dangerous.

**1. When a decimal number is stored.** You know that 0.1 is not stored exactly. In binary, it is `0.000110011001100...`, and it never ends, as 1/3 = 0.333... never ends in decimal. After 53 digits, it has to be cut off and rounded.

**2. When a large and a small number are added.** Before they can be added, the small one must get the same exponent as the large one. For that, its digits are moved to the right, and the last ones have no room in the mantissa any more. In the extreme case, nothing is left of it, as with the `float` above.

**3. When two nearly equal numbers are subtracted.** The leading digits are the same and disappear. What remains are the last ones, and exactly those were rounded:

```c file=cancel.c
#include <stdio.h>

int main(void)
{
    double a = 1.0000000000000010;
    double b = 1.0000000000000000;

    printf("%.17f\n", a - b);
    printf("%.17f\n", 0.0000000000000010);
    return 0;
}
```

```output for=cancel.c
0.00000000000000111
0.00000000000000100
```

The true difference is exactly 0.000000000000001. The calculated one is wrong by 11 per cent. How is that possible? There was no mark for the value of `a`, so 1.00000000000000111 was stored in its place. In `a`, that is a tiny error, far behind the 15 digits that you can rely on. The subtraction then takes away the large 1, and the small error is suddenly a big part of what is left. This is called **cancellation**. The subtraction itself calculated correctly. It only makes visible what had been lost before.

### How errors grow

In most calculations, a single rounding error is too small to matter. What happens if you make a million of them?

```c file=grow.c
#include <stdio.h>

int main(void)
{
    float sum_f = 0.0F;
    double sum_d = 0.0;

    for (int i = 0; i < 1000000; i++) {
        sum_f += 0.1F;
        sum_d += 0.1;
    }
    printf("float:  %.6f\n", sum_f);
    printf("double: %.6f\n", sum_d);
    printf("better: %.6f\n", 1000000 * 0.1);
    return 0;
}
```

```output for=grow.c
float:  100958.343750
double: 100000.000001
better: 100000.000000
```

It should be 100,000. The `float` is wrong by nearly 1 per cent. The `double` is wrong only in the sixth digit after the point. And the last line does not add up a million errors. It makes only one multiplication, so there is no more than one tiny error, and with six digits after the point, you do not see it.

You can learn three rules from this:

1. **Use `double`.** It has 53 binary digits, and a `float` has 24. With each digit more, the error becomes half as large, and with 29 digits more, about 500 million times smaller.
2. **Calculate from a counter, do not add up.** `x = i / 10.0` is better than `x += 0.1`, because the number of roundings does not grow with `i`. For `i / 10.0`, there is a single one. (`i * 0.1` is nearly as good. There are two: one for 0.1 and one for the product.)
3. **Count in whole numbers** if it has to be exact: cents, tenths of a degree, milliseconds.

4. **Round, do not cut.** That is the lesson of Vancouver. If you round, some results become a little too large and others a little too small, and on average, that evens out. If you always cut, all errors go in the same direction.

## Comparing [Core]

You know since [Part 2](02-07-true-false-and-comparing.md) that `==` is a bad idea for calculated `double`s. What do you do instead? You ask: *are the two close enough to each other?*

```c file=compare.c
#include <stdbool.h>
#include <stdio.h>

double distance(double a, double b)
{
    return a > b ? a - b : b - a;
}

bool nearly_equal(double a, double b, double tolerance)
{
    return distance(a, b) <= tolerance;
}

int main(void)
{
    double sum = 0.1 + 0.2;

    printf("%d\n", sum == 0.3);
    printf("%d\n", nearly_equal(sum, 0.3, 0.000001));
    return 0;
}
```

```output for=compare.c
0
1
```

The allowed difference is called the **tolerance**. How large should it be? There is no number that is always right, because it depends on what you are measuring:

| What? | A sensible tolerance |
|---|---|
| a length in metres, measured with a tape | 0.001 |
| a temperature from a cheap sensor | 0.1 |
| a `double` from a few calculations, compared with the exact value | a billionth of the value |

So do not ask "how precise is a `double`?", but "from which difference on does it matter to *me*?"

If the values can be very large or very small, a fixed tolerance does not work. For two distances to stars, 0.000001 is far too strict, and for two sizes of atoms far too generous. Then make the tolerance depend on the size of the numbers. For example: "they may differ by a millionth of the larger one".

```c file=relative.c
#include <assert.h>
#include <stdbool.h>
#include <stdio.h>

double magnitude(double x)
{
    return x < 0.0 ? -x : x;
}

/* May the two differ by a millionth of the larger one? */
bool nearly_equal(double a, double b)
{
    double larger = magnitude(a) > magnitude(b) ? magnitude(a) : magnitude(b);

    return magnitude(a - b) <= larger * 0.000001;
}

int main(void)
{
    assert(nearly_equal(0.1 + 0.2, 0.3));
    assert(nearly_equal(4.0e16, 4.0e16 + 1000.0));
    assert(!nearly_equal(4.0e-10, 5.0e-10));
    assert(!nearly_equal(100.0, 101.0));
    assert(nearly_equal(0.0, 0.0));
    printf("All tests passed.\n");
    return 0;
}
```

```output for=relative.c
All tests passed.
```

There is one weak spot: near 0. If one of the two is exactly 0 and the other one is tiny, they are never "nearly equal" in this sense. The reason: a millionth of a tiny number is much tinier still, and the difference is always larger than that. If 0 can occur, accept two values if *one* of the two tests is true: `magnitude(a - b) <= 1e-9 || magnitude(a - b) <= larger * 0.000001`. (`1e-9` is 0.000000001.)

And when is `==` allowed? When nothing was rounded: if you have stored a value and compare it with the same one again, if you ask for exactly 0.0 before a division, or if all numbers and results have a mark on the ruler, such as 0.5 + 0.25.

::: in-firmware With or without hardware
Some small chips have a special part for calculating with floating-point numbers, and it can usually do only `float`. Then the chip does a calculation with `float` in one step. For the same with `double`, it needs perhaps a hundred steps. There, a forgotten `F` is expensive: in `x * 0.1`, the literal is a `double`, so by [the rules of conversion](04-08-integer-conversions.md), the whole calculation is done with `double`. `x * 0.1F` stays with `float`. The option `-Wdouble-promotion` finds
such places.

Chips without this unit calculate in tenths or in other fractions, with whole numbers. That is called *fixed point*, and it is the topic of [a chapter in Part 18](18-10-fixed-point.md).
:::

## Mistakes everyone makes [Core]

::: mistake A loop with a floating-point counter
```c file=loop.c broken
#include <stdio.h>

int main(void)
{
    int steps = 0;

    for (double x = 0.0; x <= 1.0; x += 0.1) {
        steps++;
    }
    printf("%d steps\n", steps);
    return 0;
}
```

```output for=loop.c
11 steps
```

**What you see:** from 0.0 to 1.0 in steps of 0.1, there are 11 values. So it seems to work. Now change the end to 0.3, and count again:

```c file=loop2.c broken
#include <stdio.h>

int main(void)
{
    int steps = 0;

    for (double x = 0.0; x <= 0.3; x += 0.1) {
        steps++;
    }
    printf("%d steps\n", steps);
    return 0;
}
```

```output for=loop2.c
3 steps
```

0.0, 0.1, 0.2 and 0.3 would be four. **Why** are there only three? 0.1 + 0.1 + 0.1 is a tiny bit more than 0.3: with 17 digits, it prints as `0.30000000000000004`. So the last value is already above the limit. In the loop to 1.0, the errors happened to go the other way, and the result was right by luck.

**Fixed:** `for (int i = 0; i <= 3; i++) { double x = i / 10.0; ... }`

**How to avoid it:** a counter is always a whole number.
:::

::: mistake float in the middle of a calculation
```c file=float-money.c broken
#include <stdio.h>

int main(void)
{
    float balance = 1000000.0F;

    balance += 0.03F;
    printf("%.2f\n", balance);
    return 0;
}
```

```output for=float-money.c
1000000.00
```

**What you see:** 3 cents were paid in, and they have disappeared. The balance should be 1000000.03.

**Why:** at a million, the marks of a `float` are 0.0625 apart. So 0.03 is less than half a step, and the sum is rounded back.

**Fixed:** count in cents: `long long cents = 100000000;`, then `cents += 3;`, and for printing `printf("%lld.%02lld\n", cents / 100, cents % 100);`

**How to avoid it:** money is counted, not measured. Never use a floating-point type for it, not even `double`.
:::

Some shorter ones:

- **`float x = 0.1; if (x == 0.1)`.** This is false. The `float` was rounded, and the literal is a `double`.
- **Printing with 20 digits and trusting them.** Everything after the 15th digit of a `double` says something about the computer, not about your value.
- **Rounding in between.** Round only for the output. If you go on calculating with rounded values, you add errors on purpose.
- **"Floating-point numbers are random."** They are not. The same program on the same computer gives the same result each time.

::: wondering
**Why does everybody use binary and not decimal, if it causes such trouble?** Binary gives the smallest rounding errors for a given number of bits, and it is the easiest to build. A decimal format would not solve the problem: 1/3 cannot be stored exactly there either.

**How many digits should I print?** As many as your input is worth. If a thermometer shows tenths, an average with six digits after the point is not more exact, only longer.

**Is `x * 0.5` the same as `x / 2`?** Yes, exactly, because 0.5 has a mark. `x * 0.1` and `x / 10` can differ in the last digit.
:::

::: tip Test with 0.5, 0.25 and 0.75
Numbers that are made of halves, quarters and eighths are stored exactly. If you want to test whether the *logic* of a function is right, use them, and you can compare with `==`. For all others, you need a tolerance.
:::

::: fun-fact A whole industry agrees
In the 1970s, every maker of computers had floating-point numbers of its own. The same program gave different results on each machine, and on some of them, `x != 0` could be true, and `1 / x` still stopped with a division by zero. (The comparison and the division did not treat very small numbers in the same way.) Then a committee tried to agree on a common format. Its most important member was the mathematician William Kahan, who had also advised Intel on a chip for floating-point calculations.

The result, IEEE 754, was published in 1985, and today practically every computer follows it, from the smallest chip to the largest machine. Hardly any other standard has been so successful. So if your `0.1 + 0.2` gives the same strange result as everybody else's, that is not a mistake. The same result everywhere was the goal of the committee.
:::

## Adding many numbers well [Deeper]

If you have to add very many numbers, the order matters. Begin with the small ones. If you begin with the large ones, the small ones that come later fall off.

There is an even better way. In the 1960s, William Kahan found a method in which one variable collects what was lost in each step, and gives it back in the next one:

```c file=kahan.c
#include <stdio.h>

int main(void)
{
    float sum = 0.0F;
    float lost = 0.0F;

    for (int i = 0; i < 1000000; i++) {
        float value = 0.1F - lost;
        float next = sum + value;

        lost = (next - sum) - value;
        sum = next;
    }
    printf("%.6f\n", sum);
    return 0;
}
```

```output for=kahan.c
100000.000000
```

It is still a `float`, and the error is gone. In mathematics, `(next - sum) - value` would always be 0. Here, it is the rounding error. Follow it with a computer that can store only three digits. The sum is 100, `lost` is 0, and 0.4 is added twice. A negative `lost` means that too little has arrived in the sum:

| Step | `sum` before | `value` = 0.4 - `lost` | `next` = `sum` + `value` | new `lost` = (`next` - `sum`) - `value` |
|---|---|---|---|---|
| 1 | 100 | 0.4 - 0 = 0.4 | 100.4, rounded to 100 | (100 - 100) - 0.4 = -0.4 |
| 2 | 100 | 0.4 - (-0.4) = 0.8 | 100.8, rounded to 101 | (101 - 100) - 0.8 = 0.2 |

In step 1, nothing arrives in the sum. But `lost` knows it, and in step 2, the missing part is added. Now the sum is 101, which is 0.2 too much, and `lost` remembers that, too. Without the trick, the sum would still be 100. This shows that floating-point calculations follow their own exact rules, and that one can use them. (With the option `-ffast-math`, the compiler may calculate as in mathematics, and then the trick does not work any more.)

## Rounding in detail [Expert]

The normal rule is "to the nearest value, and if both are equally near, to the one whose last bit is 0". This is called "round half to even". It avoids that errors add up in one direction. `printf` follows it, too, with the exact value that is stored. That is why `printf("%.0f", 2.5)` prints 2 and not 3, and `printf("%.0f", 3.5)` prints 4.

The basic calculations and the square root are "correctly rounded" by IEEE 754: the result is what you would get if you calculated exactly and then rounded once. For functions such as sine, this is not guaranteed, so their last digit may differ between two libraries.

On old PCs, the processor calculated with 80 bits and rounded to 64 only when it stored the result. So a value could change by being stored, and a comparison of a result with its own stored copy could fail. The name `FLT_EVAL_METHOD` in `float.h` tells you how your compiler works. With 64-bit PCs, the value is 0: each type is calculated in its own precision. 1 means that everything is done at least in `double`, and 2 in `long double`.

The compiler may join a multiplication and an addition into one instruction that rounds only once (*fused multiply-add*). That makes the result more exact, but different from the one on another processor. With `-std=c17`, GCC does not do this. With `-std=gnu17`, or without any `-std`, it may do it if the processor has such an instruction. The option `-ffp-contract=off` forbids it in any case.

## Exercises [Core]

Save your answers in `my-work/04-13/`, and check them from there with
`python3 ../../tools/try.py 04-13 1`.

::: exercise 1 Predict, then change
Which of these comparisons are true? Think about which numbers have a mark on the ruler.

```c file=ex1-start.c
#include <stdio.h>

int main(void)
{
    printf("%d\n", 0.5 + 0.25 == 0.75);
    printf("%d\n", 0.1 + 0.2 == 0.3);
    printf("%d\n", 3 * 0.5 == 1.5);
    printf("%d\n", 1e16 + 1.0 == 1e16);
    return 0;
}
```

```output for=ex1-start.c predict
1
0
1
1
```

Save it as `ex1.c`, and change something on the right of the `==` in the second line, and one number in the last line, so that the second is true and the last one is false. Do not touch the first and the third.

::: hint
For the second line: replace the 0.3 by a calculation that makes the same rounding error. What do you get if you add the two numbers in the other order?
:::

::: hint
At 1e16, the marks are 2 apart. How large must the added number be to have an effect?
:::

::: solution
```c file=ex1.c
#include <stdio.h>

int main(void)
{
    printf("%d\n", 0.5 + 0.25 == 0.75);
    printf("%d\n", 0.1 + 0.2 == 0.2 + 0.1);
    printf("%d\n", 3 * 0.5 == 1.5);
    printf("%d\n", 1e16 + 2.0 == 1e16);
    return 0;
}
```

```output for=ex1.c
1
1
1
0
```

An addition does not depend on the order of its *two* numbers. With three numbers, it does.
:::
:::

::: exercise 2 Complete the table
This program should print the values of x from 0.0 to 1.0 in steps of 0.1, and next to each the square of x. Save it as `ex2.c`, and add a loop that is safe. There are 11 lines, in the form `0.3 0.09`.

```c file=ex2-starter.c starter
#include <stdio.h>

int main(void)
{
    double x = 0.0;

    printf("%.1f %.2f\n", x, x * x);
    return 0;
}
```

::: hint
What is counted here? The steps, from 0 to 10.
:::

::: hint
`x = i / 10.0` rounds only once for each value.
:::

::: solution
```c file=ex2.c
#include <stdio.h>

int main(void)
{
    for (int i = 0; i <= 10; i++) {
        double x = i / 10.0;

        printf("%.1f %.2f\n", x, x * x);
    }
    return 0;
}
```

```output for=ex2.c
0.0 0.00
0.1 0.01
0.2 0.04
0.3 0.09
0.4 0.16
0.5 0.25
0.6 0.36
0.7 0.49
0.8 0.64
0.9 0.81
1.0 1.00
```
:::
:::

::: exercise 3 Repair the scale
This program puts sugar on a scale, always 0.1 kg, until there is 1 kg on it. It never ends (Ctrl+C). It has three weak points: the type, the condition of the loop, and the comparison with `==` in the last line. Repaired, it prints `10 portions, 1.0 kg` and `full: 1`. Save it as `ex3.c`.

```c file=ex3-starter.c starter
#include <stdio.h>

int main(void)
{
    float weight = 0.0F;
    int portions = 0;

    while (weight != 1.0F) {
        weight += 0.1F;
        portions++;
    }
    printf("%d portions, %.1f kg\n", portions, weight);
    printf("full: %d\n", weight == 1.0);
    return 0;
}
```

::: hint
Which type and which counting method would you choose?
:::

::: hint
Count the portions, and calculate the weight from them. For the last line, use a tolerance of a gram.
:::

::: solution
```c file=ex3.c
#include <stdio.h>

int main(void)
{
    double weight = 0.0;
    int portions = 0;

    while (portions < 10) {
        portions++;
        weight = portions * 0.1;
    }
    printf("%d portions, %.1f kg\n", portions, weight);
    printf("full: %d\n", weight > 1.0 - 0.001 && weight < 1.0 + 0.001);
    return 0;
}
```

```output for=ex3.c
10 portions, 1.0 kg
full: 1
```

You could also count in whole grams. Then there is no question at all.
:::
:::

::: exercise 4 From an empty file
Write a program `ex4.c` that works out the square root of a number without the library. The method is about 2000 years old. Begin with any guess, for example the number itself. Then make the guess better, again and again: `guess = (guess + number / guess) / 2`. Stop when the square of the guess is close enough to the number, with a relative tolerance of 1e-12.

Put it into a function `double square_root(double number)`, with an `assert` for numbers that are not above 0. `main` reads a number, checks it, and prints the result with 6 digits after the point:

```
Number: 2
1.414214
```

For a wrong input, or for a number that is not above 0, return 1.

::: hint
Why must you not wait until `guess * guess == number`?
:::

::: hint
The difference between `guess * guess` and `number` must be smaller than `number * 1e-12`. Remember that the difference can be negative.
:::

::: solution
```c file=ex4.c input="2\n"
#include <assert.h>
#include <stdio.h>

double magnitude(double x)
{
    return x < 0.0 ? -x : x;
}

double square_root(double number)
{
    double guess = number;

    assert(number > 0.0);
    while (magnitude(guess * guess - number) > number * 1e-12) {
        guess = (guess + number / guess) / 2.0;
    }
    return guess;
}

int main(void)
{
    double number = 0.0;

    assert(magnitude(square_root(9.0) - 3.0) < 1e-9);
    assert(magnitude(square_root(0.25) - 0.5) < 1e-9);

    printf("Number: ");
    if (scanf("%lf", &number) != 1 || !(number > 0.0 && number < 1e100)) {
        return 1;
    }
    printf("%.6f\n", square_root(number));
    return 0;
}
```

```output for=ex4.c
Number: 2
1.414214
```

```output for=ex4.c input="1000000\n"
Number: 1000000
1000.000000
```

```output for=ex4.c input="-4\n" exit=1
Number: -4
```
:::
:::

::: challenge 5 The index of Vancouver
Repeat the mistake of the stock exchange. The index begins at 1000. Each day has 2800 sales, and each changes the index: the first one multiplies it by 1.00001, the second one divides it by 1.00001, and so on in turn. So in truth, the index stays at 1000.

Write one program, `ex5.c`, that calculates it in two ways over 100 days. The first variable is calculated normally with `double`. The second one is cut off after the third digit behind the point, after each sale. For that, write a function `double cut3(double x)` with [a cast to `long long`](04-06-integer-types-and-limits.md). Print this, with your own values in place of the question marks:

```
normal: ????.???
cut:    ???.???
```

Then add a third variable, which is rounded after each sale and not cut, and print it as `rounded:`. How far are the second and the third one from 1000?

::: hint
To cut: multiply by 1000, turn it into a `long long`, and then divide by 1000.0.
:::

::: hint
To round, add 0.5 before the cast. For the trades, a loop from 0 to 279,999 is enough: `i % 2 == 0` tells you which kind of sale it is. (0 to 279,999, because 100 x 2800 is 280,000.)
:::

::: solution
```c file=ex5.c
#include <stdio.h>

enum { TRADES = 100 * 2800 };

const double factor = 1.00001;

double trade(double index, int number)
{
    return number % 2 == 0 ? index * factor : index / factor;
}

double cut3(double x)
{
    return (double)(long long)(x * 1000.0) / 1000.0;
}

double round3(double x)
{
    return (double)(long long)(x * 1000.0 + 0.5) / 1000.0;
}

int main(void)
{
    double normal = 1000.0;
    double cut = 1000.0;
    double rounded = 1000.0;

    for (int i = 0; i < TRADES; i++) {
        normal = trade(normal, i);
        cut = cut3(trade(cut, i));
        rounded = round3(trade(rounded, i));
    }

    printf("normal:  %.3f\n", normal);
    printf("cut:     %.3f\n", cut);
    printf("rounded: %.3f\n", rounded);
    return 0;
}
```

```output for=ex5.c
normal:  1000.000
cut:     900.000
rounded: 1000.000
```
:::
:::

## Quiz [Core]

```quiz
Q: What are the three parts of a floating-point number?
- [ ] The part before the point, the point, and the part after it :: The point is not stored. The exponent says where it is.
- [x] Sign, exponent and mantissa :: Yes. One bit, 11 bits and 52 bits in a `double`.
- [ ] Two whole numbers and a sign, as in a fraction :: 1/3 could then be stored exactly. It cannot.
why: Like the notation of scientists, only with powers of two.

Q: You add up a million values of about 0.1 in a `float`. What is to be expected?
- [x] A clearly visible error :: Yes. The larger the sum gets, the more digits of each new value fall off.
- [ ] An exact result, because the errors cancel each other out :: Partly, but not when a small value is added to a large sum.
- [ ] A crash :: Rounding never leads to a crash.
why: Seven digits are not enough for a sum that is a million times as large as its parts.

Q: How should you test whether a calculated `double` is 2.5?
- [x] Whether the distance from 2.5 is smaller than a tolerance that fits the task :: Yes.
- [ ] `x == 2.5` :: 2.5 itself is stored exactly, but a calculated value may miss it by a hair.
- [ ] `(int)x == 2` :: That is true for all values from 2.0 to 2.999.
why: The right question is "close enough?"

Q: Why did the index of Vancouver fall?
- [ ] A `double` cannot hold the number 1000 :: It holds it exactly.
- [ ] The program was too slow :: Speed had nothing to do with it.
- [x] Each result was cut and not rounded, so all errors went in the same direction :: Yes.
why: Errors in both directions mostly cancel. Errors in one direction add up.
```

## Summary [Core]

::: summary
- A floating-point number consists of a sign, an exponent (range) and a mantissa (precision).
- `float` has about 7 reliable digits, and `double` about 15. Use `double`.
- Each result is rounded to the nearest value. Subtracting nearly equal numbers makes old errors visible.
- Calculate from a counter in place of adding up, and count money in whole cents.
- Compare with a tolerance that fits the task.

| To do this | Write this |
|---|---|
| steps of 0.1 | `for (int i = 0; i <= 10; i++) { double x = i / 10.0; ... }` |
| are they close? | `distance(a, b) <= tolerance` |
| the same for all sizes (`larger` is the larger of the two, without its sign) | `distance(a, b) <= larger * 0.000001` |
| a literal of the type `float` | `0.1F` |
| print a `long double` | `%Lf` |
:::

What happens at the edges of this system: when a number becomes too large for the exponent, or when you divide by 0.0? Nothing crashes. In place of that, you get values that behave in very strange ways. The next chapter introduces them.
