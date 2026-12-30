# Rare numeric headers

A company had a program that worked well, day after day. But some of its customers reported crashes. One of them had noticed something odd: it tended to happen *after printing a report*. What could printing have to do with it?

Raymond Chen, a programmer at Microsoft, explained this case in 2008. You need to know two things to understand it.

**First: the processor has a setting for impossible calculations.** You know that 0.0 / 0.0 gives NaN, "not a number", and that the program then simply goes on. But this is only the normal setting. The processor can also be told: "if something is not possible, stop the program at once." Then the same calculation is a crash.

**Second: when you print, a part of the printer's software runs inside your program.** Each printer comes with a small piece of software, the *driver*, which knows how to talk to this printer. On Windows, the driver is loaded into the program that wants to print. From then on, the program and the driver share everything, also the settings of the processor.

And this is what happened:

1. The program had a hidden mistake. It copied some `double` variables that had never been given a value. They contained whatever happened to be in memory. This nonsense was never used for a result, so nobody noticed.
2. Now and then, the nonsense happened to be a special pattern, a *signaling NaN*. Whenever the processor handles such a pattern, it reports "not possible". With the normal setting, this report has no consequences.
3. The customer printed a report. While the printer driver was starting, it changed the setting to "stop at once". It was old software, and probably nobody had thought about what this means for other programs. The driver never put the setting back.
4. The next time the program copied one of these nonsense values, the processor stopped it. Without printing, this never happened.

All these settings and reports of the processor together are called the **floating-point environment**. The header `fenv.h` gives you access to most of it. In this chapter, you get to know this header and two others that you will rarely need: `complex.h` and `tgmath.h`. Many C programmers work for years without them. But if you know that they exist, you recognise the cases in which nothing else helps.

::: goals
- Calculate with complex numbers from `complex.h`
- Ask the processor whether a calculation went wrong, with `fenv.h`
- Change the direction of rounding, and put it back
- Say what `tgmath.h` does, and when it is useful
:::

## complex.h: numbers with two parts [Core]

In [Math](10-04-math.md), `sqrt(-1.0)` was an impossible question. No ordinary number gives -1 if you multiply it by itself. So mathematicians invented a new number for this, and called it **i**. By definition, i × i = -1. If you combine i with ordinary numbers, you get **complex numbers**, for example 3 + 4i. They have two parts: the ordinary number 3, called the *real* part, and the 4, which says how many times i. Engineers and physicists use such numbers every day.

You do not have to have learned this at school. Think of a map with a middle: each complex number is a *point* on it. 3 + 4i is the point that you reach if you go 3 steps to the right and 4 steps up. What makes these numbers special is how they are multiplied: multiplying *turns* the points.

How do you multiply (3 + 4i) by (1 - 2i)? As with brackets at school: each part of the first by each part of the second.

- 3 × 1 = 3
- 3 × (-2i) = -6i
- 4i × 1 = 4i
- 4i × (-2i) = -8 × i × i. And i × i is -1, so this is +8.

Together: 3 + 8 is 11, and -6i + 4i is -2i. The result is 11 - 2i. The program confirms it in the line `a * b`:

```c file=complex.c flags="-lm"
#include <complex.h>
#include <stdio.h>

static void show(const char *label, double complex z)
{
    printf("%-9s %5.1f %+5.1fi\n", label, creal(z), cimag(z));
}

int main(void)
{
    double complex a = 3.0 + 4.0 * I;
    double complex b = 1.0 - 2.0 * I;

    show("a", a);
    show("a + b", a + b);
    show("a * b", a * b);
    show("a * i", a * I);
    show("root(-1)", csqrt(-1.0));
    printf("distance of a from 0: %.1f\n", cabs(a));
    return 0;
}
```

```output for=complex.c
a           3.0  +4.0i
a + b       4.0  +2.0i
a * b      11.0  -2.0i
a * i      -4.0  +3.0i
root(-1)    0.0  +1.0i
distance of a from 0: 5.0
```

| Element | Meaning |
|---|---|
| `double complex` | the type: two `double`s in one. There are also `float complex` and `long double complex` |
| `I` | the number i, a macro from `complex.h` |
| `+ - * /` and `==` | work as usual. `<` does not exist: points have no order |
| `creal(z)`, `cimag(z)` | the two parts |
| `cabs(z)` | the distance of the point from the middle |
| `carg(z)` | the direction of the point, as an angle in radians. To the right is 0, up is π / 2, as with `atan2` |
| `conj(z)` | turns 3 + 4i into 3 - 4i. The point is mirrored: what was above the middle is now below it |
| `csqrt`, `cexp`, `csin`, `cpow` ... | the sisters of the functions from `math.h`, with a `c` in front |

`printf` has no letter for a complex number. You print the two parts one by one. The `i` in the output is an ordinary letter from the format, and the `+` in `%+5.1f` shows the sign also for positive numbers.

Look at the line `a * i`. The point 3 + 4i has become -4 + 3i. This is the same point, turned by 90 degrees around the middle:

