# Strange floating point values

Can a value be different from itself? Look at the last `printf` of this program:

```c file=strange.c
#include <stdio.h>

int main(void)
{
    double zero = 0.0;
    double x = 1.0 / zero;
    double y = zero / zero;

    printf("%f\n", x);
    printf("%d\n", x > 1e300);
    printf("%d\n", y == y);
    return 0;
}
```

```output for=strange.c
inf
1
0
```

A division by zero, and nothing crashes. `x` is something called `inf`, and it is larger than everything else. And `y` is something so strange that it is not equal to itself: `y == y` gives 0, so "false".

These are not mistakes. The people who made the standard for floating-point numbers thought about them for years. These special values travel through a calculation, and at the end, you can see from them that something was wrong on the way. But only if you look for them. The program does not stop, and no message appears.

::: goals
- Say when infinity and NaN arise, and what they do
- Test for them, and stop them at the right place
- Know the smallest and largest values and the precision of a type from `float.h`
- Read a hexadecimal floating literal
:::

## Infinity [Core]

What should a `double` do with a result that is larger than 1.8 x 10^308? With an `int`, the behaviour would be undefined. The floating-point standard IEEE 754 has a value of its own for it: **infinity**. It is printed as `inf`, and there is a positive and a negative one.

It arises in two ways:

| Calculation | Result |
|---|---|
| a result that is too large: `1e308 * 10.0` | `inf` |
| a number above 0 divided by 0.0 | `inf` |
| a number below 0 divided by 0.0 | `-inf` |

With infinity, you can go on calculating, and mostly the results make sense:

```c file=infinity.c
#include <math.h>
#include <stdio.h>

int main(void)
{
    double inf = INFINITY;

    printf("%f\n", inf + 1.0);
    printf("%f\n", inf * -2.0);
    printf("%f\n", 100.0 / inf);
    printf("%d\n", inf > 1e308);
    printf("%d\n", inf == inf);
    return 0;
}
```

```output for=infinity.c
inf
-inf
0.000000
1
1
```

One more than infinite is still infinite. A cake divided among infinitely many people leaves nothing for each. The name `INFINITY` comes from the header `math.h`.

(All this holds for computers that follow IEEE 754, and that is practically all of them. The C standard itself leaves the division by 0.0 undefined unless the compiler promises to follow IEEE 754. GCC on a PC does.)

Remember the difference to whole numbers: `1 / 0` with `int`s is undefined behaviour and often stops the program. `1.0 / 0.0` gives `inf`.

## NaN: not a number [Core]

And what is 0.0 / 0.0? Is it 0, because the upper number is 0? Is it infinite, because you divide by 0? Is it 1, because both are the same? There is no sensible answer. For such cases, there is the value **NaN**, short for "not a number":

| Calculation | Why there is no answer |
|---|---|
| `0.0 / 0.0` | 6 / 2 is 3, because 3 x 2 is 6. But *every* number x 0 is 0, so every number would be right |
| `inf - inf` | `inf` only says "too large". Nobody knows how large the two numbers really were, so nobody knows the difference |
| `0.0 * inf` | 0 times anything is 0, but `inf` times anything is `inf`. Both cannot be true |
| the square root of a negative number | no number gives a negative result when it is multiplied by itself |

NaN has two properties that you must know.

**1. It is contagious.** Every calculation in which a NaN takes part gives NaN again. That is on purpose. If one of a thousand measurements is NaN, the average is NaN as well, and you notice that something was wrong.

**2. It is not equal to anything, not even to itself.** Every comparison with it is false: `<`, `>`, `<=`, `>=` and `==`. Only `!=` is true.

(In the program, `NAN` is a name from `math.h` for this value. `isnan(...)` asks "is it NaN?". More about it in a moment.)

```c file=nan.c
#include <math.h>
#include <stdio.h>

int main(void)
{
    double x = NAN;

    printf("%d %d %d\n", x < 1.0, x >= 1.0, x == x);
    printf("%d\n", x != x);
    printf("%d\n", isnan(x + 100.0) != 0);
    return 0;
}
```

```output for=nan.c
0 0 0
1
1
```

The first line is the dangerous one. `x` is not less than 1, *and* it is not at least 1. With normal numbers, one of the two is always true. So an `if` and its `else` can have a surprising effect:

```c file=else-trap.c broken
#include <math.h>
#include <stdio.h>

int main(void)
{
    double temperature = NAN;    /* the sensor is broken */

    if (temperature < 20.0) {
        printf("Heating on.\n");
    } else {
        printf("Warm enough.\n");
    }
    return 0;
}
```

```output for=else-trap.c
Warm enough.
```

The program believes that it is warm, although it knows nothing at all. The `else` catches everything that is "not less", and that includes "no idea".

::: mental-model A note that says "unknown"
In a list of measurements, somebody has written "unknown" on one line. If you want the sum, the honest answer is: unknown. Is this value larger than 20? One cannot say yes. Is it smaller? One cannot say yes to that either. Are two values that are both "unknown" equal? Nobody knows, so also not yes. In C, `==` means "yes, they are equal", and `!=` is simply the opposite of its answer.

**Where this breaks down:** a person who reads "unknown" stops and asks. A program goes on calculating, and passes the note on. If nobody looks at the end, it drives a motor with it.
:::

```quiz
Q: `x` is NaN. Which condition is true?
- [ ] `x < 0.0 || x >= 0.0` :: Both parts are false, although for each normal number, one of them is true.
- [x] `!(x >= 0.0)` :: Yes. The comparison is false, and the `!` turns it round.
- [ ] `x == NAN` :: Every comparison with `==` is false, also between two NaNs.
why: All comparisons are false, except `!=`. A `!` in front turns that into true.
```

## Recognise and stop them [Core]

The header `math.h` has three names for testing. They hand back 0 for "no", and any other number for "yes":

| Test | True for |
|---|---|
| `isnan(x)` | NaN |
| `isinf(x)` | positive and negative infinity |
| `isfinite(x)` | all other values, so every real number, also 0 |

`isfinite` is the most useful one. It says: "this is a number that I can use."

And where do you test? At the same place as [in the last chapters](04-09-safe-conversions.md): **where values come in, and before a value leaves the calculation**, that is, before you store it, show it or control something with it.

```c file=average.c
#include <assert.h>
#include <math.h>
#include <stdbool.h>
#include <stdio.h>

bool is_plausible(double celsius)
{
    return celsius > -50.0 && celsius < 100.0;
}

int main(void)
{
    double total = 0.0;
    int count = 0;

    assert(!is_plausible(NAN));
    assert(!is_plausible(INFINITY));

    for (int i = 0; i < 4; i++) {
        double value = i == 2 ? NAN : 20.0 + i;

        if (is_plausible(value)) {
            total += value;
            count++;
        } else {
            printf("measurement %d is not usable\n", i);
        }
    }

    double average = count > 0 ? total / count : NAN;

    if (isfinite(average)) {
        printf("average: %.2f\n", average);
    } else {
        printf("no data\n");
    }
    return 0;
}
```

```output for=average.c
measurement 2 is not usable
average: 21.33
```

Look at `is_plausible`. It asks for what is *allowed*. So it answers "no" for NaN and for both infinities, without naming them. Suppose that you had asked for what is forbidden: `!(celsius < -50.0 || celsius > 100.0)`. With NaN, both comparisons are false, so the `||` is false, and the `!` makes it true. The NaN would have been accepted. That is the reason for the rule "ask for what is allowed".

The line with `double average = ...` shows a second, useful side: if no value was usable, `average` gets NaN *on purpose*. It means "there is no result". A function can hand it back in the same way. Unlike -1 or 0, it can never be confused with a real value.

```flow alt="A value comes in. Is it inside the allowed range? If yes, calculate with it. If no, report it and leave it out. NaN and infinity are never inside."
A value comes in: 21.5, NaN, `inf` or 900 -> Is it inside of the allowed range? -yes-> Calculate with it: 21.5 [good]
Is it inside of the allowed range? -no-> Report it, and do not use it: NaN, `inf`, 900 [bad]
```

::: in-firmware NaN and the motor
A program that controls a motor runs in a loop, many times a second: measure the speed, compare it with the wanted speed, and change the power a little. Each round uses values from the round before. If a single NaN gets in, it stays for ever: everything that is calculated from it is NaN again. When it is finally converted into a whole number for the motor, the behaviour is undefined. So such a program always tests what it has measured, limits the power to the allowed range, and has a plan for "no valid measurement": stop the motor, and give an alarm.
:::

