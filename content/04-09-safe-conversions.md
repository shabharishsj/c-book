# Safe conversions

On 4 June 1996, Europe's new rocket, Ariane 5, took off for the first time. After 37 seconds, it left its course, broke apart and was blown up by its own safety system. There were no people on board, but four satellites were lost, and the work of years.

The investigators found the cause in one line of the software:

```flow alt="A computer in the rocket measured its sideways speed, a double. The program converted this number into a signed integer with 16 bits. Does the number fit, is it at most 32767? In the older Ariane 4, always yes. In Ariane 5, which was faster: no. The computer reported an error and switched itself off. The rocket no longer knew its position, and left its course."
A computer in the rocket measured the speed to the side, as a `double` -> The program converted it into an integer with 16 bits -> At most 32,767? -yes-> All is well: so it always was in the older Ariane 4 [good]
At most 32,767? -no-> Ariane 5 was faster: an error -> The computer switched itself off -> The rocket no longer knew where it was flying [bad]
```

The software came from the older rocket, Ariane 4, and nobody had tested it with the numbers of the new one.

The most bitter detail: the engineers had known that such conversions are dangerous. The program had seven of them. For four, the engineers had added a check. For the other three, they had written down why the number could never become too large. One of these three was the number for the sideways speed. And for the old rocket, they were right.

This chapter shows you how to protect *all* conversions.

::: goals
- Check whether a value fits before you convert it
- Convert a `double` to a whole number safely, and round it correctly
- Avoid the best-known traps with unsigned numbers
- Decide what your program should do if a value does not fit
:::

## Check first, then convert [Core]

You know from [the last chapter](04-08-integer-conversions.md) what happens if a value does not fit: it goes round the circle, or the behaviour depends on the compiler, or it is undefined. Afterwards, nobody can tell from the result that something went wrong. 44 looks like a perfectly normal number.

So the check has to come *before* the conversion, in the type in which the value still is right:

```c file=to-uint8.c
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

bool fits_uint8(int value)
{
    return value >= 0 && value <= UINT8_MAX;
}

int main(void)
{
    int reading = 300;

    if (fits_uint8(reading)) {
        uint8_t stored = (uint8_t)reading;
        printf("stored: %d\n", stored);
    } else {
        printf("%d does not fit.\n", reading);
    }
    return 0;
}
```

```output for=to-uint8.c
300 does not fit.
```

The pattern is always the same: **compare with the smallest and the largest value of the target type, and only then convert, with a cast.** After the check, the cast is honest. It says: "I know that it fits."

```flow alt="A value in the large type. Is it at least the smallest and at most the largest value of the small type? If yes, convert with a cast. If no, decide what to do."
A value in the large type -> At least the smallest value of the new type? -no-> It does not fit: do not convert
At least the smallest value of the new type? -yes-> At most the largest value of the new type? -no-> It does not fit: do not convert
At most the largest value of the new type? -yes-> Convert it with a cast [good]
```

The names for the limits are in `limits.h` (`INT_MIN`, `INT_MAX`) and in `stdint.h` (`INT16_MIN`, `UINT8_MAX` and so on).

### What if it does not fit?

The check is the easy part. The more important question is what comes after it. There is no answer that is always right, but there are three usual ones:

| Answer | When to choose it | Example |
|---|---|---|
| **refuse** it: message, error value | the value is an input, or it is plainly wrong | an age of 900 |
| **limit** it to the smallest or largest value | "too much" means the same as "the maximum" | brightness, volume, motor power |
| **stop** with `assert` | it cannot happen unless the program has a mistake | a month that your own loop has counted wrongly |

What is hardly ever right is going on as if nothing had happened. But giving up completely can be just as bad. In the Ariane, there was no code for this one error, and for all such errors, the rule was: report it, and switch the computer off. The engineers had thought of broken *devices*. If one computer breaks, a second one is ready to take over. But this was a mistake in the *software*. Both computers were running all the time, with the same software and the same numbers. So the second one had switched itself off for the same reason, a moment before. Nobody was left to take over.