```memory-diagram title="Multiplying by i: a quarter turn to the left"
# Before: 3 to the right, 4 up
[main]
a (right) | 1000 | 3.0
a (up) | 1008 | 4.0
# After the statement a = a * I; : 4 to the left, 3 up
[main]
a (right) | 1000 | -4.0
a (up) | 1008 | 3.0
```

The diagram also shows how the type lies in memory: the real part first, directly followed by the other one, like an array of two `double`s. The standard guarantees this.

What is this good for? For everything that turns, or that swings evenly back and forth, such as alternating current, radio waves and sound. If you want to turn a point with ordinary numbers, you have to calculate the new x and the new y separately, with two sines and two cosines. With complex numbers, it is a single `*`.

::: mental-model A map with a turntable
A complex number is a pin on a round map that lies on a turntable. *Adding* moves the pin: so many steps to the right, so many up. *Multiplying* turns the turntable, and stretches the map at the same time. The *angle* of the second number says how far to turn, and its *distance* from the middle says by which factor to stretch. The point i has the angle 90 degrees and the distance 1: a quarter turn, and no stretching.

Two quarter turns give a half turn. From 1, you get to -1 in this way. That is the whole secret of i × i = -1.

**Where this breaks down:** a real map does not get larger when it is turned. A multiplication stretches it if the second number is more than 1 away from the middle, and shrinks it if it is less.
:::

```quiz
Q: What is `cabs(6.0 + 8.0 * I)`?
- [ ] 14 :: That would be the sum of the two parts.
- [x] 10 :: Yes. It is the distance of the point (6, 8) from the middle, like `hypot(6, 8)`.
- [ ] 6 :: That is `creal`.
why: `cabs` measures the straight way.
```

## fenv.h: what has the processor noticed? [Core]

For each floating-point calculation, the processor remembers whether something special happened. For this, it has five **flags**, small marks that are set and then stay until somebody deletes them:

| Flag | Meaning | Example |
|---|---|---|
| `FE_INVALID` | no valid result: NaN | 0.0 / 0.0 |
| `FE_DIVBYZERO` | divided by zero: infinity | 1.0 / 0.0 |
| `FE_OVERFLOW` | too large: infinity | 1e300 * 1e300 |
| `FE_UNDERFLOW` | too close to 0, digits are lost | 1e-300 * 1e-300 |
| `FE_INEXACT` | had to be rounded | 1.0 / 3.0 |

The practical thing is that you can calculate for a long time first, and ask only once at the end:

```c file=flags.c flags="-lm"
#include <fenv.h>
#include <stdio.h>

static void divide(double a, double b)
{
    volatile double x = a;              /* volatile: really calculate it now */
    volatile double y = b;

    feclearexcept(FE_ALL_EXCEPT);

    volatile double result = x / y;
    int found = fetestexcept(FE_ALL_EXCEPT);

    printf("%6g / %-6g = %-8g%s%s%s%s\n", a, b, result,
           found & FE_DIVBYZERO ? " by zero" : "",
           found & FE_INVALID ? " invalid" : "",
           found & FE_OVERFLOW ? " overflow" : "",
           found & FE_INEXACT ? " inexact" : "");
}

int main(void)
{
    divide(1.0, 4.0);
    divide(1.0, 3.0);
    divide(1.0, 0.0);
    divide(0.0, 0.0);
    divide(1e300, 1e-300);
    return 0;
}
```

```output for=flags.c
     1 / 4      = 0.25
     1 / 3      = 0.333333 inexact
     1 / 0      = inf      by zero
     0 / 0      = -nan     invalid
1e+300 / 1e-300 = inf      overflow inexact
```

- `feclearexcept` deletes the marks, and `fetestexcept` reads them. You name the ones that you mean, and combine several with `|`, as you know it from [flags](08-04-enums-and-flags.md). `FE_ALL_EXCEPT` stands for all of them together. (To keep the lines short, the program does not print `FE_UNDERFLOW`.)
- `-nan` is an ordinary NaN. The sign in front of it means nothing.
- `inexact` comes with nearly every calculation. It is not an error, but the normal case.
- Why is there a `volatile` everywhere? GCC does not know that the division has a side effect, the mark in the processor. So it might move the division in front of `feclearexcept`, or do it already while compiling. Then you would test the marks at the wrong time. `volatile` forces it to calculate exactly at this place.
- The standard has a different solution for this. The line `#pragma STDC FENV_ACCESS ON` tells the compiler: "attention, I look at the marks." But GCC does not support this line, and warns about it. So use `volatile` with GCC. It works in practice, although the standard does not promise it.

In the standard, these marks are called "floating-point exceptions". Do not be misled by the name: nothing is interrupted, and the program goes on normally.

So a long calculation with one check at the end goes like this:

```flow alt="Delete all marks with feclearexcept. Calculate, as long as you like. Ask with fetestexcept: is one of the marks for invalid, division by zero or overflow set? If no, the result can be used. If yes, somewhere on the way something went wrong."
Delete all marks: `feclearexcept` -> Calculate as long as you like. The processor sets marks, and nobody has to look -> Does `fetestexcept` find `FE_INVALID`, `FE_DIVBYZERO` or `FE_OVERFLOW`? -no-> Use the result [good]
Does `fetestexcept` find `FE_INVALID`, `FE_DIVBYZERO` or `FE_OVERFLOW`? -yes-> Somewhere on the way, something went wrong: do not use it [bad]
```