## The limits: float.h [Core]

What `limits.h` is for whole numbers, `float.h` is for floating-point numbers. These are the names you may need:

```c file=limits.c
#include <float.h>
#include <stdio.h>

int main(void)
{
    printf("reliable digits:  float %d, double %d\n", FLT_DIG, DBL_DIG);
    printf("largest value:    float %e, double %e\n", FLT_MAX, DBL_MAX);
    printf("smallest normal:  float %e, double %e\n", FLT_MIN, DBL_MIN);
    printf("step above 1.0:   float %e, double %e\n", FLT_EPSILON, DBL_EPSILON);
    return 0;
}
```

```output for=limits.c
reliable digits:  float 6, double 15
largest value:    float 3.402823e+38, double 1.797693e+308
smallest normal:  float 1.175494e-38, double 2.225074e-308
step above 1.0:   float 1.192093e-07, double 2.220446e-16
```

`%e` prints a number with an exponent: `1.797693e+308` is 1.797693 x 10^308.

| Name | Meaning |
|---|---|
| `DBL_DIG` | 15: a decimal number with up to 15 digits can be stored in a `double` and printed again without any change. For a `float`, 6 digits are guaranteed |
| `DBL_MAX` | the largest finite value |
| `DBL_MIN` | the smallest *positive* value with full precision |
| `DBL_EPSILON` | the distance from 1.0 to the next larger number |

Two of these names mislead people. `DBL_MIN` is not the most negative number. (That is `-DBL_MAX`.) And `DBL_EPSILON` is not a general tolerance. It is the distance between two neighbouring values *near 1.0*, so between two marks on the ruler from the last chapter. For values around 1000, it is much too small, and for values around 0.000001, much too large.

But it is good for relative comparisons, as in [the last chapter](04-13-how-floating-point-works.md). There, you allowed a millionth of the larger number. With `DBL_EPSILON`, you can say it more exactly:

- One rounding error is at most `larger * DBL_EPSILON / 2`.
- After ten additions, there can be ten such errors. So allow about `larger * 10.0 * DBL_EPSILON`.

The whole test is then `magnitude(a - b) <= larger * 10.0 * DBL_EPSILON`, with the function `magnitude` from the last chapter, which takes away the minus sign.

## Mistakes everyone makes [Core]

::: mistake Comparing with NAN
```c file=compare-nan.c broken
#include <math.h>
#include <stdio.h>

int main(void)
{
    double x = NAN;

    if (x == NAN) {
        printf("not a number\n");
    } else {
        printf("everything is fine\n");
    }
    return 0;
}
```

```output for=compare-nan.c
everything is fine
```

**What you see:** "everything is fine", for a value that is NaN. There is no warning.

**Why:** `==` is false as soon as a NaN takes part.

**Fixed:** `if (isnan(x))`

**How to avoid it:** never compare with `NAN`. Use `isnan`. Or ask the other way round, `if (!isfinite(x))`. That also finds infinity.
:::

::: mistake Looking for the largest value with NaN in the data
```c file=max-nan.c broken
#include <math.h>
#include <stdio.h>

int main(void)
{
    double largest = NAN;

    for (int i = 1; i <= 5; i++) {
        double value = i * 1.5;

        if (value > largest) {
            largest = value;
        }
    }
    printf("found: %d\n", isfinite(largest) != 0);
    return 0;
}
```

```output for=max-nan.c
found: 0
```

**What you see:** no value is found, although there are five.

**Why:** the first value was NaN. Every comparison with it is false, so it is never replaced. (If the NaN came later, it would be ignored. The result depends on the order.)

**Fixed:** leave out the values that are not finite, and compare only the others. As a start value, `-INFINITY` is good: every real number is larger.

**How to avoid it:** check each value when it comes in. Then all later calculations are safe.
:::

Some shorter ones:

- **`isnan(x) == 1`.** Any number except 0 means yes. Write `if (isnan(x))`.
- **Using `isnan` together with `-ffast-math`.** Some people use this option to make programs faster. But it tells GCC that NaN and infinity never occur. Then `isnan` may always say "no".
- **`x / y` with a check for `y == 0.0` only.** If `y` is tiny, the result can still become infinite. Test the result with `isfinite`.
- **Printing `nan` for the user.** Turn it into a sentence that people understand.