::: mental-model A guard at the gate
At the entrance to a small room stands a guard with a list: "from 0 to 255". The guard looks at each number *before* it goes in. Inside, nobody has to check any more, because only numbers that fit can be there.

If you look only inside the room, it is too late. A number that did not fit has been squeezed until it did, and it looks like all the others.

**Where this breaks down:** a real guard would also stop somebody who climbs in through the window. In C, a value can get into a small type at every assignment, also where there is no guard. `-Wconversion` shows you these places.
:::

## From double to a whole number [Core]

This is the conversion of the Ariane, and it has two problems at once: the size and the part after the point.

**The size.** If the whole part does not fit into the new type, the behaviour is undefined. Not even "some value" is guaranteed. So check first, and check with `double`s:

```c file=double-to-int.c
#include <assert.h>
#include <limits.h>
#include <stdbool.h>
#include <stdio.h>

/* Is the value inside the range of an int? */
bool fits_int(double value)
{
    return value > INT_MIN - 1.0 && value < INT_MAX + 1.0;
}

int main(void)
{
    assert(fits_int(0.0));
    assert(fits_int(2147483647.0));
    assert(fits_int(2147483647.9));
    assert(!fits_int(2147483648.0));
    assert(!fits_int(3e10));
    assert(!fits_int(-3e10));

    double speed = 3e10;
    if (fits_int(speed)) {
        printf("%d\n", (int)speed);
    } else {
        printf("too large: %.0f\n", speed);
    }
    return 0;
}
```

```output for=double-to-int.c
too large: 30000000000
```

Why `INT_MAX + 1.0` and not `value <= INT_MAX`? Because 2147483647.9 also fits: the part after the point is cut off. The `1.0` makes sure that the addition is done with `double`s. `INT_MAX + 1` would be an overflow. At the lower end, it is the same: -2147483648.9 is cut off to -2147483648, and that is the smallest `int`. (`3e10` is a 3 with the point moved 10 places to the right, so 30,000,000,000.)

There is one more kind of value to think of. A `double` can also hold special values such as "infinity" and "not a number". For both, `fits_int` gives false. Infinity is simply larger than `INT_MAX`. With "not a number", *every* comparison is false, so it is never in the range. Now suppose that somebody asks the other way round: `if (value < INT_MIN || value > INT_MAX)`, then refuse it, else convert it. With "not a number", both comparisons are false again. So it is not refused, and it gets converted. [04-14](04-14-strange-floating-point-values.md) tells you more about it. So always **ask for what is allowed, not for what is forbidden.**

**The part after the point.** A conversion cuts it off. You know the trick to round a positive number, `(int)(x + 0.5)`. For negative numbers, it goes wrong:

```c file=rounding.c
#include <assert.h>
#include <stdio.h>

int round_to_int(double value)
{
    return (int)(value < 0.0 ? value - 0.5 : value + 0.5);
}

int main(void)
{
    printf("%d\n", (int)(-2.7 + 0.5));
    printf("%d\n", round_to_int(-2.7));
    assert(round_to_int(2.4) == 2);
    assert(round_to_int(2.5) == 3);
    assert(round_to_int(-2.4) == -2);
    assert(round_to_int(-2.5) == -3);
    assert(round_to_int(0.0) == 0);
    return 0;
}
```

```output for=rounding.c
-2
-3
```

-2.7 plus 0.5 is -2.2, and cut off, that is -2. But the nearest whole number is -3. For negative values, you have to *subtract* 0.5.

`round_to_int` itself does not check the range. If you need both, round *first*, still as a `double`: `double rounded = value + 0.5;` for a value that is not negative. Then check with `fits_int(rounded)`, and only then convert `rounded`, which cuts off the rest. The other way round, 2147483647.9 would pass the check, and the 0.5 would push it over the edge. (The library has functions for this, such as `lround`. They come in [Part 10](10-04-math.md).)

