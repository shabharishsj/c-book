# Numbers with a decimal point

A computer can do billions of calculations in a second. So this one should be easy: what is 0.1 + 0.2?

```c file=surprise.c
#include <stdio.h>

int main(void)
{
    printf("%.17f\n", 0.1 + 0.2);
    return 0;
}
```

```output for=surprise.c
0.30000000000000004
```

The result should be 0.3, but there is a 4 far behind the point. That is not a mistake in GCC, and your computer is not broken. Nearly every programming language gives the same answer. At the end of this chapter you will know where the 4 at the end comes from, why it hardly ever matters, and when it matters very much.

::: goals
- Store and calculate with numbers such as 2.5
- Predict whether a calculation gives a whole number or not
- Turn an `int` into a `double` and back, on purpose
- Explain why 0.1 is not exactly 0.1 in a computer
:::

## The type double [Core]

For numbers with a decimal point, C has the type `double`. You use it like `int`:

```c file=room.c
#include <stdio.h>

int main(void)
{
    double length = 4.5;
    double width = 3.2;
    double area = length * width;

    printf("%.2f square metres\n", area);
    printf("%.2f metres of skirting board\n", 2 * (length + width));
    return 0;
}
```

```output for=room.c
14.40 square metres
15.40 metres of skirting board
```

`+`, `-`, `*` and `/` work as you expect, and here `/` keeps the part after the point: `7.0 / 2.0` is 3.5. To print a `double`, you use `%f`, usually with a precision such as `%.2f`.

Such numbers are called **floating-point numbers**. The name comes from the way they are stored: as a row of digits, together with a note that says where the point belongs. So the point can "float" to any place. That is why the same type holds very small numbers, such as the thickness of a hair
in metres, and very large ones, such as the distance to a star. (There is also a smaller type called `float`. [Part 4](04-13-how-floating-point-works.md) compares them. Until then, always use `double`.)

### Writing the numbers

A number that you write directly into the code is called a **literal**. If it has a decimal point or an `e` in it, it is a `double`. Otherwise it is an `int`:

| Literal | Type | Remark |
|---|---|---|
| `7` | `int` | |
| `7.0` | `double` | the same value, but another type |
| `0.5` | `double` | `.5` is allowed, too, but easy to misread |
| `1.5e3` | `double` | 1.5 with the point moved 3 places to the right: 1500 |
| `2e-3` | `double` | the point moved 3 places to the left: 0.002 |

The form with `e` is useful for very large and very small numbers. Always write a point, never a comma: in C, a comma separates two things, so `3,5` is not one number.

`7` and `7.0` look nearly alike. The next section shows how much depends on the difference.

## When int and double meet [Core]

What is the result if one operand is an `int` and the other one a `double`? C has a simple rule: **the `int` is turned into a `double` first, and the result is a `double`.**

```c file=mixing.c
#include <stdio.h>

int main(void)
{
    printf("%d\n", 7 / 2);
    printf("%f\n", 7.0 / 2);
    printf("%f\n", 7 / 2.0);
    printf("%f\n", 7 / 2 * 1.0);
    return 0;
}
```

```output for=mixing.c
3
3.500000
3.500000
3.000000
```

The first three lines follow the rule: with two `int`s you get an `int`, and as soon as one side is a `double`, you get 3.5.

The last line is the interesting one. There *is* a `double` in it, and still the half is gone. C does not look at the whole line. It looks at **one operator at a time**. First comes `7 / 2`, two `int`s, so 3. Only then comes `3 * 1.0`, and that is 3.0. The `double` came too late.

```flow alt="7 divided by 2 is int divided by int, so the result is the int 3. Then 3 times 1.0 is int times double, so the result is the double 3.0"
`7 / 2 * 1.0` -> First `7 / 2`: two `int`s -> 3, an `int`: the half is gone -> Then `3 * 1.0`: an `int` and a `double` -> 3.0, a `double`
```

### Storing one in the other

When you store a value in a variable, it is turned into the type of the variable:

```c file=store.c
#include <stdio.h>

int main(void)
{
    double from_int = 5;
    int from_double = 3.99;

    printf("%f\n", from_int);
    printf("%d\n", from_double);
    return 0;
}
```

