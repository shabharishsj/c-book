# Integer conversions

It is five degrees below zero. Is that less than ten degrees above? This program does not think so:

```c file=frost.c broken
#include <stdio.h>

int main(void)
{
    int temperature = -5;
    unsigned int limit = 10;

    if (temperature < limit) {
        printf("Below the limit. Heating on.\n");
    } else {
        printf("Warm enough.\n");
    }
    return 0;
}
```

```output for=frost.c
Warm enough.
```

Nothing overflowed, and no value is wrong. The reason is a conversion that nobody wrote and nobody sees. C does this all the time, in nearly every line you have written so far. Mostly it is just what you want. Sometimes it is what you see above.

There are three rules. If you know them, you can predict every such case. And there is a compiler option that shows you the dangerous ones.

::: goals
- Name the places where C converts a value without being asked
- Predict the type in which a calculation is done
- Recognise what can happen when a value is stored in a smaller type
- Use `-Wconversion` and decide what to do about its messages
:::

## Conversions that nobody wrote [Core]

A conversion turns a value of one type into a value of another one. You can ask for it with a cast: `(double)total`. That is an **explicit conversion**. But C also converts by itself, and that is an **implicit conversion**. It happens in four places:

| Where | Example | What is converted |
|---|---|---|
| storing | `double x = 5;` | the value, to the type of the variable |
| calling | `average(3, 4)` with `double` parameters | the arguments, to the types of the parameters |
| returning | `return 0.5;` in an `int` function | the value, to the return type |
| calculating and comparing | `3 + 0.5`, `a < b` | the operands, to a *common* type |

For the first three, the target is clear: there is a variable, a parameter or a return type. The interesting one is the fourth. The processor can only add or compare two values of the same type. So which type do they get, if they are different?

## Rule 1: small types become int [Core]

Before C calculates with a `char`, a `short`, a `bool`, or with types such as `uint8_t` and `int16_t`, it turns them into an `int`. This is called **integer promotion**. It happens even if both operands have the same small type:

```c file=promotion.c
#include <stdint.h>
#include <stdio.h>

int main(void)
{
    uint8_t a = 200;
    uint8_t b = 100;

    printf("%d\n", a + b);
    printf("%zu %zu\n", sizeof a, sizeof(a + b));
    return 0;
}
```

```output for=promotion.c
300
1 4
```

300 does not fit into a `uint8_t`, and still the result is right. The addition is done with two `int`s, and its result is an `int`, as `sizeof` shows: 4 bytes and not 1.

You have been using this rule for a long time without knowing it. `'A' + 1` is an `int`. And it is why `printf("%d", c)` works for a `char`: the value is already an `int` when `printf` gets it.

The rule never changes the value. An `int` has room for everything that these small types can hold.

## Rule 2: the smaller one becomes like the larger one [Core]

After the promotion, if the two types are still different, the "smaller" one is converted to the "larger" one. For this, C has an order of the types, called the **conversion rank**:

```flow alt="The order of the types from low to high: int, then long, then long long, then float, double and long double"
`int`: the lowest rank -> `long` -> `long long` -> `float` -> `double`: the highest rank
```

(Strictly speaking, the word "rank" is used only for the whole number types. But the idea is the same. `float` is a smaller relative of `double`, with only 4 bytes. More about it in [04-13](04-13-how-floating-point-works.md).)

| Expression | Is done with | Result |
|---|---|---|
| `int + long long` | `long long` | `long long` |
| `int * double` | `double` | `double` |
| `char + char` | `int` (rule 1) | `int` |
| `long long / float` | `float` | `float` |

You know the second line from [Part 2](02-05-numbers-with-a-decimal-point.md), and the first one from [the light-year exercise](04-06-integer-types-and-limits.md). Now they turn out to be the same rule. All three rules of this chapter together are called the **usual arithmetic conversions**.

Remember that C looks at **one operator at a time**. In `a * b + c`, first the types of `a` and `b` count, and only then the type of `c`. So if `a` and `b` are `int`s and only `c` is a `long long`, `a * b` is still calculated as an `int` and can overflow. The `long long` comes too late.