```quiz
Q: `double x = 70000.0; int16_t y = (int16_t)x;` What can you say about `y`?
- [x] Nothing. The behaviour is undefined :: Yes. The value does not fit, so it has to be checked first.
- [ ] It is 4464, because the lowest 16 bits remain :: That is what GCC does between whole number types. For a `double`, C promises nothing.
- [ ] It is 32767, the largest value :: Some processors do that, and others do not.
why: From floating point to a whole number type, "does not fit" means undefined behaviour.
```

## Traps with unsigned numbers [Core]

You have met them one by one. Here they are together, because they have the same root: **an unsigned type has no negative numbers, and near 0, that hurts.**

| Trap | What happens | Better |
|---|---|---|
| `for (unsigned i = n - 1; i >= 0; i--)` | never ends | `int`, or `for (unsigned i = n; i-- > 0; )` |
| `if (a - b > 0)` | true for every `a` that is not equal to `b` | `if (a > b)` |
| `if (count - 1 < limit)` with `count` equal to 0 | `count - 1` is enormous | ask first whether `count` is 0 |
| `int` compared with `unsigned` | negative values become enormous | make both signed: declare both as `int` |
| `unsigned x = -1;` | the largest value, and no warning | only if you mean that |

Why does one use unsigned types at all? Because sometimes you have no choice. `sizeof` and many functions of the library hand back a `size_t`, and that is unsigned. Then it is best to follow two rules:

1. **Do not mix.** Decide for each calculation whether it is signed or unsigned, and convert at *one* place.
2. **Never subtract** without having checked that the first number is not smaller than the second.

```c file=unsigned-safe.c
#include <assert.h>
#include <stdio.h>

/* How far are two unsigned numbers apart? */
unsigned int distance(unsigned int a, unsigned int b)
{
    return a > b ? a - b : b - a;
}

int main(void)
{
    assert(distance(7, 10) == 3);
    assert(distance(10, 7) == 3);
    assert(distance(5, 5) == 0);

    for (unsigned int i = 3; i-- > 0; ) {
        printf("%u ", i);
    }
    printf("\n");
    return 0;
}
```

```output for=unsigned-safe.c
2 1 0
```

The loop looks unusual, but it is a well-known pattern for counting down with an unsigned number. There is nothing behind the second semicolon, because the condition itself makes `i` smaller. `i-- > 0` does two things: it compares the *old* value with 0, and then it subtracts 1. All of that happens before the body runs:

```layers alt="The four tests of the condition. The old value 3 is above 0, and the body sees 2. The old value 2: the body sees 1. The old value 1: the body sees 0. The old value 0 is not above 0, and the loop ends."
Compared: is it above 0? | 3 | 2 | 1 | 0
Answer | yes | yes | yes | no
The body sees | 2 | 1 | 0 | the loop ends
```

At the end, 1 is subtracted from 0 once more, and `i` goes round to the largest value. That does no harm, because `i` ends with the loop.

## Conversions at the edge of the program [Core]

Where do values that do not fit come from? Nearly always from *outside*: from a user, a file, a sensor, another device. Inside your program, you decide yourself how large the numbers are.

That gives you a clear plan. **Check every value at the moment when it comes in, and convert it there into the type that you want to use. After that, trust it.** Here is a complete function for a sensor:

```c file=sensor.c
#include <assert.h>
#include <stdint.h>
#include <stdio.h>

/* Turns a measurement in degrees into tenths, limited to the range of the display. */
int16_t to_tenths(double celsius)
{
    const double lowest = -99.9;
    const double highest = 999.9;

    if (!(celsius >= lowest)) {
        celsius = lowest;
    } else if (celsius > highest) {
        celsius = highest;
    }

    double tenths = celsius * 10.0;
    return (int16_t)(tenths < 0.0 ? tenths - 0.5 : tenths + 0.5);
}

int main(void)
{
    assert(to_tenths(21.46) == 215);
    assert(to_tenths(-3.14) == -31);
    assert(to_tenths(0.0) == 0);
    assert(to_tenths(1e300) == 9999);
    assert(to_tenths(-1e300) == -999);

    printf("%d\n", to_tenths(36.6));
    return 0;
}
```

```output for=sensor.c
366
```