```output for=store.c
5.000000
3
```

From `int` to `double`, nothing is lost. From `double` to `int`, **the part after the point is cut off**, just as in a division of two `int`s. 3.99 becomes 3, not 4. GCC says nothing about it with the options of this book. (In Part 4, you will meet
an option that does.)

```quiz
Q: What is the value of `x` after `double x = 1 / 2;`?
- [ ] 0.5 :: That is what most people expect. But the division happens before anything is stored.
- [ ] 1.0 :: Nothing is rounded up.
- [x] 0.0 :: Yes. `1 / 2` is a division of two `int`s, so 0. Then the 0 is stored as 0.0.
why: The type of the variable on the left has no influence on the calculation on the right.
```

## Casts: changing the type on purpose [Core]

With literals, you can choose: write `2.0` instead of `2`. But what if both numbers are in `int` variables?

```c file=cast.c
#include <stdio.h>

int main(void)
{
    int points = 47;
    int games = 6;

    printf("%f\n", (double)points / games);
    printf("%d\n", points / games);
    printf("%d\n", (int)7.8);
    return 0;
}
```

```output for=cast.c
7.833333
7
7
```

A type in round brackets in front of a value is called a **cast**. `(double)points` means: "give me the value of `points` as a `double`". The variable itself does not change. It stays an `int` with the value 47.

Look closely at what the cast applies to. It takes only the thing directly after it. In `(double)points / games`, that is `points`. So the division has a `double` on its left side, and the rule from above does the rest. With `(double)(points / games)`, you would convert the result, and that is too late: 7.0.

The other direction works as well. `(int)7.8` cuts off everything after the point. To *round* a positive number, add 0.5 first. If the part after the point is one half or more, the sum passes the next whole number, and that one is left after the cut: `(int)(7.8 + 0.5)` is `(int)8.3`, so 8. `(int)(7.3 + 0.5)` is `(int)7.8`, so 7. For numbers that are only shown, you do not need this. `%.0f` rounds by itself.

A cast also silences the compiler. If a conversion loses something, some warning options report it, but not if there is a cast. So use a cast only when you have thought about what is lost.

## Why 0.1 is not 0.1 [Core]

Now back to the surprise. Try to write one third as a decimal number: 0.3333... You never finish. With ten digits, the number is very close to one third, but it is not equal to it. The reason is that you cannot divide 10, 100 or 1000 by 3 without a remainder.

The computer has the same problem with other numbers, because it works in binary. After the point, the places in binary are worth 1/2, 1/4, 1/8, 1/16 and so on. With these, some numbers can be written exactly:

| Ordinary number | Written in binary | Because |
|---|---|---|
| one half, 0.5 | `0.1` | 1/2 |
| three quarters, 0.75 | `0.11` | 1/2 + 1/4 |
| one tenth, 0.1 | `0.000110011001100...` | it never ends |

A `double` has 64 bits, so the row has to stop somewhere. It is rounded at the last place. So what is stored for 0.1 is not 0.1, but the nearest number that fits:

```c file=tenth.c
#include <stdio.h>

int main(void)
{
    printf("%.2f\n", 0.1);
    printf("%.20f\n", 0.1);
    printf("%.20f\n", 0.75);
    return 0;
}
```

```output for=tenth.c
0.10
0.10000000000000000555
0.75000000000000000000
```

The digits after the row of zeros are not random. They belong to the number that is really stored.

This explains the program at the beginning. These are the numbers that are really stored, with 20 digits after the point:

| You write | Stored is | |
|---|---|---|
| `0.1` | 0.10000000000000000555 | a little too large |
| `0.2` | 0.20000000000000001110 | a little too large |
| `0.1 + 0.2` | 0.30000000000000004441 | two small errors together, and rounded once more |
| `0.3` | 0.29999999999999998890 | a little too small |

So the sum of 0.1 and 0.2 is not the same stored number as 0.3. With 17 digits, you can see the difference.

The difference is tiny. The stored value agrees with the number you wrote in about the first 15 digits. That is very exact: if you stored the distance from here to the Moon like this, the error would be smaller than the thickness of a hair. With `%.2f`, you do not see anything of it.