::: mental-model A table for two
Two people want to talk, but they speak different languages. One of them has to change over. C has a fixed order for that: the one with the "smaller" language always learns the larger one. In a larger language, everything can be said that could be said in the smaller one, so between whole numbers, nothing gets lost.

**Where this breaks down:** in two places. A very long whole number may be rounded when it becomes a `float` or a `double`, because these keep only a certain number of digits. And between a signed and an unsigned type of the same size, neither is larger. Each one has words that the other one does not have. C still picks one of them, and here something *can* get lost. That is rule 3.
:::

## Rule 3: with the same size, unsigned wins [Core]

What if an `int` meets an `unsigned int`? Both have the same rank and the same 32 bits, so neither is larger. The one has negative numbers, and the other one has the large positive ones. C decides: **the signed value is converted to unsigned.**

For values that are not negative, nothing happens. But what becomes of -5? It is converted by going round the circle that you know from [the last chapter](04-07-how-integers-are-stored.md):

```c file=minus-five.c broken
#include <stdio.h>

int main(void)
{
    int temperature = -5;
    unsigned int same_bits = (unsigned int)temperature;

    printf("%u\n", same_bits);
    printf("%d\n", -1 < 1);
    printf("%d\n", -1 < 1U);
    return 0;
}
```

```output for=minus-five.c tool=compiler
minus-five.c: In function ‘main’:
minus-five.c:10:23: warning: comparison of integer expressions of different signedness: ‘int’ and ‘unsigned int’ [-Wsign-compare]
   10 |     printf("%d\n", -1 < 1U);
      |                       ^
```

```output for=minus-five.c
4294967291
1
0
```

-5 becomes 4,294,967,291. And that is certainly not less than 10. This solves the riddle from the beginning:

```flow alt="temperature < limit: an int with minus 5 and an unsigned int with 10. Both have the same size, so rule 3: the int becomes unsigned. Minus 5 becomes 4294967291. Is 4294967291 less than 10? No. So the program prints Warm enough."
`temperature < limit`: an `int` with -5, an `unsigned int` with 10 -> Same size, so rule 3: -5 is converted to `unsigned int` -> -5 has become 4,294,967,291 -> `4294967291 < 10` is false -> The program prints "Warm enough." [bad]
```
The last line of `minus-five.c` shows it in the shortest form. `1U` is a 1 of the type `unsigned int`, and -1 is *not* less than that.

Here is the complete decision:

```flow alt="First, small types become int. Are the types the same now? Then done. Otherwise, if one has a higher rank, the other one is converted to it. If the sizes are the same and one is unsigned, the signed one becomes unsigned."
Rule 1: small types become `int` -> Are both types the same now? -yes-> Calculate with this type
Are both types the same now? -no-> Is one type larger? -yes-> Rule 2: both get the larger type
Is one type larger? -no-> Rule 3: both get the unsigned type
```

GCC sees the danger in comparisons. This is what it says about the program from the beginning, thanks to `-Wextra`:

```output for=frost.c tool=compiler
frost.c: In function ‘main’:
frost.c:8:21: warning: comparison of integer expressions of different signedness: ‘int’ and ‘unsigned int’ [-Wsign-compare]
    8 |     if (temperature < limit) {
      |                     ^
```

But it says nothing if you *calculate* with the two. `temperature + limit` is 5, because the sum goes once round the circle and arrives at the right place. But `temperature / limit` is 429,496,729 in place of 0, and GCC gives no warning.

```quiz
Q: `uint8_t a = 10; uint8_t b = 20;` What is `a - b`?
- [x] -10 :: Yes. After the promotion, it is a normal subtraction of two `int`s.
- [ ] 246, because the types are unsigned :: That would be the result if it were calculated with 8 bits. But first, both become `int`.
- [ ] Undefined behaviour :: No step leaves the range of an `int`.
why: Rule 1 comes first. With `unsigned int` in place of `uint8_t`, the result would be 4,294,967,286.

Q: `int n = -1; long long big = 1;` Is `n < big` true?
- [ ] No, because of rule 3 :: No unsigned type is involved here.
- [x] Yes. `n` becomes a `long long`, and -1 stays -1 :: Right. A larger signed type can hold all the values.
- [ ] It is implementation-defined :: The rule is the same everywhere.
why: Rule 2: the smaller type becomes the larger one, and nothing gets lost.
```