The first condition is written as `!(celsius >= lowest)` and not as `celsius < lowest`, so that a "not a number" is caught as well. It becomes the lowest value. (In a real device, one should also report it, as you will see in a moment.)

The order is: limit, calculate, round, convert. After the limiting, the value is at most 999.9, so 9999 tenths, and an `int16_t` has room for that. The cast can no longer go wrong, whatever the sensor delivers. (The word `const` says that a variable must not be changed. It is a topic of [04-11](04-11-values-and-constants.md).)

::: in-firmware The sensor is always the enemy
Think of a sensor for the outside temperature whose wire is broken. It delivers 850 degrees, for example. If this value is squeezed into a `uint8_t`, 850 - 3 x 256 = 82 is left, and that looks like a real measurement. That is why a good *driver*, the part of the program that talks to the sensor, does two things: it limits the value so that nothing can overflow, *and* it reports that the measurement was not plausible. Only the first one makes the program safe. Only the second one gets the wire repaired.
:::

::: fun-fact Not even needed any more
The calculation that destroyed the Ariane 5 had no purpose at that moment. It was needed only on the ground, to prepare the start. Why was it still running in the air? In the old rocket, a countdown was sometimes stopped a few seconds before the start and then continued. If the calculation had been switched off by then, it would have taken a long time to prepare it again. So the engineers let it run a little longer, until some seconds after take-off. The new rocket did not need this any more. But the code had worked, and so nobody
wanted to change it. It ran on in the air, and there it met the number that was too large.

The report of the investigators is on the internet. It is short, clear and worth reading. One of its recommendations is: *switch off what is not needed.*
:::

## Mistakes everyone makes [Core]

::: mistake Checking after the conversion
```c file=too-late.c broken
#include <stdint.h>
#include <stdio.h>

int main(void)
{
    int reading = 70000;
    int16_t stored = (int16_t)reading;

    if (stored > 32767) {
        printf("too large\n");
    } else {
        printf("fine: %d\n", stored);
    }
    return 0;
}
```

```output for=too-late.c
fine: 4464
```

**What you see:** "fine", and a wrong number. This time, GCC has noticed that something is odd:

```output for=too-late.c tool=compiler
too-late.c: In function ‘main’:
too-late.c:9:16: warning: comparison is always false due to limited range of data type [-Wtype-limits]
    9 |     if (stored > 32767) {
      |                ^
```

**Why:** an `int16_t` can never be larger than 32767. So the condition is always false. The value was already cut before anybody looked at it.

**Fixed:** check `reading`, not `stored`.

**How to avoid it:** a check of a variable against the limits of *its own type* is always useless.
:::

::: mistake Checking in the wrong type
```c file=wrong-type-check.c broken
#include <limits.h>
#include <stdio.h>

int main(void)
{
    float small = 2147483648.0F;
    if (small <= INT_MAX) {
        printf("fits: %f\n", small);
    }
    return 0;
}
```

```output for=wrong-type-check.c
fits: 2147483648.000000
```

**What you see:** the value is 2,147,483,648, one more than the largest `int`, and still the program says "fits".

**Why:** `float` is the smaller floating-point type, and the `F` makes a literal of this type. In the comparison, `INT_MAX` is converted to `float`. A `float` has only about 7 reliable digits, so 2,147,483,647 is rounded to 2,147,483,648. Then both are equal.

**Fixed:** `small < INT_MAX + 1.0`, or simply always use `double`, which holds every `int` exactly.

**How to avoid it:** compare floating-point values with `double`, and use `<` with the first value that does *not* fit.
:::

Some shorter ones:

- **`if (x > 32768) { x = 32768; }` for an `int16_t`.** One too many. Use the names, `INT16_MAX`, not the numbers.
- **Forgetting the lower limit.** Negative values are the ones that people overlook.
- **`(uint8_t)-1`** is 255. If you use -1 to say "no value", it must not go through an unsigned type.
- **Comments such as "can never be larger".** Write an `assert` and not a comment. It stops the program as soon as somebody tests it with larger values. A comment does nothing.