::: mental-model A ruler
Imagine a ruler with very fine marks. You can put a number only *on a mark*, never between two of them. 0.5 and 0.75 have a mark. 0.1 has none, so it is put on the nearest one. Every calculation ends on a mark again, and each time a tiny error may be added.

**Where this breaks down:** on a real ruler, the marks are equally far apart. For a `double`, they are very close together near zero, and further and further apart for large numbers.
:::

What does that mean for your programs? Three rules are enough for now:

1. **Do not expect exact results.** If you add 0.1 ten times, the sum is not exactly 1.
2. **Print with a sensible precision.** Nobody needs to see 17 digits.
3. **Count in whole numbers whenever you can.** Money in cents, time in seconds or milliseconds. Whole numbers are stored exactly in an `int`, and adding them up gives no rounding errors.

::: bug-story A clock that was a third of a second wrong
A Patriot is a system that shoots down attacking missiles. On 25 February 1991, during the Gulf War, a Patriot in Dhahran in Saudi Arabia did not stop a missile. The missile hit a building where soldiers were living, and 28 people died.

The reason was the number 0.1:

1. The system had a clock that counted tenths of a second, as a whole number. When it needed the time in seconds, it multiplied this number by 0.1.
2. The 0.1 was stored with only 24 bits, and the rest was cut off. So it was a tiny bit too small, and the calculated time was a tiny bit too small as well.
3. The longer the system ran, the larger the clock's number became, and the larger the error:

| Running for | Tenths of a second | Error of the time |
|---|---|---|
| 1 hour | 36,000 | about 0.003 seconds |
| 100 hours | 3,600,000 | about 0.34 seconds |

4. To follow a missile, the system looks at it twice. From the time between the two looks, it calculates where the missile will be next. If both times are wrong by the same amount, that does no harm: the difference is still right.
5. But the software had been improved some time before. In some places, it now calculated the time with a more exact 0.1, and in other places still with the old one. So one time was right, and the other one was 0.34 seconds too small.
6. In 0.34 seconds, a missile flies more than 500 metres. So the system looked for it in the wrong place, saw nothing there, and did not shoot.

A corrected version of the software arrived the day after. The error in the number 0.1 was tiny, but it was multiplied by 3,600,000.
:::

::: in-firmware Many chips cannot do this at all
The processor in your PC has special circuits for floating-point numbers. Many small chips have none, so every single multiplication of two `double`s becomes a long piece of ordinary code. It works, but it is slow and takes up space. That is why firmware often stores
a temperature as `235` with the unit "tenths of a degree", and not as `23.5`. [Part 18](18-10-fixed-point.md) turns this trick into a method.
:::

## Mistakes everyone makes [Core]

::: mistake The division that happens too early
```c file=fahrenheit.c broken
#include <stdio.h>

int main(void)
{
    double celsius = 20.0;
    double fahrenheit = 9 / 5 * celsius + 32;

    printf("%.1f\n", fahrenheit);
    return 0;
}
```

```output for=fahrenheit.c
52.0
```

**What you see:** 52 degrees. 20 degrees Celsius are 68 degrees Fahrenheit. There is no warning.

**Why:** `9 / 5` is worked out first, with two `int`s. It gives 1, not 1.8. So the program calculates 1 * 20 + 32.

**Fixed:** make one of the two numbers a `double`:

```c file=fahrenheit-fixed.c
#include <stdio.h>

int main(void)
{
    double celsius = 20.0;
    double fahrenheit = 9.0 / 5.0 * celsius + 32.0;

    printf("%.1f\n", fahrenheit);
    return 0;
}
```

```output for=fahrenheit-fixed.c
68.0
```

**How to avoid it:** in a calculation with `double`s, write *all* literals with a point.
:::

::: mistake Cutting where you wanted to round
```c file=cents.c broken
#include <stdio.h>

int main(void)
{
    double price = 19.99;
    int cents = price * 100;

    printf("%d cents\n", cents);
    return 0;
}
```

```output for=cents.c
1998 cents
```

**What you see:** one cent is missing.