## Rounding in another direction [Core]

1.0 / 3.0 does not fit exactly into a `double`. The processor takes the *nearest* mark on the ruler. But it can do this in three other ways as well:

| Mode | Direction |
|---|---|
| `FE_TONEAREST` | to the nearest mark. If the value lies exactly between two, then to the one whose last bit is 0. This is the normal state |
| `FE_UPWARD` | always up |
| `FE_DOWNWARD` | always down |
| `FE_TOWARDZERO` | towards 0 |

```c file=direction.c flags="-lm"
#include <fenv.h>
#include <math.h>
#include <stdio.h>

static double third(int mode)
{
    int old = fegetround();
    volatile double one = 1.0;
    volatile double three = 3.0;

    fesetround(mode);

    volatile double result = one / three;

    fesetround(old);                    /* restore the old mode */
    return result;
}

int main(void)
{
    double low = third(FE_DOWNWARD);
    double high = third(FE_UPWARD);

    printf("down %.20f\n", low);
    printf("up   %.20f\n", high);
    printf("neighbours: %s\n", nextafter(low, 1.0) == high ? "yes" : "no");
    return 0;
}
```

```output for=direction.c
down 0.33333333333333331483
up   0.33333333333333337034
neighbours: yes
```

One third lies between these two numbers, that is certain. This is the main use of these modes. Suppose you add up a thousand positive numbers, and each addition is rounded a little. How large is the error at the end? Calculate the sum twice, once with all roundings down, and once with all up. The true sum must lie between the two results. This is called **interval arithmetic**. (For calculations with subtractions, it is more complicated than this. There are special libraries for it.)

In the chapter [Math](10-04-math.md), you read that `nearbyint` follows a setting of the processor. This is the setting. After `fesetround(FE_UPWARD)`, `nearbyint(2.1)` is 3.

The most important line in the program is `fesetround(old)`. The mode applies to *everything* that comes afterwards, also in functions of other people, and on Linux, it even applies to the output of `printf`. Whoever changes it must put it back.

If you want to save and restore *everything*, marks and modes together, declare `fenv_t saved;`. Then `fegetenv(&saved)` stores the present state in it, and `fesetenv(&saved)` restores it.

::: tip Look for the first NaN
A long calculation ends with NaN, and you do not know where it was born. On Linux, there is a trick for debugging. Write `#define _GNU_SOURCE` in the very first line of your file, in front of all the includes. Then `fenv.h` offers an additional function, `feenableexcept(FE_INVALID | FE_DIVBYZERO | FE_OVERFLOW)`. Call it at the start of `main`. From then on, the first impossible calculation stops the program with the signal `SIGFPE`, and the debugger shows you exactly this line. It is the same setting that the printer driver had switched on, but this time on purpose.
:::

::: in-firmware Flags on a small chip
Some small chips can calculate with `float` directly, for example many with the Cortex-M4 processor. They have the same marks as your PC, and also settings, such as the one for rounding.

An interrupt means that the chip leaves its present work for a moment, does something urgent, and then goes on. (Part 16 explains this.) If the urgent work also calculates with `float`, the chip must first store the intermediate results of the interrupted calculation, and fetch them again afterwards. This costs time and memory. Many projects therefore have the rule: no floating point in interrupts.
:::

## tgmath.h: one name for all types [Core]

`sqrt` is for `double`, `sqrtf` for `float`, `sqrtl` for `long double`, and `csqrt` for complex numbers. If you change the type of a variable, you have to change all names as well. If you forget one, you calculate with the wrong precision, and nobody warns you.

`tgmath.h` ("type-generic math") includes `math.h` and `complex.h`, and replaces the names by macros that look at the type of the argument:

```c file=generic.c flags="-lm"
#include <stdio.h>
#include <tgmath.h>

int main(void)
{
    float f = 2.0f;
    double d = 2.0;
    double complex z = -2.0;

    printf("float   %.10f, %zu bytes\n", (double)sqrt(f), sizeof sqrt(f));
    printf("double  %.10f, %zu bytes\n", sqrt(d), sizeof sqrt(d));
    printf("complex %.10f i, %zu bytes\n", cimag(sqrt(z)), sizeof sqrt(z));
    return 0;
}
```

```output for=generic.c
float   1.4142135382, 4 bytes
double  1.4142135624, 8 bytes
complex 1.4142135624 i, 16 bytes
```

Three times `sqrt`, and three different functions. `sizeof sqrt(f)` does not call the function. It only says how many bytes a result of this type has: 4 for a `float`, 8 for a `double`, and 16 for two `double`s. (The root of -2 is about 1.41 × i. That is why the last line shows the part with the i.) The first line shows the lower precision of `float`: after about seven digits, the result differs.

This is useful in code that is meant to run with `float` on a chip and with `double` on a PC: `typedef float number;`, and then only `number` and `sqrt` everywhere. For the PC, you change this one line to `typedef double number;`. In normal programs with nothing but `double`, it brings no advantage. How such macros are built, with `_Generic`, comes in [13-05](13-05-compatible-types-and-generic.md).