::: wondering
**Do I have to do this for every assignment?** No. From a smaller to a larger type, both signed or both unsigned, nothing can go wrong, for example from `uint8_t` to `uint32_t`, or from `int` to `long long` or `double`. Compile with `-Wconversion`, and look only at the places that it shows.

**Is limiting not a kind of lying?** It can be. For a volume control, it is right. For a bank account, it would be a disaster. That is why you have to decide it each time.

**Is there a ready-made function in the library that checks?** For texts that are turned into numbers, yes, `strtol`, in [Part 6](06-13-safe-input.md). For calculations that could overflow, C23 has the header `stdckdint.h`, in [Part 13](13-21-c23-library.md). For simple conversions, you write the two comparisons yourself.
:::

::: tip One function for each conversion
If you need the same risky conversion at several places, write a function with a clear name for it, such as `to_tenths`. Then there is only one place to check and to test, and all the others are easy to read.
:::

## Values that fit exactly [Deeper]

"It fits" can also mean: without any loss. From `int` to `double`, nothing is ever lost, because a `double` holds all whole numbers up to 2 to the power of 53 exactly. For `long long`, that is no longer true:

```c file=exact-double.c
#include <stdio.h>

int main(void)
{
    long long id = 9007199254740993;
    double as_double = (double)id;

    printf("%lld\n", id);
    printf("%.0f\n", as_double);
    return 0;
}
```

```output for=exact-double.c
9007199254740993
9007199254740992
```

The last digit has changed. For a measurement, this does not matter. For an account number or the number of a message, it does. Such numbers do not belong into a `double`. This mistake is known from programs in which all numbers are floating-point numbers, as in the language JavaScript.

A general test for "without loss" is to convert the value back and compare: `(long long)(double)id == id`. But be careful with very large numbers. The largest `long long` is 9223372036854775807. As a `double`, it is rounded *up* to 9223372036854775808. That does not fit into a `long long` any more, so converting it back is undefined behaviour. For this reason, check first that the `double` lies between -9.2e18 and 9.2e18, a little below the limit.

## Checking a sum before it overflows [Deeper]

You know the check for two numbers that are not negative: `a <= INT_MAX - b`. If both signs are possible, there are two cases:

```c file=checked-add.c
#include <assert.h>
#include <limits.h>
#include <stdbool.h>
#include <stdio.h>

bool can_add(int a, int b)
{
    if (b > 0) {
        return a <= INT_MAX - b;
    }
    return a >= INT_MIN - b;
}

int main(void)
{
    assert(can_add(INT_MAX, 0));
    assert(!can_add(INT_MAX, 1));
    assert(can_add(INT_MAX, -1));
    assert(!can_add(INT_MIN, -1));
    assert(can_add(INT_MIN, INT_MAX));
    printf("All tests passed.\n");
    return 0;
}
```

```output for=checked-add.c
All tests passed.
```

Simpler, and often good enough: calculate in a larger type, `long long sum = (long long)a + b;`, and then check whether the result fits.

## What the processor does [Expert]

If you convert a `double` that is too large into an `int`, an x86 processor delivers the smallest `int`, -2,147,483,648, for *every* such value. An Arm processor delivers the largest or the smallest one, depending on the sign, and 0 for "not a number". Both are allowed, because C leaves it undefined. If the compiler can work out the value itself, you may see something else again.

GCC does not include this check in `-fsanitize=undefined`. You have to switch it on separately, with `-fsanitize=float-cast-overflow`. Then you get a message such as `3e+10 is outside the range of representable values of type 'int'`.

In the language Ada, in which the software of the Ariane was written, such an error is noticed automatically, and the program can contain code that reacts to it. For four of the seven conversions, the engineers had written such code. For the other three, they had left it out on purpose, because it costs computing time. So when the error was noticed, there was no code to deal with it, and the general rule was used: switch off.

## Exercises [Core]

Save your answers in `my-work/04-09/`, and check them from there with
`python3 ../../tools/try.py 04-09 1`. Compile them with `-Wconversion`.

::: exercise 1 Predict, then change
Which of these lines print 1? The functions ask whether a value fits.