::: wondering
**Why does `printf` sometimes show `-nan`?** A NaN has a sign bit as well, but it means nothing. Which one you get depends on the processor. Treat both the same.

**Is there also a negative zero?** Yes, because the sign has a bit of its own. `-0.0 == 0.0` is true, but the sign bit is different, and a division looks at the sign: `1.0 / -0.0` is `-inf`. It arises, for example, when a tiny negative number is rounded to 0. It is hardly ever important. If `printf` shows `-0.0`, this is the reason.

**Can the user type these values?** Yes! `scanf` with `%lf` accepts the words `nan` and `inf`. That is one more reason to ask for what is allowed.
:::

::: tip Follow the first one
If a program prints `nan` at the end, do not search at the end. NaN is contagious, so look for the place where it appeared *first*. Put `assert(isfinite(x));` after each step, and the program will show you the place itself.
:::

::: bug-story When the processor calculated wrongly
In 1994, the mathematician Thomas Nicely was working on a question about prime numbers. For that, he had to add up very many small fractions. To be sure, he calculated the same sum in two ways, and on different computers. The results on one of them did not agree with the others. For months, he looked for the mistake: in his program, in the compiler, in the computer. In the end, only one suspect was left: the new Pentium processor, made by Intel. For certain numbers, its division was
wrong. For example:

| 4,195,835 divided by 3,145,727 | |
|---|---|
| the right result | 1.33382 |
| what the processor gave | 1.33374 |

The reason: for dividing, the processor used a table inside the chip, a little like the multiplication table from school. In this table, a few entries were missing. Intel first said that this did not matter for most people. That made many people angry, and the newspapers wrote about it. So Intel exchanged the processors for everybody who asked. That cost 475 million dollars.

In nearly all cases, the mistake is in your own program. But Nicely had calculated the result in two ways. That is why he noticed the mistake at all, and he did not stop until he knew the reason. That is a good habit for you, too: if a result is important, calculate it in a second way.
:::

## Subnormal numbers [Deeper]

What comes between `DBL_MIN` and 0? For a normal number, the point is moved until the first digit is a 1, and the exponent notes how far. But the exponent has a smallest value, and `DBL_MIN` has reached it. For anything smaller, the point cannot be moved any further. So the digits begin with zeros. These are called **subnormal** numbers. They have fewer and fewer reliable digits, the closer they come to 0:

```c file=subnormal.c
#include <float.h>
#include <stdio.h>

int main(void)
{
    double x = DBL_MIN;
    int steps = 0;

    while (x > 0.0) {
        x /= 2.0;
        steps++;
    }
    printf("%d halvings until 0\n", steps);
    printf("%e\n", DBL_MIN / 4503599627370496.0);
    return 0;
}
```

```output for=subnormal.c
53 halvings until 0
4.940656e-324
```

The mantissa has 52 bits behind the point, and each halving moves the 1 one place to the right. After 52 halvings, it stands in the last place. The 53rd gives 0. The last line shows the smallest positive `double` of all. (4503599627370496 is 2 to the power of 52.) If a result is so small that it loses digits or becomes 0, that is called *underflow*.

Thanks to these numbers, for two finite numbers, `a - b` is 0 only if `a` and `b` are really equal. So after the test `if (a != b)`, you can be sure that `1.0 / (a - b)` is not a division by zero. (The result may still be too large, and then it is `inf`.) Without them, the difference of two tiny numbers could be rounded to 0.

On some processors, calculations with subnormal numbers are much slower. In programs for sound, one therefore sometimes switches them off, and the processor takes 0 in their place.

## Hexadecimal floating literals [Expert]

If you write `0.1`, something slightly different is stored. In hex, every value can be written exactly. C has a form for it: first a hex number, which may have digits after the point, then a `p`, and then the exponent of 2, written in decimal. The first hex digit after the point counts sixteenths. `printf` prints a value in this form with `%a`:

```c file=hexfloat.c
#include <stdio.h>

int main(void)
{
    printf("%a\n", 1.0);
    printf("%a\n", 6.5);
    printf("%a\n", 0.1);
    printf("%.1f\n", 0x1.8p3);
    return 0;
}
```

```output for=hexfloat.c
0x1p+0
0x1.ap+2
0x1.999999999999ap-4
12.0
```