One trap: whole numbers count as `double` here. So `sqrt(2)` calls the version for `double`. And if a function has two arguments, a single `double` among them is enough. In `pow(f, 2)`, the 2 is a whole number, so the calculation is done with `double`, although `f` is a `float`. Write `pow(f, 2.0f)` if you want `float`.

## Mistakes everyone makes [Core]

::: mistake Forgetting to restore the rounding mode
```c file=left-over.c broken flags="-lm"
#include <fenv.h>
#include <stdio.h>

static double careful_sum(const double *list, int count)
{
    volatile double total = 0.0;

    fesetround(FE_UPWARD);
    for (int i = 0; i < count; i++) {
        total += list[i];
    }
    return total;
}

int main(void)
{
    const double prices[] = {0.1, 0.2, 0.3};

    printf("%.1f\n", 2.01);
    printf("%.1f\n", careful_sum(prices, 3));
    printf("%.1f\n", 2.01);
    return 0;
}
```

```output for=left-over.c
2.0
0.7
2.1
```

**What you see:** the same line prints 2.0 before the call, and 2.1 afterwards. And the sum of the prices, 0.6, appears as 0.7.

**Why:** `careful_sum` has changed the rounding mode, and not put it back. From then on, everything in the whole program is rounded up, even the output.

**Fixed:** `int old = fegetround();` at the beginning, and `fesetround(old);` at the end, on *every* way out of the function.

**How to avoid it:** treat each setting for the whole program like something borrowed: remember how it was, use it, and give it back in the same state. The same goes for the locale.
:::

::: mistake Using a function for ordinary numbers on a complex one
```c file=wrong-sister.c broken flags="-lm"
#include <complex.h>
#include <math.h>
#include <stdio.h>

int main(void)
{
    double complex z = 3.0 + 4.0 * I;

    printf("%.1f\n", fabs(z));
    return 0;
}
```

```output for=wrong-sister.c
3.0
```

```output for=wrong-sister.c tool=compiler
wrong-sister.c: In function ‘main’:
wrong-sister.c:9:22: warning: using floating-point absolute value function ‘fabs’ when argument is of complex type ‘complex double’ [-Wabsolute-value]
    9 |     printf("%.1f\n", fabs(z));
      |                      ^~~~
```

**What you see:** 3.0 in place of 5.0. GCC has noticed this one, because it knows `fabs` well.

**Why:** `fabs` wants a `double`. C converts the complex number by throwing its second part away. This is allowed. With an assignment such as `double x = z;`, it happens without any warning.

**Fixed:** `cabs(z)`. Or include `tgmath.h`: then `fabs(z)` looks at the type, and calls `cabs` by itself.

**How to avoid it:** compile code with complex numbers with `-Wconversion`. Then GCC reports each place in which a part gets lost.
:::

Some shorter ones:

- **`I` as a name of your own.** After `#include <complex.h>`, `I` is a macro. If you now write `double I = 2.5;` for an electric current, you get strange error messages, because the preprocessor replaces the name. If you need the name yourself, write `#undef I` after the include, and use `_Complex_I` for the number i.
- **`4i`** as in mathematics. GCC knows it as an extension. In standard C, it is `4.0 * I`.
- **`if (a < b)`** with complex numbers. This does not compile. Compare `cabs(a) < cabs(b)`.
- **`-ffast-math` together with `fenv.h`.** This option allows the compiler to ignore flags and modes.

::: wondering
**Does every compiler have complex numbers?** No. In C17, they are optional. If the macro `__STDC_NO_COMPLEX__` is defined, they are missing. Microsoft's compiler has only a form of its own, with other types.

**Why is the macro called `I`, and not `i`?** Because `i` is the most frequent name for a counter in the world. The type has a similar problem: some old programs already used `complex` as a name of their own. So the real keyword is `_Complex`, and `complex` is only a macro for it, which you get with the header.

**Do I have to know this for firmware?** Knowing that it exists is enough. For signal processing on chips, there are special libraries, and they mostly use two separate arrays or a small structure.
:::

## Finding a frequency [Deeper]

A sound is an even back and forth of the air. A computer measures it many times per second, and gets a long list of numbers. A high note goes back and forth quickly, a low one slowly. If two notes sound at the same time, both movements are added, and you can no longer see from the list which notes they were. How can a program find out?

Imagine an arrow that turns evenly, like the hand of a clock. To test for a certain note, let it turn exactly as fast as this note goes back and forth. Now go through the list of measured values. For each value, draw an arrow in the direction in which the hand is pointing *at this moment*, and as long as the value is large. (If the value is negative, the arrow points the opposite way.) Put all these arrows one behind the other.

- **The note is in the sound.** Then the values are large whenever the hand points in one certain direction, and negative whenever it points the opposite way. So all arrows point to about the same side. One behind the other, they lead far away from the start.
- **The note is not in the sound.** Then large values come in all directions of the hand. The arrows point here and there, and in the end, you are back at the start.

So the distance between start and end says how strongly the note is contained. Repeat this with other speeds of the hand, and you know all the notes. This is called the **discrete Fourier transform**.