```c file=ex1-start.c
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

bool fits_int8(int value)
{
    return value >= INT8_MIN && value <= INT8_MAX;
}

int main(void)
{
    printf("%d\n", fits_int8(127));
    printf("%d\n", fits_int8(128));
    printf("%d\n", fits_int8(-128));
    printf("%d\n", fits_int8(-129));
    return 0;
}
```

```output for=ex1-start.c predict
1
0
1
0
```

Save it as `ex1.c`. Change the function so that it checks for a `uint16_t`, give it a fitting name, and test it with 65535, 65536, 0 and -1.

::: hint
What is the smallest value of an unsigned type? There is no name for it, because nobody needs one.
:::

::: hint
The name of the largest value is `UINT16_MAX`.
:::

::: solution
```c file=ex1.c
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

bool fits_uint16(int value)
{
    return value >= 0 && value <= UINT16_MAX;
}

int main(void)
{
    printf("%d\n", fits_uint16(65535));
    printf("%d\n", fits_uint16(65536));
    printf("%d\n", fits_uint16(0));
    printf("%d\n", fits_uint16(-1));
    return 0;
}
```

```output for=ex1.c
1
0
1
0
```
:::
:::

::: exercise 2 Complete the motor
The power of a motor is given in per cent, as an `int`, and is sent to the motor as a `uint8_t` from 0 to 255. 100 per cent are 255. Values below 0 count as 0, and values above 100 as 100. Save this program as `ex2.c`, and complete the function. The result is rounded to the nearest whole number.

```c file=ex2-starter.c starter
#include <assert.h>
#include <stdint.h>
#include <stdio.h>

uint8_t motor_power(int percent)
{
    return (uint8_t)percent;
}

int main(void)
{
    assert(motor_power(0) == 0);
    assert(motor_power(100) == 255);
    assert(motor_power(50) == 128);
    assert(motor_power(1) == 3);
    assert(motor_power(-20) == 0);
    assert(motor_power(1000) == 255);
    printf("All tests passed.\n");
    return 0;
}
```

::: hint
First limit, then calculate, then convert.
:::

::: hint
With whole numbers, you can round like this: if you divide by 100, add half of 100 first: `(percent * 255 + 50) / 100`.
:::

::: solution
```c file=ex2.c
#include <assert.h>
#include <stdint.h>
#include <stdio.h>

uint8_t motor_power(int percent)
{
    if (percent < 0) {
        percent = 0;
    } else if (percent > 100) {
        percent = 100;
    }
    return (uint8_t)((percent * 255 + 50) / 100);
}

int main(void)
{
    assert(motor_power(0) == 0);
    assert(motor_power(100) == 255);
    assert(motor_power(50) == 128);
    assert(motor_power(1) == 3);
    assert(motor_power(-20) == 0);
    assert(motor_power(1000) == 255);
    printf("All tests passed.\n");
    return 0;
}
```

```output for=ex2.c
All tests passed.
```
:::
:::

::: exercise 3 Repair the altimeter
This program converts a height in metres into an `int16_t`. If it does not fit, or if it is below -500, it should hand back -999. The program should print `8849`, `-999`, `-999` and `-3`. It has three mistakes. Save it as `ex3.c`.

```c file=ex3-starter.c starter
#include <stdint.h>
#include <stdio.h>

int16_t to_height(double metres)
{
    int16_t height = (int16_t)(metres + 0.5);

    if (height > INT16_MAX || height < 500) {
        return -999;
    }
    return height;
}

int main(void)
{
    printf("%d\n", to_height(8848.86));
    printf("%d\n", to_height(400000.0));
    printf("%d\n", to_height(-1000.0));
    printf("%d\n", to_height(-3.4));
    return 0;
}
```

::: hint
Which value does the check look at, and is it still the right one at this moment?
:::

::: hint
A minus sign is missing, too. And how do you round a negative number? (-3.4 should become -3.)
:::