## Storing in a smaller type [Core]

In a calculation, the types grow. When the result is *stored*, it may have to shrink again. What happens to a value that does not fit?

| From | To | If the value does not fit |
|---|---|---|
| any whole number | an unsigned type | it goes round the circle, guaranteed |
| any whole number | a signed type | implementation-defined; GCC keeps the lowest bits, so the result can be negative |
| `double` | a whole number type | the part after the point is cut off; if the whole number that is left does not fit: **undefined** |
| `long long` | `double` | rounded to the nearest value that a `double` has |
| any number | `bool` | 0 stays 0, everything else becomes 1 |

```c file=narrow.c broken
#include <stdint.h>
#include <stdio.h>

int main(void)
{
    int reading = 300;
    long long views = 5000000000;

    uint8_t stored = reading;
    int counter = views;

    printf("%d\n", stored);
    printf("%d\n", counter);
    return 0;
}
```

```output for=narrow.c
44
705032704
```

300 became 44: a `uint8_t` has 256 patterns, and 300 - 256 = 44. And five billion views became 705 million. An `int` has 4,294,967,296 patterns, and 5,000,000,000 - 4,294,967,296 = 705,032,704. That is what "keeps the lowest bits" means: the part that needs more bits is gone. With our usual options, there is no warning. Such a conversion to a smaller type is called *narrowing*.

(The last row of the table is different. A `bool` does not keep the lowest bits. It only answers the question "is it 0 or not?")

### The option that tells you

From this chapter on, there is one more option for your command: **`-Wconversion`**. It warns about conversions in which a value may change. That includes conversions between signed and unsigned types, because there, too, a value can change.

```console
$ gcc -std=c17 -Wall -Wextra -Wpedantic -Wconversion narrow.c -o narrow
narrow.c: In function ‘main’:
narrow.c:9:22: warning: conversion from ‘int’ to ‘uint8_t’ {aka ‘unsigned char’} may change value [-Wconversion]
    9 |     uint8_t stored = reading;
      |                      ^~~~~~~
narrow.c:10:19: warning: conversion from ‘long long int’ to ‘int’ may change value [-Wconversion]
   10 |     int counter = views;
      |                   ^~~~~
```

It is not perfect. It does not report every dangerous place, as you will see under "Mistakes". And it also reports places that are harmless, because GCC does not know that a value is always small. That is why it is not part of `-Wall`. For each message, there are three possible answers:

1. **The type is too small.** Choose a larger one. This is the best answer, and often the right one.
2. **The value could really be too large.** Check it with an `if` before you store it.
3. **You know that it always fits.** Then say so with a cast. For example, a `reading` that is always from 0 to 1023, divided by 4, is at most 255. So you may write `uint8_t stored = (uint8_t)(reading / 4);`. The cast tells GCC, and also the next reader, that this is on purpose.

Do not use a cast just to make a message go away. A cast does not make a value fit. It only makes GCC silent.

From now on, compile with this command. It is long, but you type it once, and the Up arrow key does the rest:

`gcc -std=c17 -Wall -Wextra -Wpedantic -Wconversion -Wshadow file.c -o file`

(You know `-Wshadow` from [04-03](04-03-scope-and-lifetime.md): it reports hidden names. When you are searching for a mistake, add the sanitizers as before.)

::: in-firmware Where it matters every day
In firmware, small unsigned types are everywhere, and so rule 1 is, too. Two examples that every firmware developer has met:

`uint16_t ms = seconds * 1000;` On a chip with a 32-bit `int`, the product is worked out as an `int` and is right. But 66 seconds are 66,000 milliseconds, and a `uint16_t` ends at 65,535. So from 66 seconds on, the stored value is wrong.

Suppose that `position` is a `uint8_t` with the value 255. After `uint8_t next = position + 1;`, `next` is 0, because the value went round when it was stored. But the condition `if (position + 1 == 0)` is false: `position + 1` is an `int`, and so 256.
:::

::: fun-fact A bug that never existed
In the computer game *Civilization* from 1991, you play against famous leaders from history. Each of them has a number that says how aggressive they are. There is a famous story about one of them, the peaceful Gandhi: in the middle of the game, he suddenly attacks everybody with nuclear weapons. The reason, people say:

1. Gandhi's number was 1, the lowest of all.
2. When a country in the game became a democracy, 2 was subtracted from the number of its leader.
3. The number was stored in an unsigned type with 8 bits. The calculation gave -1, but when it was stored, it became 255.

The most peaceful leader became the most dangerous one.

It is a perfect example for this chapter. Unfortunately, it is not true. Sid Meier, who made the game, wrote in his memoirs in 2020 that this bug never existed. The story had appeared on the internet about twenty years after the game, and since then it has been told in countless articles and lectures. Also in programming, it is worth asking: has anybody checked that?
:::

## Mistakes everyone makes [Core]

::: mistake A cast that comes too late
```c file=late-cast.c broken
#include <stdio.h>

int main(void)
{
    int width = 100000;
    int height = 50000;

    long long area = (long long)(width * height);
    printf("%lld\n", area);
    return 0;
}
```

```output for=late-cast.c tool=sanitizer match="signed integer overflow" lines=1-1
late-cast.c:8:40: runtime error: signed integer overflow: 100000 * 50000 cannot be represented in type 'int'
```

**What you see:** without the sanitizer, 705032704 or something else. There is no warning.

**Why:** the brackets make sure that the multiplication is done first, with two `int`s. The overflow has already happened when the cast comes.

**Fixed:** `(long long)width * height`

**How to avoid it:** a cast belongs to an *operand*, not to the result.
:::

::: mistake Signed and unsigned in one comparison
You saw it in `frost.c`.

**Fixed, if possible:** make both signed. `int limit = 10;` is the simplest and best solution.

**Fixed, if one has to be unsigned:** ask first whether the signed one is negative. The short circuit protects the second part:

```c file=mixed-compare.c
#include <stdio.h>

int main(void)
{
    int temperature = -5;
    unsigned int limit = 10;

    if (temperature < 0 || (unsigned int)temperature < limit) {
        printf("Below the limit.\n");
    }
    return 0;
}
```

```output for=mixed-compare.c
Below the limit.
```

**How to avoid it:** never ignore `comparison of integer expressions of different signedness`.
:::

Some shorter ones:

- **`uint8_t sum = a + b;`** The addition is right, and the storing may cut it. Here, even `-Wconversion` is silent. GCC leaves out this case on purpose, because it is so common. So think of it yourself.
- **`if (sizeof(x) > -1)`.** `sizeof` gives an unsigned value, so -1 becomes the largest number there is, and the condition is false.
- **`char c = getchar();`** You know from [Part 3](03-05-repeating-with-while.md) that `getchar` hands back an `int`, because `EOF` is not a character. When it is stored in a `char`, `EOF` can become the same as a normal character.
- **Casts everywhere, "to be on the safe side".** They hide the real mistakes. The fewer there are, the more each one means.

::: wondering
**Do conversions cost time?** From `int` to `long long` or back, practically nothing. Between whole numbers and `double`, a little.

**Why did C not simply make the signed type win?** Then the large unsigned values would get lost. Some choice had to be made. Other languages, such as Rust and Swift, forbid the mixture altogether.

**Must I learn these rules by heart?** Learn the three sentences: small types become `int`, the smaller type is converted to the larger one, and with the same size, unsigned wins. For everything else, there is `-Wconversion`.
:::

::: tip Ask sizeof
If you are not sure in which type a calculation is done, let the program tell you: `printf("%zu\n", sizeof(a * b));`. If you see 4, the calculation is done with 32 bits, and if you see 8, with 64. It does not show you whether the type is signed. For that, you need the rules.
:::

## The rules in detail [Deeper]

The conversion rank of the whole number types, from low to high, is: `bool`, `char` types, `short`, `int`, `long`, `long long`. The signed and the unsigned version of a type have the same rank. An exact type such as `int32_t` is only another name for one of these types, so it has the same rank as that one.

For the promotion, the rule is: if an `int` can hold all the values of the small type, it becomes an `int`, and otherwise an `unsigned int`. On a chip whose `int` has 16 bits, a `uint16_t` therefore becomes an *unsigned* `int`. The same line of code can give different results there.