An arrow is a point on the map, so a complex number. `cexp(angle * I)` is the arrow with the length 1 that points in the direction `angle`. (`cexp` is the sister of `exp` for complex numbers. That it gives just this arrow is a famous discovery by Leonhard Euler.) Multiplied by the measured value, it gets the right length. And putting arrows one behind the other is adding:

```c file=frequency.c flags="-lm"
#include <complex.h>
#include <math.h>
#include <stdio.h>

enum { SAMPLES = 32 };

static const double pi = 3.14159265358979323846;

/* How much of this rhythm is in the signal? turns: per SAMPLES values. */
static double strength(const double *signal, int turns)
{
    double complex sum = 0.0;

    for (int i = 0; i < SAMPLES; i++) {
        double angle = 2.0 * pi * turns * i / SAMPLES;

        sum += signal[i] * cexp(-angle * I);
    }
    return cabs(sum) * 2.0 / SAMPLES;
}

int main(void)
{
    double signal[SAMPLES] = {0.0};

    for (int i = 0; i < SAMPLES; i++) {     /* two notes at the same time */
        signal[i] = 3.0 * sin(2.0 * pi * 4 * i / SAMPLES)
                  + 1.5 * sin(2.0 * pi * 9 * i / SAMPLES);
    }
    for (int turns = 1; turns <= 10; turns++) {
        double s = strength(signal, turns);

        printf("%2d: %.2f ", turns, s);
        for (int k = 0; k < (int)lround(s * 10.0); k++) {
            printf("#");
        }
        printf("\n");
    }
    return 0;
}
```

```output for=frequency.c
 1: 0.00
 2: 0.00
 3: 0.00
 4: 3.00 ##############################
 5: 0.00
 6: 0.00
 7: 0.00
 8: 0.00
 9: 1.50 ###############
10: 0.00
```

The signal in this program is a list of 32 values. The first note goes back and forth 4 times during this list, and the second one 9 times. `strength` finds both, with the right strength, 3 and 1.5, and nothing else.

- `angle` is where the hand points at the value number `i`. During the whole list, it makes `turns` full turns.
- The minus sign lets the hand turn clockwise. This is only a convention. The distance would be the same without it.
- `2.0 / SAMPLES` at the end: for a note with the strength 1, the arrows lead exactly `SAMPLES / 2` steps away. The program divides by this number, and so gets the strength.

For each speed, the program goes through the whole list. With a million values and a million speeds, this would take far too long. There is a very clever method that gets the same result with much less work, the *fast Fourier transform*, FFT for short. It is in every telephone.

## The exact rules [Expert]

- `complex.h` and the type `_Complex` are optional since C11 (`__STDC_NO_COMPLEX__`). An additional purely imaginary type `_Imaginary` was allowed, but GCC does not have it.
- `x + y * I` is a calculation, and can go wrong if `y` is infinite. The number `I` is 0 + 1i. So `y` is multiplied by both parts, also by the 0, and infinity times 0 is NaN. The macro `CMPLX(x, y)` puts the two parts together without calculating.
- The access to flags and modes is only guaranteed where `#pragma STDC FENV_ACCESS ON` is active. GCC does not implement this pragma. With the options `-frounding-math` and `-ftrapping-math`, GCC is more careful with such calculations, but it does not promise everything that the pragma promises.
- `feraiseexcept(FE_INVALID)` sets a mark on purpose. With it, a function of your own can report an error in the same way as `math.h` does.
- `FLT_ROUNDS` from `float.h` tells you the present rounding mode as a number. 1 means "to the nearest". After a call of `fesetround`, it can have a different value.
- If a program does several things at the same time (in *threads*, Part 13), each of them has marks and modes of its own.
- Not every system has all the marks and modes. If one is missing, its macro is not defined. You can test this with `#ifdef FE_UPWARD`.
- C23 adds types for decimal floating-point numbers (optional), with rounding modes of their own, and the pragma `FENV_ROUND` for fixed rounding in a block.

## Exercises [Core]

Save your answers in `my-work/10-11/`, and check them from there with
`python3 ../../tools/try.py 10-11 1`. All of them need `-lm`.

::: exercise 1 Predict, then change
What does this program print?

```c file=ex1-start.c flags="-lm"
#include <complex.h>
#include <stdio.h>

int main(void)
{
    double complex z = 2.0 + 1.0 * I;

    z = z * I;
    printf("%.0f %.0f\n", creal(z), cimag(z));
    z = z * I;
    printf("%.0f %.0f\n", creal(z), cimag(z));
    return 0;
}
```

```output for=ex1-start.c predict
-1 2
-2 -1
```

Save it as `ex1.c`. Change it so that a loop turns the point by a quarter four times, and prints it each time. The last line is the starting point again: `2 1`.

::: hint
A quarter turn makes (-y, x) out of (x, y).
:::

::: solution
```c file=ex1.c flags="-lm"
#include <complex.h>
#include <stdio.h>

int main(void)
{
    double complex z = 2.0 + 1.0 * I;

    for (int i = 0; i < 4; i++) {
        z = z * I;
        printf("%.0f %.0f\n", creal(z), cimag(z));
    }
    return 0;
}
```