::: solution
```c file=ex3.c
#include <stdint.h>
#include <stdio.h>

int16_t to_height(double metres)
{
    if (!(metres >= -500.0 && metres <= INT16_MAX)) {
        return -999;
    }
    return (int16_t)(metres < 0.0 ? metres - 0.5 : metres + 0.5);
}

int main(void)
{
    printf("%d\n", to_height(8848.86));
    printf("%d\n", to_height(400000.0));
    printf("%d\n", to_height(-1000.0));
    printf("%d\n", to_height(-3.4));
    return 0;
}
```

```output for=ex3.c
8849
-999
-999
-3
```

The mistakes: the check came after the conversion; the lower limit was 500 in place of -500; and negative numbers were not rounded correctly.
:::
:::

::: exercise 4 From an empty file
Write a program `ex4.c` for a postal scale. It reads a weight in kilograms as a `double` and prints it in whole grams, rounded. The function `int to_grams(double kilograms)` does the conversion. It hands back -1 if the weight is negative or above 50 kg. Test it with `assert`, also with a very large number.

```
Weight in kg: 1.2345
1235 g
```

If the function hands back -1, or if `scanf` cannot read a number, print `Not possible.` and return 1.

::: hint
Which question is safer: "is it wrong?" or "is it right"? Write the condition for the allowed range, and refuse everything else.
:::

::: hint
Since only positive values are left after the check, `+ 0.5` is enough for the rounding.
:::

::: solution
```c file=ex4.c input="1.2345\n"
#include <assert.h>
#include <stdio.h>

int to_grams(double kilograms)
{
    if (kilograms >= 0.0 && kilograms <= 50.0) {
        return (int)(kilograms * 1000.0 + 0.5);
    }
    return -1;
}

void test_to_grams(void)
{
    assert(to_grams(0.0) == 0);
    assert(to_grams(1.0) == 1000);
    assert(to_grams(0.0004) == 0);
    assert(to_grams(0.0006) == 1);
    assert(to_grams(50.0) == 50000);
    assert(to_grams(50.001) == -1);
    assert(to_grams(-0.1) == -1);
    assert(to_grams(1e300) == -1);
}

int main(void)
{
    double kilograms = 0.0;

    test_to_grams();

    printf("Weight in kg: ");
    if (scanf("%lf", &kilograms) != 1 || to_grams(kilograms) == -1) {
        printf("Not possible.\n");
        return 1;
    }
    printf("%d g\n", to_grams(kilograms));
    return 0;
}
```

```output for=ex4.c
Weight in kg: 1.2345
1235 g
```

```output for=ex4.c input="51\n" exit=1
Weight in kg: 51
Not possible.
```

```output for=ex4.c input="0.02\n"
Weight in kg: 0.02
20 g
```
:::
:::

::: challenge 5 The rocket, repaired
Write a function `int16_t limit_to_int16(double value)`. It rounds correctly, limits values that are too large or too small, and hands back 0 for "not a number". (You get one for your test with `0.0 / zero`, if `zero` is a `double` with the value 0.0.) It must never contain undefined behaviour.

Test it with `assert`. Then simulate the start: the sideways speed begins at 0 and grows by 1,000.7 in each second. For the seconds 30 to 36, print the second, the true value with one digit after the point, and what your function makes of it. The first and the last line are:

```
30 s: 30021.0 -> 30021
36 s: 36025.2 -> 32767
```

At the end, print in which second the value was limited for the first time: `limited since second 33`.

::: hint
Three questions, in this order: `value >= INT16_MAX`? `value <= INT16_MIN`? Is it in between? If all three answers are no, it is "not a number".
:::

::: hint
Calculate `second * 1000.7` in each iteration, with [a loop](03-06-counting-with-for.md) from 1 to 36. A variable remembers the first second in which the value was above `INT16_MAX`.
:::