The first line, `0x1p+0`, is 1 x 2 to the power of 0, so 1. `0x1.ap+2` means: the hex number 1.a, or 1 + 10/16, multiplied by 2 to the power of 2. That is 1.625 x 4 = 6.5. In the same way, `0x1.8p3` is (1 + 8/16) x 8 = 12. And in the third line, you can see that 0.1 has no end in binary: the 9 comes again and again, and a hex 9 is `1001`. At the end, you see how the last digit was rounded up to `a`.

`%a` and such literals are used where exactly the same bits must arrive: in tables of mathematical libraries, in tests, and for storing values as text without any loss. If you want to use decimal digits for that, you need 17 for a `double`. (This is the other direction from the 15 above. 15 digits always *fit into* a `double`. But to tell two neighbouring `double`s apart, you sometimes need 17.) `float.h` calls this number `DBL_DECIMAL_DIG`.

Two more facts, only so that you have heard of them. A compiler that promises to follow IEEE 754 completely defines the name `__STDC_IEC_559__`, and the details are in an appendix of the C standard, Annex F. And the header `fenv.h` allows you to ask whether a division by zero, an overflow or an inexact result has occurred since the last check. The processor keeps notes of that. It is in [Part 10](10-11-rare-numeric-headers.md).

## Exercises [Core]

Save your answers in `my-work/04-14/`, and check them from there with
`python3 ../../tools/try.py 04-14 1`.

::: exercise 1 Predict, then change
Which lines print 1?

```c file=ex1-start.c
#include <math.h>
#include <stdio.h>

int main(void)
{
    double x = NAN;
    double y = INFINITY;

    printf("%d\n", x == x);
    printf("%d\n", y == y);
    printf("%d\n", y > 1e308);
    printf("%d\n", x > y || x < y);
    printf("%d\n", isfinite(x + y) != 0);
    return 0;
}
```

```output for=ex1-start.c predict
0
1
1
0
0
```

Save it as `ex1.c`, and change the values of both variables, so that all lines print 1, except the third one.

::: hint
Which kind of value takes part in every line that prints 0?
:::

::: hint
The last line needs a finite sum, so neither of the two may be special. And for the fourth line, they have to be different.
:::

::: solution
```c file=ex1.c
#include <math.h>
#include <stdio.h>

int main(void)
{
    double x = 1.0;
    double y = 2.0;

    printf("%d\n", x == x);
    printf("%d\n", y == y);
    printf("%d\n", y > 1e308);
    printf("%d\n", x > y || x < y);
    printf("%d\n", isfinite(x + y) != 0);
    return 0;
}
```

```output for=ex1.c
1
1
0
1
1
```
:::
:::

::: exercise 2 Complete the safe division
`safe_divide` should hand back `a` divided by `b`, or the value `otherwise` if the result is not a finite number, for whatever reason. Save the program as `ex2.c` and complete the function.

```c file=ex2-starter.c starter
#include <assert.h>
#include <math.h>
#include <stdio.h>

double safe_divide(double a, double b, double otherwise)
{
    return otherwise;
}

int main(void)
{
    assert(safe_divide(10.0, 4.0, -1.0) == 2.5);
    assert(safe_divide(10.0, 0.0, -1.0) == -1.0);
    assert(safe_divide(0.0, 0.0, -1.0) == -1.0);
    assert(safe_divide(1e300, 1e-300, 0.0) == 0.0);
    assert(safe_divide(NAN, 2.0, 7.0) == 7.0);
    printf("All tests passed.\n");
    return 0;
}
```

::: hint
A test for `b == 0.0` is not enough. Look at the fourth `assert`.
:::

::: hint
Divide first, and then test the *result*. With `double`s, that is allowed.
:::

::: solution
```c file=ex2.c
#include <assert.h>
#include <math.h>
#include <stdio.h>

double safe_divide(double a, double b, double otherwise)
{
    double quotient = a / b;

    return isfinite(quotient) ? quotient : otherwise;
}

int main(void)
{
    assert(safe_divide(10.0, 4.0, -1.0) == 2.5);
    assert(safe_divide(10.0, 0.0, -1.0) == -1.0);
    assert(safe_divide(0.0, 0.0, -1.0) == -1.0);
    assert(safe_divide(1e300, 1e-300, 0.0) == 0.0);
    assert(safe_divide(NAN, 2.0, 7.0) == 7.0);
    printf("All tests passed.\n");
    return 0;
}
```