```output for=ex1.c
-1 2
-2 -1
1 -2
2 1
```
:::
:::

::: exercise 2 Complete the watched calculation
`mean_ratio` calculates the average of `a[i] / b[i]`. If anything went wrong on the way (division by zero, no valid result, or too large), it should hand back `false`, and leave `*result` alone. Do not check each division, but ask the processor once at the end. Complete it, and save the program as `ex2.c`.

```c file=ex2-starter.c starter flags="-lm"
#include <assert.h>
#include <fenv.h>
#include <stdbool.h>
#include <stdio.h>

static bool mean_ratio(const double *a, const double *b, int count, double *result)
{
    volatile double total = 0.0;        /* volatile: really calculate it */

    /* your code here */
    for (int i = 0; i < count; i++) {
        total += a[i] / b[i];
    }
    /* and here */
    *result = total / count;
    return true;
}

int main(void)
{
    const double a[] = {1.0, 9.0, 1e300};
    const double b[] = {2.0, 6.0, 1e-300};
    const double c[] = {1.0, 0.0, 1.0};
    double r = -1.0;

    assert(mean_ratio(a, b, 2, &r) && r == 1.0);
    assert(!mean_ratio(a, c, 2, &r) && r == 1.0);
    assert(!mean_ratio(a, b, 3, &r) && r == 1.0);
    assert(mean_ratio(a, b, 2, &r) && r == 1.0);
    printf("All tests passed.\n");
    return 0;
}
```

::: hint
Before the loop, `feclearexcept` with the three flags that interest you. After it, `fetestexcept` with the same ones.
:::

::: solution
```c file=ex2.c flags="-lm"
#include <assert.h>
#include <fenv.h>
#include <stdbool.h>
#include <stdio.h>

enum { TROUBLE = FE_DIVBYZERO | FE_INVALID | FE_OVERFLOW };

static bool mean_ratio(const double *a, const double *b, int count, double *result)
{
    volatile double total = 0.0;        /* volatile: really calculate it */

    feclearexcept(TROUBLE);
    for (int i = 0; i < count; i++) {
        total += a[i] / b[i];
    }

    double mean = total / count;

    if (fetestexcept(TROUBLE) != 0) {
        return false;
    }
    *result = mean;
    return true;
}

int main(void)
{
    const double a[] = {1.0, 9.0, 1e300};
    const double b[] = {2.0, 6.0, 1e-300};
    const double c[] = {1.0, 0.0, 1.0};
    double r = -1.0;

    assert(mean_ratio(a, b, 2, &r) && r == 1.0);
    assert(!mean_ratio(a, c, 2, &r) && r == 1.0);
    assert(!mean_ratio(a, b, 3, &r) && r == 1.0);
    assert(mean_ratio(a, b, 2, &r) && r == 1.0);
    printf("All tests passed.\n");
    return 0;
}
```

```output for=ex2.c
All tests passed.
```

The last test checks that the flags of the failed calculation before it have been deleted. For this task, by the way, `isfinite(mean)` would have been simpler. The flags are better where an infinity can disappear again on the way, for example in 1.0 / (1.0 / 0.0), which is 0.
:::
:::

::: exercise 3 Repair the range
The program adds 0.1 ten times, once with all roundings down and once up. The true sum, 1, must lie between the two results. It should print:

```
low is below 1: yes
high is above 1: yes
0.35 as usual: 0.3
```

There are three mistakes. In addition, declare `total` as `volatile`, as in the text. Save it as `ex3.c`. (0.35 is stored a tiny bit too small. That is why it becomes 0.3 with normal rounding.)

```c file=ex3-starter.c starter flags="-lm"
#include <fenv.h>
#include <stdio.h>

static double sum_of_tenths(int mode)
{
    volatile double tenth = 0.1;
    double total = 0.0;

    for (int i = 0; i < 10; i++) {
        total += tenth;
    }
    fesetround(mode);
    return total;
}

int main(void)
{
    double low = sum_of_tenths(FE_UPWARD);
    double high = sum_of_tenths(FE_UPWARD);

    printf("low is below 1: %s\n", low < 1.0 ? "yes" : "no");
    printf("high is above 1: %s\n", high > 1.0 ? "yes" : "no");
    printf("0.35 as usual: %.1f\n", 0.35);
    return 0;
}
```

::: hint
When does the mode have to be set so that it has an effect on the additions?
:::

::: hint
What does the last line of the output show if the mode is still "up"?
:::

::: solution
```c file=ex3.c flags="-lm"
#include <fenv.h>
#include <stdio.h>

static double sum_of_tenths(int mode)
{
    int old = fegetround();
    volatile double tenth = 0.1;
    volatile double total = 0.0;

    fesetround(mode);
    for (int i = 0; i < 10; i++) {
        total += tenth;
    }
    fesetround(old);
    return total;
}

int main(void)
{
    double low = sum_of_tenths(FE_DOWNWARD);
    double high = sum_of_tenths(FE_UPWARD);

    printf("low is below 1: %s\n", low < 1.0 ? "yes" : "no");
    printf("high is above 1: %s\n", high > 1.0 ? "yes" : "no");
    printf("0.35 as usual: %.1f\n", 0.35);
    return 0;
}
```