::: solution
```c file=ex5.c
#include <assert.h>
#include <stdint.h>
#include <stdio.h>

int16_t limit_to_int16(double value)
{
    if (value >= INT16_MAX) {
        return INT16_MAX;
    }
    if (value <= INT16_MIN) {
        return INT16_MIN;
    }
    if (value < 0.0) {
        return (int16_t)(value - 0.5);
    }
    if (value >= 0.0) {
        return (int16_t)(value + 0.5);
    }
    return 0;
}

void test_limit(void)
{
    double zero = 0.0;

    assert(limit_to_int16(0.0) == 0);
    assert(limit_to_int16(2.5) == 3);
    assert(limit_to_int16(-2.5) == -3);
    assert(limit_to_int16(32766.4) == 32766);
    assert(limit_to_int16(32767.0) == 32767);
    assert(limit_to_int16(1e300) == 32767);
    assert(limit_to_int16(-32767.9) == -32768);
    assert(limit_to_int16(-1e300) == -32768);
    assert(limit_to_int16(0.0 / zero) == 0);
}

int main(void)
{
    int limited_since = 0;

    test_limit();
    for (int second = 1; second <= 36; second++) {
        double speed = second * 1000.7;

        if (speed > INT16_MAX && limited_since == 0) {
            limited_since = second;
        }
        if (second >= 30) {
            printf("%d s: %.1f -> %d\n", second, speed, limit_to_int16(speed));
        }
    }
    printf("limited since second %d\n", limited_since);
    return 0;
}
```

```output for=ex5.c
30 s: 30021.0 -> 30021
31 s: 31021.7 -> 31022
32 s: 32022.4 -> 32022
33 s: 33023.1 -> 32767
34 s: 34023.8 -> 32767
35 s: 35024.5 -> 32767
36 s: 36025.2 -> 32767
limited since second 33
```
:::
:::

## Quiz [Core]

```quiz
Q: Where does the check for the range belong?
- [ ] After the conversion, on the new variable :: That one always fits into its own type.
- [x] Before the conversion, on the original value :: Yes. Only there is the value still right.
- [ ] Into a comment :: A comment checks nothing.
why: After the conversion, the information is lost.

Q: `(int)(x + 0.5)` rounds wrongly for some numbers. For which ones?
- [x] For negative ones :: Yes. -2.7 becomes -2. For them, subtract 0.5.
- [ ] For very small positive ones :: 0.2 becomes 0, and that is right.
- [ ] For numbers that end in .5 :: 2.5 becomes 3, as usual.
why: The conversion always cuts towards zero.

Q: The brightness of a lamp goes from 0 to 255, and a calculation gives 270. What is the best reaction?
- [ ] Store it and hope for the best :: Then the lamp would shine with 14.
- [x] Limit it to 255 :: Yes. "Brighter than the maximum" means the maximum.
- [ ] End the program :: For a lamp, that would be going too far.
why: What to do depends on the meaning of the value.

Q: Why is `if (a - b > 0)` a bad question for two unsigned numbers?
- [ ] It is slower than `a > b` :: That is not the point.
- [ ] GCC reports it as an error :: It is silent about it.
- [x] `a - b` can never be negative, so it is true whenever they differ :: Yes. Compare directly.
why: Unsigned numbers wrap around. 3 - 5 is a very large number.
```

## Summary [Core]

::: summary
- Check a value against the limits of the target type *before* the conversion. Then convert with a cast.
- From `double` to a whole number: if it does not fit, the behaviour is undefined. Round negative numbers with `- 0.5`.
- Ask for what is allowed, not for what is forbidden.
- Decide what happens if a value does not fit: refuse, limit, or stop.
- Check values at the moment when they enter the program.

| To do this | Write this |
|---|---|
| does it fit into a `uint8_t`? | `value >= 0 && value <= UINT8_MAX` |
| does a `double` fit into an `int`? | `value > INT_MIN - 1.0 && value < INT_MAX + 1.0` |
| round a number that is clearly inside the range | `(int)(x < 0.0 ? x - 0.5 : x + 0.5)` |
| distance of two unsigned numbers | `a > b ? a - b : b - a` |
| count down with an unsigned number | `for (unsigned i = n; i-- > 0; )` |
:::

In the last example, you saw `i-- > 0`: a comparison and a change in one expression. When exactly does the change happen? The next chapter is about the order of things in an expression.