If a signed and an unsigned type meet after the promotion, there are three cases:

1. The unsigned one has at least the same rank: the signed one is converted to it. (That is rule 3.)
2. The signed one has a higher rank and can hold *all* values of the unsigned one: that one is used. So `long long` with `unsigned int` gives `long long`, and -5 stays -5.
3. The signed one has a higher rank, but *cannot* hold all the values: both become the unsigned version of the signed type. That happens with `long` and `unsigned int` on Windows, where both have 32 bits.

So whether `-1L < 1U` is true depends on the computer: on Linux it is, and on Windows it is not.

## A multiplication that may surprise you [Expert]

Rule 1 has a hidden trap that even experienced people do not know. Two values of the type `uint16_t` are multiplied:

`uint16_t a = 65535; uint16_t b = 65535; uint32_t c = a * b;`

All types are unsigned, and the result would fit into a `uint32_t`. But by rule 1, both become a *signed* `int`. The product 4,294,836,225 is larger than `INT_MAX`, so this is a signed overflow, and undefined behaviour. The solution is to make one of them larger and unsigned first: `(uint32_t)a * b`.

The same rule applies to the operators for single bits, and there it causes surprises, too. You will meet them in [04-12](04-12-bitwise-basics.md).

## Exercises [Core]

Save your answers in `my-work/04-08/`, and check them from there with
`python3 ../../tools/try.py 04-08 1`. Compile them with `-Wconversion` as well.

::: exercise 1 Predict, then change
For each `printf`, first say which type the expression has, and then what is printed.

```c file=ex1-start.c
#include <stdint.h>
#include <stdio.h>

int main(void)
{
    uint8_t small = 250;
    int normal = 7;
    long long big = 3;

    printf("%d\n", small + 10);
    printf("%d\n", normal / 2);
    printf("%.1f\n", normal / 2.0);
    printf("%zu\n", sizeof(normal * big));
    printf("%zu\n", sizeof(small + small));
    return 0;
}
```

```output for=ex1-start.c predict
260
3
3.5
8
4
```

Save it as `ex1.c`, and change the type of *one* variable in its declaration, so that the last line also prints 8. The other lines stay as they are. (For that, you also have to change the letters in one of the format strings.)

::: hint
`sizeof(small + small)` should be 8. Which type does `small` need?
:::

::: hint
Which type has 8 bytes? The sum `small + 10` then has this type as well, and needs other letters for printing.
:::

::: solution
```c file=ex1.c
#include <stdio.h>

int main(void)
{
    long long small = 250;
    int normal = 7;
    long long big = 3;

    printf("%lld\n", small + 10);
    printf("%d\n", normal / 2);
    printf("%.1f\n", normal / 2.0);
    printf("%zu\n", sizeof(normal * big));
    printf("%zu\n", sizeof(small + small));
    return 0;
}
```

```output for=ex1.c
260
3
3.5
8
8
```
:::
:::

::: exercise 2 Complete the mixer
A colour value goes from 0 to 255. `mix` should hand back the middle of two colour values, and `brighter` should add 50, but never go above 255. Save the program as `ex2.c` and complete it. The parameters and the return types stay as they are.

```c file=ex2-starter.c starter
#include <assert.h>
#include <stdint.h>
#include <stdio.h>

uint8_t mix(uint8_t a, uint8_t b)
{
    return a;
}

uint8_t brighter(uint8_t colour)
{
    return colour;
}

int main(void)
{
    assert(mix(0, 100) == 50);
    assert(mix(200, 250) == 225);
    assert(mix(255, 255) == 255);
    assert(brighter(100) == 150);
    assert(brighter(205) == 255);
    assert(brighter(230) == 255);
    printf("All tests passed.\n");
    return 0;
}
```

::: hint
Does `a + b` overflow in the first function? Think of rule 1. The result of the calculation is an `int`. To hand it back without a message from `-Wconversion`, write a cast to `uint8_t` around the whole expression.
:::

::: hint
In the second one, store the sum in an `int`, compare, and only then hand it back, with a cast.
:::