```output for=ex3.c
low is below 1: yes
high is above 1: yes
0.35 as usual: 0.3
```

The three: the mode was set only after the calculation; it was never put back; and `low` was calculated with the wrong direction. `total` is `volatile` here, so that the compiler does not move the additions to a place with a different mode.

A fine point: 0.1 itself is already rounded before the function starts, by a tiny amount upwards. For a really watertight range, this would have to be taken into account as well.
:::
:::

::: exercise 4 From an empty file
In [Math](10-04-math.md), you solved the equation a·x² + b·x + c = 0, and for some numbers the answer was "no solution". With complex numbers, there is always one. Write `ex4.c`:

```
./ex4 1 -5 6
x = 3.0000 +0.0000i
x = 2.0000 +0.0000i
./ex4 1 2 5
x = -1.0000 +2.0000i
x = -1.0000 -2.0000i
```

- Always print two solutions, first the one with `+` in front of the root, then the one with `-`. They may be the same.
- The formula is the old one: d = b² - 4·a·c, and then (-b + √d) / (2·a) and (-b - √d) / (2·a). Only the root is `csqrt` now, so d may be negative.
- For a wrong number of arguments, for something that is no number, for values outside of -1000000 to 1000000, and for a = 0, print `Usage: ex4 A B C (A must not be 0)` on `stderr`, and return 2.

::: hint
Every number has two roots: 3 and -3 for 9, and 2i and -2i for -4. `csqrt` hands back one of them. You get the other one by itself, because the formula uses the root once with `+` and once with `-`.
:::

::: hint
A result of `-0.0000` looks ugly. Add `0.0` to each part before you print it: -0.0 + 0.0 is 0.0.
:::

::: solution
```c file=ex4.c args="1 2 5" flags="-lm"
#include <complex.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

static const double limit = 1e6;

static bool parse_double(const char *text, double *result)
{
    char *end = NULL;
    double x = strtod(text, &end);

    if (end == text || *end != '\0' || !(x >= -limit && x <= limit)) {
        return false;
    }
    *result = x;
    return true;
}

static void print_solution(double complex x)
{
    printf("x = %.4f %+.4fi\n", creal(x) + 0.0, cimag(x) + 0.0);
}

int main(int argc, char *argv[])
{
    double a = 0.0;
    double b = 0.0;
    double c = 0.0;

    if (argc != 4 || !parse_double(argv[1], &a) || !parse_double(argv[2], &b)
        || !parse_double(argv[3], &c) || a == 0.0) {
        fprintf(stderr, "Usage: ex4 A B C (A must not be 0)\n");
        return 2;
    }

    double complex root = csqrt(b * b - 4.0 * a * c);

    print_solution((-b + root) / (2.0 * a));
    print_solution((-b - root) / (2.0 * a));
    return 0;
}
```

```output for=ex4.c
x = -1.0000 +2.0000i
x = -1.0000 -2.0000i
```

```output for=ex4.c args="1 -5 6"
x = 3.0000 +0.0000i
x = 2.0000 +0.0000i
```

```output for=ex4.c args="1 0 1"
x = 0.0000 +1.0000i
x = 0.0000 -1.0000i
```

```output for=ex4.c args="0 1 1" exit=2
Usage: ex4 A B C (A must not be 0)
```

The program has become *shorter* than the one from the chapter about math: the three cases have disappeared.
:::
:::

::: challenge 5 The most famous picture of mathematics
Take a point c on the map, and begin with z = 0. Calculate z = z² + c again and again. For some points c, z stays close to the middle forever. For others, it flies away. The set of all points that stay is called the **Mandelbrot set**, and its edge is endlessly rich in forms.

Write `ex5.c`, which draws it with characters:

- 21 lines with 61 characters each. In the line `row` (0 to 20) and the column `col` (0 to 60), c is the point with x = -2.1 + col × 0.05 and y = 1.0 - row × 0.1.
- For each point, calculate at most 50 steps. After each step, check whether `cabs(z) > 2.0`. If so, z has flown away. `steps` is then the number of steps so far, including this one.
- If z has not flown away after 50 steps, print `#`. Otherwise, print the character with the index `steps / 2` from the string `" .:-=+*"`, or the last one if `steps / 2` is too large.

::: hint
Three loops: rows, columns, steps. A function `static int steps_until_gone(double complex c)` that hands back 50 if the point stays makes it easy to follow.
:::

::: solution
```c file=ex5.c flags="-lm"
#include <complex.h>
#include <stdio.h>

enum { ROWS = 21, COLUMNS = 61, MAX_STEPS = 50 };

/* After how many steps does z leave the circle? MAX_STEPS: not at all. */
static int steps_until_gone(double complex c)
{
    double complex z = 0.0;

    for (int steps = 1; steps <= MAX_STEPS; steps++) {
        z = z * z + c;
        if (cabs(z) > 2.0) {
            return steps;
        }
    }
    return MAX_STEPS;
}

static char shade(int steps)
{
    static const char shades[] = " .:-=+*";
    const int last = (int)sizeof shades - 2;    /* without the end mark */

    if (steps == MAX_STEPS) {
        return '#';
    }
    return shades[steps / 2 < last ? steps / 2 : last];
}

int main(void)
{
    for (int row = 0; row < ROWS; row++) {
        for (int col = 0; col < COLUMNS; col++) {
            double complex c = -2.1 + col * 0.05 + (1.0 - row * 0.1) * I;

            putchar(shade(steps_until_gone(c)));
        }
        putchar('\n');
    }
    return 0;
}
```