**Why:** 19.99 is not exactly 19.99, and the product is a tiny bit below 1999. When it is stored in an `int`, everything after the point is cut off, and so 1998 is left.

**Fixed:** round first, `int cents = (int)(price * 100 + 0.5);`. Even better, never store money in a `double`: `int price_cents = 1999;`.

**How to avoid it:** be careful whenever a `double` becomes an `int`. Ask: do I want to cut or to round?
:::

Some shorter ones:

- **`%d` for a `double`, or `%f` for an `int`.** GCC warns you. Choose the letter that fits the value, or use a cast.
- **`%` with a `double`.** `7.5 % 2` is an error: `invalid operands to binary %`. ("Binary" means here that the operator has two operands. It has nothing to do with zeros and ones.) The remainder exists only for whole numbers.
- **A comma in place of the point.** `double x = 3,5;` gives the message `expected identifier`. After the comma, GCC expects the name of a second variable, as in `double x = 3, y = 4;`.
- **Expecting two `double`s to be equal.** After a few calculations, they rarely are, not to the last bit. [Two chapters later](02-07-true-false-and-comparing.md), you will learn how to compare numbers, and in [Part 4](04-14-strange-floating-point-values.md) how to do it with `double`s.

::: wondering
**Why does C not simply store 0.1 exactly?** It would need another way to store numbers, in decimal digits. That exists, and banks use it, but it is slower. For measurements, the tiny error does not matter, because no thermometer is that good.

**What happens when I divide a `double` by zero?** On practically all computers, you do not get a stop, but a special value that is printed as `inf`, for "infinity". [Part 4](04-14-strange-floating-point-values.md) explains it.

**How large can a `double` be?** Much larger than you need: up to about 1.8 times 10 to the power of 308 on usual computers. But remember that only the first 15 digits or so are reliable.
:::

::: tip Which type should I use?
Things that you *count* are `int`: people, clicks, cents. Things that you *measure* are `double`: length, weight, temperature. If you are not sure, ask whether "two and a half" makes sense.
:::

## What the compiler does with your 0.1 [Deeper]

You can see the marks on the ruler. This program adds 0.1 ten times, and prints more digits than usual:

```c file=ten-times.c
#include <stdio.h>

int main(void)
{
    double sum = 0.0;

    sum += 0.1;
    sum += 0.1;
    sum += 0.1;
    printf("%.17f\n", sum);
    sum += 0.1;
    sum += 0.1;
    sum += 0.1;
    sum += 0.1;
    sum += 0.1;
    sum += 0.1;
    sum += 0.1;
    printf("%.17f\n", sum);
    printf("%.17f\n", 10 * 0.1);
    return 0;
}
```

```output for=ten-times.c
0.30000000000000004
0.99999999999999989
1.00000000000000000
```

After three steps, the sum is a little too large. After ten, it is a little too small. Each addition rounds to the nearest mark, sometimes up and sometimes down. The single multiplication in the last line rounds only once, and here it happens to hit 1 exactly.

So the *order* and the *number* of steps can change the last digits. Both results are "right", as far as a `double` can be.

## When a double does not fit into an int [Expert]

An `int` on your computer ends at about 2.1 billion. What does `(int)3e10` give? The behaviour is undefined if the whole part of the number does not fit into the new type. You may get the largest or the smallest `int`, 0, or something else. If a number comes from
outside, check its size before you convert it.

The other direction is safe for an `int`: a `double` can hold each of its values exactly. In Part 4, you will meet types for much larger whole numbers. Those may need more digits than a `double` has, and then the number is rounded.

How the 64 bits of a `double` are used is described in a document called IEEE 754. The C standard does not demand that a compiler follows it. But practically all computers do.

## Exercises [Core]

Save your answers in `my-work/02-05/`, and check them from there with
`python3 ../../tools/try.py 02-05 1`.

::: exercise 1 Predict, then change
What does each of the four lines print? In which of them is the part after the point lost? Decide first, then save the program as `ex1.c` and run it.