```output for=ex2.c
All tests passed.
```

With whole numbers, you must check *before* the division. With floating-point numbers, you may also check afterwards.
:::
:::

::: exercise 3 Repair the wind meter
This program should print the highest wind speed of the measurements 12.5, NaN, 30.0 and 18.0, and the message about the unusable one:

```
measurement 1 is not usable
highest: 30.0
```

It has three mistakes. Save it as `ex3.c`.

```c file=ex3-starter.c starter
#include <float.h>
#include <math.h>
#include <stdio.h>

double measure(int i)
{
    switch (i) {
    case 0:
        return 12.5;
    case 1:
        return NAN;
    case 2:
        return 30.0;
    default:
        return 18.0;
    }
}

int main(void)
{
    double highest = NAN;

    for (int i = 0; i < 4; i++) {
        double value = measure(i);

        if (value == NAN) {
            printf("measurement %d is not usable\n", i);
        }
        if (value < highest) {
            highest = value;
        }
    }
    printf("highest: %.1f\n", highest);
    return 0;
}
```

::: hint
Two of the mistakes have to do with comparisons with NaN, and one is an ordinary one.
:::

::: hint
Which start value is smaller than every real number? And should an unusable value be compared at all?
:::

::: solution
```c file=ex3.c
#include <math.h>
#include <stdio.h>

double measure(int i)
{
    switch (i) {
    case 0:
        return 12.5;
    case 1:
        return NAN;
    case 2:
        return 30.0;
    default:
        return 18.0;
    }
}

int main(void)
{
    double highest = -INFINITY;

    for (int i = 0; i < 4; i++) {
        double value = measure(i);

        if (!isfinite(value)) {
            printf("measurement %d is not usable\n", i);
        } else if (value > highest) {
            highest = value;
        }
    }
    printf("highest: %.1f\n", highest);
    return 0;
}
```

```output for=ex3.c
measurement 1 is not usable
highest: 30.0
```
:::
:::

::: exercise 4 From an empty file
Write a program `ex4.c` that reads a distance in kilometres and a time in hours, and prints the average speed. The user may type anything that `scanf` accepts, also `nan`, `inf` or 0. Use a function `double speed(double km, double hours)`. It hands back NaN if the distance is negative, if the time is not above 0, or if one of the two is not finite.

```
Distance and time: 150 2.5
60.0 km/h
```

If there is no result, print `No result.` and return 1. Do the same if the input does not consist of two numbers.

::: hint
Write the condition for the *allowed* values, and calculate only there. Everything else gets NaN.
:::

::: hint
`km >= 0.0 && hours > 0.0` is false for NaN, but not for infinity. What else do you need?
:::

::: solution
```c file=ex4.c input="150 2.5\n"
#include <assert.h>
#include <math.h>
#include <stdio.h>

double speed(double km, double hours)
{
    if (isfinite(km) && isfinite(hours) && km >= 0.0 && hours > 0.0) {
        return km / hours;
    }
    return NAN;
}

void test_speed(void)
{
    assert(speed(150.0, 2.5) == 60.0);
    assert(speed(0.0, 1.0) == 0.0);
    assert(isnan(speed(10.0, 0.0)));
    assert(isnan(speed(-1.0, 1.0)));
    assert(isnan(speed(INFINITY, 1.0)));
    assert(isnan(speed(1.0, NAN)));
}

int main(void)
{
    double km = 0.0;
    double hours = 0.0;

    test_speed();

    printf("Distance and time: ");
    if (scanf("%lf %lf", &km, &hours) != 2 || !isfinite(speed(km, hours))) {
        printf("No result.\n");
        return 1;
    }
    printf("%.1f km/h\n", speed(km, hours));
    return 0;
}
```

```output for=ex4.c
Distance and time: 150 2.5
60.0 km/h
```

```output for=ex4.c input="100 0\n" exit=1
Distance and time: 100 0
No result.
```

```output for=ex4.c input="nan 5\n" exit=1
Distance and time: nan 5
No result.
```

```output for=ex4.c input="inf 5\n" exit=1
Distance and time: inf 5
No result.
```
:::
:::