```output for=ex5.c
        .....................::::::::--+=+#:::::.............
       ...................::::::::::-==**+=-::::::...........
      ..................:::::::::---=*####*=-::::::..........
     ................::::::::--=====+*####*+==---*:::........
    ...............::::::::---**#**##########******::........
    ............:::::::::---=**##################*--::.......
   ........:::::-*---------=+*###################*=*:::......
   ...:::::::::--+******+==+*#####################*=-::......
   .::::::::::--=+*#######**######################*-::::.....
   :::::-----=****#########*######################=-::::.....
  ##############################################*=--::::.....
   :::::-----=****#########*######################=-::::.....
   .::::::::::--=+*#######**######################*-::::.....
   ...:::::::::--+******+==+*#####################*=-::......
   ........:::::-*---------=+*###################*=*:::......
    ............:::::::::---=**##################*--::.......
    ...............::::::::---**#**##########******::........
     ................::::::::--=====+*####*+==---*:::........
      ..................:::::::::---=*####*=-::::::..........
       ...................::::::::::-==**+=-::::::...........
        .....................::::::::--+=+#:::::.............
```

The whole form comes from one single line, `z = z * z + c`. Choose a smaller piece of the edge and smaller steps, and new forms appear, as often as you like, until the 53 bits of a `double` are used up.
:::
:::

## Quiz [Core]

```quiz
Q: What is `creal(I * I)`?
- [ ] 1 :: That would be 1 × 1. But i is not 1.
- [x] -1 :: Yes. This is exactly the property that defines i.
- [ ] 0 :: This is the *other* part, `cimag(I * I)`.
why: Two quarter turns make a half turn: from 1 to -1.

Q: After a calculation, `fetestexcept(FE_INEXACT)` is not 0. What does this mean?
- [ ] The result is wrong :: It is as good as a `double` allows.
- [x] At least one result had to be rounded :: Yes. That is the normal case.
- [ ] A number was too large :: For this, there is `FE_OVERFLOW`.
why: Even 0.1 + 0.2 sets this flag.

Q: A function calls `fesetround(FE_DOWNWARD)`. What must it do before it returns?
- [x] Restore the mode that was set before :: Yes. Otherwise, the whole program goes on rounding down.
- [ ] Call `feclearexcept` :: This deletes marks, and does not change the mode.
- [ ] Nothing, the mode ends with the function :: It belongs to the processor, not to the function.
why: First `fegetround`, and at the end `fesetround(old)`.

Q: What does `sqrt(x)` calculate with `tgmath.h` if `x` is a `float`?
- [ ] the same as always, in `double` :: So it is with `math.h`.
- [x] `sqrtf(x)`, in `float` :: Yes. The macro looks at the type.
- [ ] `csqrt(x)` :: This is chosen for complex numbers.
why: The name stays, and the function changes.

Q: `double x = z;` with `double complex z = 5 + 2 * I;`. What is `x`?
- [ ] This does not compile :: The conversion is allowed.
- [ ] 7 :: The parts are not added.
- [x] 5, the second part is lost :: Yes, without a warning, unless you use `-Wconversion`.
why: Write `creal(z)` if you mean it. Then everybody sees that it is intended.
```

## Summary [Core]

::: summary
- `complex.h`: a complex number is a point with two parts. Adding moves it, multiplying turns it.
- The functions have a `c` in front: `cabs`, `csqrt`, `cexp`. `creal` and `cimag` hand back the parts.
- `fenv.h`: the processor marks division by zero, invalid, too large, too small and rounded. Clear, calculate, ask.
- `fesetround` changes the rounding for the *whole program*. Always put it back.
- `tgmath.h`: one name, and the type of the argument decides which function is called.
- Whatever you change globally, restore it before you leave.

| To do this | Write this |
|---|---|
| a complex number | `double complex z = 3.0 + 4.0 * I;` |
| its parts | `creal(z)`, `cimag(z)` |
| distance and angle | `cabs(z)`, `carg(z)` |
| delete the marks | `feclearexcept(FE_ALL_EXCEPT);` |
| ask for them | `fetestexcept(FE_DIVBYZERO \| FE_INVALID)` |
| change and restore rounding | `int old = fegetround(); fesetround(FE_UPWARD); ... fesetround(old);` |
| a function for each type | `#include <tgmath.h>` |
:::

With this, you have seen every corner of the standard library. Hardly anybody has all of it in their head, and you do not have to, either. You know what there is, and where to look it up. In the wrap-up of this part, the library goes to work: your thermostat learns to tell the time, writes a journal, and calculates from it how well it has heated.