```c file=ex1-start.c
#include <stdio.h>

int main(void)
{
    printf("%.2f\n", 5 / 4.0);
    printf("%.2f\n", (double)5 / 4);
    printf("%.2f\n", (double)(5 / 4));
    printf("%d\n", (int)2.75 + 1);
    return 0;
}
```

```output for=ex1-start.c predict
1.25
1.25
1.00
3
```

Now make two changes. Remove one pair of brackets in the third line, so that it prints 1.25. And in the last line, use the rounding trick from this chapter to round 2.75, without the `+ 1`.

::: hint
In the third line, the brackets make sure that the division comes first. That is too early.
:::

::: hint
In the last line, add 0.5 to 2.75. The cast must apply to the whole sum.
:::

::: solution
```c file=ex1.c
#include <stdio.h>

int main(void)
{
    printf("%.2f\n", 5 / 4.0);
    printf("%.2f\n", (double)5 / 4);
    printf("%.2f\n", (double)5 / 4);
    printf("%d\n", (int)(2.75 + 0.5));
    return 0;
}
```

```output for=ex1.c
1.25
1.25
1.25
3
```
:::
:::

::: exercise 2 Complete the journey
A car needs 6.4 litres of petrol for 100 km. A journey is 375 km long, and a litre costs 1.85. Save this program as `ex2.c`, and complete the two calculations.

```c file=ex2-starter.c starter
#include <stdio.h>

int main(void)
{
    double litres_per_100km = 6.4;
    int distance_km = 375;
    double price_per_litre = 1.85;

    double litres = 0.0;
    double cost = 0.0;

    printf("Petrol: %.1f litres\n", litres);
    printf("Cost:   %.2f\n", cost);
    return 0;
}
```

::: hint
How often do 100 km fit into the distance? It is not a whole number.
:::

::: hint
Be careful with `distance_km / 100`. Which types meet there?
:::

::: solution
```c file=ex2.c
#include <stdio.h>

int main(void)
{
    double litres_per_100km = 6.4;
    int distance_km = 375;
    double price_per_litre = 1.85;

    double litres = distance_km / 100.0 * litres_per_100km;
    double cost = litres * price_per_litre;

    printf("Petrol: %.1f litres\n", litres);
    printf("Cost:   %.2f\n", cost);
    return 0;
}
```

```output for=ex2.c
Petrol: 24.0 litres
Cost:   44.40
```

With `distance_km / 100`, you would get 3 in place of 3.75, and the petrol would not be enough for the journey.
:::
:::

::: exercise 3 Repair the average
This program should print `Average: 2.75` and `Rounded: 3`. It has three mistakes. GCC warns about one of them. Save it as `ex3.c`.

```c file=ex3-starter.c starter
#include <stdio.h>

int main(void)
{
    int total = 11;
    int count = 4;

    double average = total / count;
    int rounded = average;

    printf("Average: %.2f\n", average);
    printf("Rounded: %f\n", rounded);
    return 0;
}
```

::: hint
The first mistake is about the moment when the division takes place. What are the types of `total` and `count`?
:::

::: hint
To round, add 0.5 before the part after the point is cut off. And which letter fits an `int`?
:::

::: solution
```c file=ex3.c
#include <stdio.h>

int main(void)
{
    int total = 11;
    int count = 4;

    double average = (double)total / count;
    int rounded = (int)(average + 0.5);

    printf("Average: %.2f\n", average);
    printf("Rounded: %d\n", rounded);
    return 0;
}
```

```output for=ex3.c
Average: 2.75
Rounded: 3
```
:::
:::

::: exercise 4 From an empty file
Write a program `ex4.c` for a baker. A dough weighs 2.5 kg, and one roll needs 80 g. Print these two lines, with all numbers calculated by the program:

```
Rolls: 31
Left over: 20 g
```

Work it out on paper first. Which numbers are counted, and which are measured?

::: hint
Turn the kilograms into whole grams first. Then you know two operators that do the rest.
:::

::: hint
2.5 kg are 2.5 * 1000 grams. Round that when you store it in an `int`, just to be safe, and then use `/` and `%`.
:::