::: challenge 5 Find epsilon yourself
How far apart are the marks of a `double` at a given place? Write a function `double gap(double x)` for positive `x`. It hands back the distance from `x` to the next larger `double`. This distance is always a power of two. So begin with a large power of two as the step, and halve it again and again. Stop when half of the step no longer changes `x` when it is added. (Think of [the loop with a condition at the top](03-05-repeating-with-while.md).)

Check it with `assert(gap(1.0) == DBL_EPSILON)`. Then print the gap at 1, at 1000, at 1e15 and at 1e16, each on a line of its own with `%g`, a format that chooses the shortest form by itself:

```
at 1: 2.22045e-16
at 1000: 1.13687e-13
at 1e+15: 0.125
at 1e+16: 2
```

::: hint
Begin with a step that is as large as `x` or larger, but a power of two. As long as `x + step / 2` is still larger than `x`, halve the step.
:::

::: hint
To get a power of two that is large enough, begin with 1.0 and double it until it is at least `x`. The condition of the second loop is `x + step / 2.0 > x`. With half a step, the exact sum lies in the middle between two values. For our four numbers, it is rounded back to `x`, and the loop ends with the right step.
:::

::: solution
```c file=ex5.c
#include <assert.h>
#include <float.h>
#include <stdio.h>

double gap(double x)
{
    double step = 1.0;

    assert(x > 0.0);
    while (step < x) {
        step *= 2.0;
    }
    while (x + step / 2.0 > x) {
        step /= 2.0;
    }
    return step;
}

void show(double x)
{
    printf("at %g: %g\n", x, gap(x));
}

int main(void)
{
    assert(gap(1.0) == DBL_EPSILON);

    show(1.0);
    show(1000.0);
    show(1e15);
    show(1e16);
    return 0;
}
```

```output for=ex5.c
at 1: 2.22045e-16
at 1000: 1.13687e-13
at 1e+15: 0.125
at 1e+16: 2
```
:::
:::

## Quiz [Core]

```quiz
Q: What is `5.0 / 0.0` on a usual computer?
- [x] `inf` :: Yes. A positive number divided by zero gives infinity.
- [ ] A crash :: That happens with whole numbers on many PCs.
- [ ] NaN :: That is the result of `0.0 / 0.0`.
why: Too large to be written: infinity. No sensible answer at all: NaN.

Q: How do you test whether `x` is a usable number?
- [ ] `x != NAN` :: This is true for *every* value, also for NaN.
- [ ] `x == x` :: This finds NaN, but infinity passes the test. And no reader understands it.
- [x] `isfinite(x)` :: Yes. It is false for NaN and for both infinities.
why: Ask for what is allowed, and use the ready-made names.

Q: An average of 1000 measurements is `nan`. What happened?
- [ ] One of them was 0 :: Zero is a normal number, and it does no harm in a sum.
- [ ] The rounding errors were too large :: Rounding errors never make a NaN out of normal numbers.
- [x] At least one of them was NaN, or no value was counted at all, and 0.0 was divided by 0 :: Yes. A single NaN is enough.
why: NaN passes itself on to every result.

Q: What does `DBL_MIN` mean?
- [x] The smallest positive value with full precision :: Yes, about 2.2 x 10^-308.
- [ ] The most negative `double` :: That is `-DBL_MAX`.
- [ ] The smallest difference between two `double`s :: That depends on the size of the numbers.
why: The name is different from `INT_MIN`, which really is the most negative value.
```

## Summary [Core]

::: summary
- A floating-point result that is too large becomes infinity. A result without a sensible answer becomes NaN.
- NaN passes itself on. Every comparison with it is false, except `!=`.
- Test with `isfinite`, `isnan` and `isinf`, never with `== NAN`.
- Ask for the allowed range. Then special values are refused by themselves.
- `float.h` has the limits and the precision of the types.

| To do this | Write this |
|---|---|
| is it a usable number? | `if (isfinite(x))` |
| "no result" as a value | `return NAN;` |
| start value for a search for the largest | `double largest = -INFINITY;` |
| print with an exponent | `%e`, or `%g` for the shortest form |
| find the place of the first NaN | `assert(isfinite(x));` after each step |
:::

With this, you know the insides of all number types. One question is left for this part. You know *what* is stored, and now it is about *how long*: which variables live only for a moment, which ones for the whole program, and how a function can remember something.