::: solution
```c file=ex2.c
#include <assert.h>
#include <stdint.h>
#include <stdio.h>

uint8_t mix(uint8_t a, uint8_t b)
{
    return (uint8_t)((a + b) / 2);
}

uint8_t brighter(uint8_t colour)
{
    int sum = colour + 50;

    return (uint8_t)(sum > 255 ? 255 : sum);
}

int main(void)
{
    assert(mix(0, 100) == 50);
    assert(mix(200, 250) == 225);
    assert(mix(255, 255) == 255);
    assert(brighter(100) == 150);
    assert(brighter(205) == 255);
    assert(brighter(230) == 255);
    printf("All tests passed.\n");
    return 0;
}
```

```output for=ex2.c
All tests passed.
```

Both casts say: "I have made sure that it fits."
:::
:::

::: exercise 3 Repair the meter
This program should print the three lines below. It has three mistakes that have to do with conversions. GCC reports one of them with the usual options, and one more with `-Wconversion`. Save it as `ex3.c`.

```
still in credit: 0
total: 3000000000
average: 2.5
```

```c file=ex3-starter.c starter
#include <stdio.h>

int main(void)
{
    int balance = -20;
    unsigned int minimum = 0;
    int price = 1500000;
    int pieces = 2000;

    printf("still in credit: %d\n", balance >= minimum);

    int total = (long long)price * pieces;
    printf("total: %d\n", total);

    double average = (double)(5 / 2);
    printf("average: %.1f\n", average);
    return 0;
}
```

::: hint
What becomes of -20 when it meets an unsigned value?
:::

::: hint
The second calculation is right, but where is the result stored? In the third one, the cast comes too late.
:::

::: solution
```c file=ex3.c
#include <stdio.h>

int main(void)
{
    int balance = -20;
    int minimum = 0;
    int price = 1500000;
    int pieces = 2000;

    printf("still in credit: %d\n", balance >= minimum);

    long long total = (long long)price * pieces;
    printf("total: %lld\n", total);

    double average = (double)5 / 2;
    printf("average: %.1f\n", average);
    return 0;
}
```

```output for=ex3.c
still in credit: 0
total: 3000000000
average: 2.5
```
:::
:::

::: exercise 4 From an empty file
Write a program `ex4.c` that shows what is left of a number when it is stored in smaller types. It reads a whole number (as a `long long`) and prints its value after a cast to `int32_t`, `int16_t`, `uint8_t` and `bool`:

```
Number: 70000
int32_t: 70000
int16_t: 4464
uint8_t: 112
bool:    1
```

For a wrong input, return 1. Before you run it, work out the values for 70000 and for 256 on paper.

::: hint
For the first three, the lowest 32, 16 and 8 bits remain. 70000 - 65536 is 4464.
:::

::: hint
The letters for reading a `long long` are `%lld`. All four results can be printed with `%d`: the three small types become an `int` by rule 1, and an `int32_t` *is* an `int` on your computer.
:::

::: solution
```c file=ex4.c input="70000\n"
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

int main(void)
{
    long long number = 0;

    printf("Number: ");
    if (scanf("%lld", &number) != 1) {
        return 1;
    }
    printf("int32_t: %d\n", (int32_t)number);
    printf("int16_t: %d\n", (int16_t)number);
    printf("uint8_t: %d\n", (uint8_t)number);
    printf("bool:    %d\n", (bool)number);
    return 0;
}
```

```output for=ex4.c
Number: 70000
int32_t: 70000
int16_t: 4464
uint8_t: 112
bool:    1
```

```output for=ex4.c input="256\n"
Number: 256
int32_t: 256
int16_t: 256
uint8_t: 0
bool:    1
```

```output for=ex4.c input="-1\n"
Number: -1
int32_t: -1
int16_t: -1
uint8_t: 255
bool:    1
```

256 is a dangerous number: as a `uint8_t` it is 0, and so false. As a `bool` it is true.
:::
:::

::: challenge 5 A comparison you can trust
Write a function `bool is_less(int a, unsigned int b)` that gives the *mathematically* right answer for all values, without a warning, also with `-Wconversion`. Test it with `assert` for at least these cases: -5 and 10, 10 and 5, 5 and 5, -1 and 0, `INT_MAX` and `UINT_MAX`, and 0 and 0. Do not use `long long`.