::: solution
```c file=ex4.c
#include <stdio.h>

int main(void)
{
    double dough_kg = 2.5;
    int roll_grams = 80;

    int dough_grams = (int)(dough_kg * 1000 + 0.5);

    printf("Rolls: %d\n", dough_grams / roll_grams);
    printf("Left over: %d g\n", dough_grams % roll_grams);
    return 0;
}
```

```output for=ex4.c
Rolls: 31
Left over: 20 g
```
:::
:::

::: challenge 5 The honest till
A till gets the price as a `double`, 19.99, and the customer pays with a 50 note. Write a program that works out the change *in cents*, exactly, and then prints it with `/` and `%` from [the last chapter](02-04-arithmetic.md):

```
Change: 30.01
```

After the first step, your program must use only `int` variables. The format string for the last line contains two gaps and no `%f`.

::: hint
Use rounding, not cutting, when you turn the price into cents.
:::

::: hint
3001 cents: `/ 100` gives the part before the point, and `% 100` the part after it. The part after the point needs two digits, also when it
is 1. You know the flag for that from the clock in [the chapter on printf](02-03-printing-with-printf.md): `%02d`.
:::

::: solution
```c file=ex5.c
#include <stdio.h>

int main(void)
{
    double price = 19.99;

    int price_cents = (int)(price * 100 + 0.5);
    int paid_cents = 50 * 100;
    int change_cents = paid_cents - price_cents;

    printf("Change: %d.%02d\n", change_cents / 100, change_cents % 100);
    return 0;
}
```

```output for=ex5.c
Change: 30.01
```

Without the `02`, it would print `30.1`, and the customer would expect ten cents.
:::
:::

## Quiz [Core]

```quiz
Q: What does `printf("%.1f\n", 3 / 2 + 0.5);` print?
- [ ] 2.0, because 1.5 + 0.5 is 2 :: That would need `3 / 2.0`. Here two `int`s are divided first.
- [x] 1.5 :: Yes. `3 / 2` is 1, and 1 + 0.5 is 1.5.
- [ ] 1.0 :: The addition has a `double` in it, so the .5 is kept.
why: Look at one operator at a time, in the order of calculation.

Q: `int n = 9.99;` What is `n`?
- [ ] 10 :: An `int` does not round. For that, add 0.5 first.
- [ ] GCC reports an error :: It is allowed, and with our options there is not even a warning.
- [x] 9 :: Yes. The part after the point is cut off.
why: From `double` to `int`, C always cuts towards zero.

Q: Why is `0.1 + 0.2` not exactly 0.3?
- [x] 0.1 and 0.2 cannot be stored exactly in binary :: Yes. Both are rounded before the addition even begins.
- [ ] The processor adds in a wrong way :: The addition is as exact as it can be.
- [ ] `printf` shows random digits at the end :: The digits are not random. They show the value that is really stored.
why: In binary, 0.1 never ends, just as one third never ends in decimal.

Q: `a` and `b` are `int` variables. How do you divide them and keep the part after the point?
- [x] `(double)a / b` :: Yes. The cast changes `a`, and so the division is done with `double`s.
- [ ] `(double)(a / b)` :: Here the `int` division happens first, and the rest is lost.
- [ ] `double a / b` :: A cast needs the round brackets around the type.
why: At least one side of the `/` has to be a `double` *before* the division.
```

## Summary [Core]

::: summary
- `double` holds numbers with a decimal point. Print it with `%f`, usually as `%.2f`.
- `int` with `int` gives an `int`. As soon as one operand is a `double`, the result is a `double`. C looks at each operator on its own.
- Storing a `double` in an `int` cuts off the part after the point.
- A cast, such as `(double)a`, changes the type of one value on purpose.
- Most decimal numbers are stored only approximately. Count in whole numbers where you can.

| To do this | Write this |
|---|---|
| a variable for measurements | `double width = 3.2;` |
| divide two `int`s and keep the part after the point | `(double)a / b` |
| cut off the part after the point | `(int)x` |
| round a positive number | `(int)(x + 0.5)` |
| print with two digits after the point | `printf("%.2f\n", x);` |
:::

Whole numbers, and numbers with a point: that covers what you can calculate with. The next chapter is about something quite different, which turns out to be numbers as well: letters.