After that, `main` prints a small table that compares your function with the simple comparison `a < b`. For the simple one, write `(unsigned int)a < b`. That is what C does by itself anyway, but with the cast, GCC is silent. Print exactly these three rows:

```
        a          b  right  simple
       -5         10      1       0
        3         10      1       1
       -1 4294967295      1       0
```

The columns are 9, 10, 7 and 8 places wide, with one space between the first two.

::: hint
For a negative `a`, the answer is always the same. For all others, the conversion does no harm.
:::

::: hint
For the table, write a function `void print_row(int a, unsigned int b)`, and call it three times. The format string for a row is `"%9d %10u%7d%8d\n"`. For the headline, use the same widths with `%s`: `printf("%9s %10s%7s%8s\n", "a", "b", "right", "simple");`.
:::

::: solution
```c file=ex5.c
#include <assert.h>
#include <limits.h>
#include <stdbool.h>
#include <stdio.h>

bool is_less(int a, unsigned int b)
{
    return a < 0 || (unsigned int)a < b;
}

void test_is_less(void)
{
    assert(is_less(-5, 10));
    assert(!is_less(10, 5));
    assert(!is_less(5, 5));
    assert(is_less(-1, 0));
    assert(is_less(INT_MAX, UINT_MAX));
    assert(!is_less(0, 0));
    assert(is_less(INT_MIN, 0));
}

void print_row(int a, unsigned int b)
{
    printf("%9d %10u%7d%8d\n", a, b, is_less(a, b), (unsigned int)a < b);
}

int main(void)
{
    test_is_less();
    printf("%9s %10s%7s%8s\n", "a", "b", "right", "simple");
    print_row(-5, 10);
    print_row(3, 10);
    print_row(-1, UINT_MAX);
    return 0;
}
```

```output for=ex5.c
        a          b  right  simple
       -5         10      1       0
        3         10      1       1
       -1 4294967295      1       0
```
:::
:::

## Quiz [Core]

```quiz
Q: `char a = 100; char b = 100;` In which type is `a + b` calculated?
- [ ] `char`, so it overflows :: Small types are promoted first.
- [ ] That depends on the variable in which the result is stored :: The left side has no influence on the calculation.
- [x] `int` :: Yes. The result is 200, and it is an `int`.
why: Rule 1: before each calculation, small types become `int`.

Q: `int a = -1; unsigned int b = 1;` What is `a < b`?
- [ ] 1, because -1 is less than 1 :: In mathematics, yes. In C, `a` is converted first.
- [x] 0, because `a` becomes a very large unsigned number :: Yes. Rule 3.
- [ ] Undefined behaviour :: The conversion is defined exactly.
why: With the same size, the unsigned type wins.

Q: `-Wconversion` warns about a line. What is the best reaction?
- [ ] Always add a cast :: Then the message is gone, and the mistake may still be there.
- [x] Think about which values can occur, and then choose a larger type, a check or a cast :: Yes.
- [ ] Turn off the option again :: Some of its messages are harmless, but you do not know which until you have looked.
why: The message is a question: "Do you know what happens here?"

Q: How do you multiply two `int`s so that the result may be larger than an `int`?
- [ ] `long long r = a * b;` :: The multiplication is done with `int`.
- [ ] `long long r = (long long)(a * b);` :: The same. The cast comes after the multiplication.
- [x] `long long r = (long long)a * b;` :: Yes. One larger operand is enough.
why: The type of the operands decides, one operator at a time.
```

## Summary [Core]

::: summary
- C converts values by itself: when storing, calling, returning and calculating.
- Rule 1: types smaller than `int` become `int` first.
- Rule 2: the smaller type is converted to the larger one.
- Rule 3: with the same size, the signed value becomes unsigned. Negative numbers then become very large.
- Storing in a smaller type can change the value. `-Wconversion` shows most of these places.

| You write | It is done with |
|---|---|
| `uint8_t + uint8_t` | `int` |
| `int + long long` | `long long` |
| `int + double` | `double` |
| `int < unsigned int` | `unsigned int` (careful!) |
| `(long long)a * b` | `long long` |
:::

You can now see what C does with your values. The next chapter is practical: how to write conversions that are safe for every input, and what a rocket has to do with it.
