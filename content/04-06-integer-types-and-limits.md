# Integer types and limits

Below each video, YouTube shows how often it has been watched. For each video, a computer has to store this number. When YouTube was built, its engineers chose a whole number with 32 bits for it. The largest value is 2,147,483,647. You know this number from [the chapter on undefined behaviour](02-08-when-c-makes-no-promise.md): it is the largest `int`. Who would
watch one video more than two billion times?

The engineers did not expect it either. But in 2014, the music video "Gangnam Style" by the singer PSY had nearly 2.1 billion views, and the number was still growing. At the beginning of December, YouTube wrote about it: they had never thought that a video would be watched more often than a 32-bit integer can count. But that had been before they met PSY.

The message was partly a joke. The engineers had seen the problem months before, and had changed the counter to 64 bits. So nothing broke. But the limit was real.

What would you have done as an engineer at YouTube? You need a type with more room. C has a whole family of them, and this chapter introduces it.

::: goals
- Choose a whole number type that is large enough
- Find out the size and the limits of a type
- Print and read each type with the right letters
- Know when to use the types with exact sizes, such as `int32_t`
:::

## The family [Core]

An `int` is only one of several types for whole numbers. They differ in the number of bytes they use, and so in the largest number they can hold:

```c file=sizes.c
#include <stdio.h>

int main(void)
{
    printf("char:      %zu\n", sizeof(char));
    printf("short:     %zu\n", sizeof(short));
    printf("int:       %zu\n", sizeof(int));
    printf("long:      %zu\n", sizeof(long));
    printf("long long: %zu\n", sizeof(long long));
    return 0;
}
```

```output for=sizes.c
char:      1
short:     2
int:       4
long:      8
long long: 8
```

`sizeof` is an operator that tells you how many bytes a type, or a variable, takes up in memory. Its result needs the letters `%zu`. More about both in a moment.

You know from [the chapter on binary](01-06-binary-and-hex.md) that each bit doubles the number of patterns. So twice as many bytes do not give you a range that is twice as large, but an enormously larger one:

| Type | Bytes on a 64-bit PC with Linux | Largest value |
|---|---|---|
| `short` | 2 | 32,767 |
| `int` | 4 | about 2.1 billion |
| `long` | 8 | about 9.2 billion billion |
| `long long` | 8 | about 9.2 billion billion |

With a `long long`, YouTube can count for a while. If all people on Earth, more than 8 billion, watched a video once a second, it would take more than thirty years until the counter is full.

**These sizes are not the same everywhere.** They are implementation-defined. The C standard only promises a minimum for each type, and that none is smaller than the one before it:

(A "64-bit" computer is one whose processor works with 64 bits in one step. Arm Cortex-M is a family of small chips. You will use one of them in Part 16.)

| Type | At least | Linux, 64 bit | Windows, 64 bit | Arm Cortex-M |
|---|---|---|---|---|
| `short` | 16 bits | 16 | 16 | 16 |
| `int` | 16 bits | 32 | 32 | 32 |
| `long` | 32 bits | 64 | **32** | **32** |
| `long long` | 64 bits | 64 | 64 | 64 |

Look at `long`. On Linux, it holds the views of the video, and on Windows, it does not. That is why many people avoid `long`. If you need more than an `int`, take `long long`. It has at least 64 bits everywhere.

::: mental-model Boxes of different sizes
The types are boxes for numbers, in sizes S, M, L and XL. A small box saves room, but a large number does not fit into it. And there is one more thing: the shops in different countries do not agree on how large "L" is. They only agree that L is not smaller than M.

**Where this breaks down:** if you put too much into a real box, it does not close, and you notice. C does not stop you. What does not fit is cut off, or the result is nonsense, and often there is no message.
:::

### With and without a sign

`short`, `int`, `long` and `long long` can hold negative numbers. They are called **signed**. (`char` is a special case. It comes at the end of the chapter.) Each of them also exists in an `unsigned` version, which has no negative numbers. All patterns of bits are then used for numbers from 0 upwards, so the largest value is about twice as large:

| Type | Smallest | Largest (32 bits) |
|---|---|---|
| `int` | -2,147,483,648 | 2,147,483,647 |
| `unsigned int` | 0 | 4,294,967,295 |

That sounds practical for things that cannot be negative, such as ages. But unsigned types have traps of their own, and [04-09](04-09-safe-conversions.md) is about them. **For counting and calculating, stay with `int`** (or `long long`). Unsigned types are for bits, for bytes, and for numbers that have to begin again at 0 after the largest value, as a clock does after 23:59.

## Asking for the limits [Core]

You do not have to remember the limits. The header `limits.h` has a name for each of them:

```c file=limits.c
#include <limits.h>
#include <stdio.h>

int main(void)
{
    printf("int:          %d to %d\n", INT_MIN, INT_MAX);
    printf("unsigned int: 0 to %u\n", UINT_MAX);
    printf("long long:    %lld to %lld\n", LLONG_MIN, LLONG_MAX);
    printf("bits in a byte: %d\n", CHAR_BIT);
    return 0;
}
```

```output for=limits.c
int:          -2147483648 to 2147483647
unsigned int: 0 to 4294967295
long long:    -9223372036854775808 to 9223372036854775807
bits in a byte: 8
```

On another computer, the same program may print other numbers. That is the point: your program asks, and does not guess.

With these names, you can check *before* a calculation whether the result will fit. Look at the order here:

```c file=safe-add.c
#include <limits.h>
#include <stdbool.h>
#include <stdio.h>

/* Can a and b be added without an overflow? Both must be 0 or larger. */
bool can_add(int a, int b)
{
    return a <= INT_MAX - b;
}

int main(void)
{
    printf("%d\n", can_add(2000000000, 100000000));
    printf("%d\n", can_add(2000000000, 200000000));
    return 0;
}
```

```output for=safe-add.c
1
0
```

It would be wrong to test `a + b <= INT_MAX`. The addition itself would overflow, and then it is too late. So take `b` away on both sides: `a <= INT_MAX - b` asks the same question. And this subtraction can never go wrong, because `b` is not negative. In general: rewrite the question until no step can become too large. You did the same with [the middle of two numbers](02-08-when-c-makes-no-promise.md).

::: bug-story The year 2038
Many computers store the time as one number: the seconds since 1 January 1970. For a long time, this number was a signed integer of 32 bits. When will it be full? 2,147,483,647 seconds are a little more than 68 years, and 1970 + 68 is 2038. So on 19 January 2038, at 3:14 in the morning (world time), the largest value is reached.

What happens one second later? In C, a signed overflow is undefined. But in practice, the processor simply adds 1 to the pattern of bits, and the new pattern means -2,147,483,648, the smallest value. (The [next chapter](04-07-how-integers-are-stored.md) shows why.) That means "68 years *before* 1970". So devices that still count like this may believe that it is the year 1901. Then a door lock may think that every key is not valid yet, and a machine that waits for "in one hour" waits for more than a hundred years.

Modern PCs have changed to 64 bits. But small devices are often built today and stay in walls, cars and machines for twenty years. Somebody who writes firmware now has to think of 2038 now.
:::

## Printing and reading them [Core]

Each type needs its own letters in the format string. For the larger types, `l` or `ll` comes before the `d`:

| Type | `printf` and `scanf` |
|---|---|
| `int` | `%d` |
| `unsigned int` | `%u` |
| `long` | `%ld` |
| `long long` | `%lld` |
| `unsigned long long` | `%llu` |
| the result of `sizeof` (type `size_t`) | `%zu` |

With the wrong letters, the behaviour is undefined. Fortunately, GCC reports it, and it even suggests the right ones:

```c file=wrong-format.c broken
#include <stdio.h>

int main(void)
{
    long long views = 5000000000;

    printf("%d\n", views);
    return 0;
}
```

```output for=wrong-format.c tool=compiler
wrong-format.c: In function ‘main’:
wrong-format.c:7:14: warning: format ‘%d’ expects argument of type ‘int’, but argument 2 has type ‘long long int’ [-Wformat=]
    7 |     printf("%d\n", views);
      |             ~^     ~~~~~
      |              |     |
      |              int   long long int
      |             %lld
```

A **literal** is a value that you write directly into the source code, such as `5000000000`. Large literals are no problem. If a number does not fit into an `int`, the compiler gives it a larger type by itself. But there is a trap in *calculations*. This program should print how many milliseconds (thousandths of a second) a month has:

```c file=literal.c broken
#include <stdio.h>

int main(void)
{
    long long ms_per_month = 30 * 24 * 60 * 60 * 1000;

    printf("%lld\n", ms_per_month);
    return 0;
}
```

```output for=literal.c tool=compiler
literal.c: In function ‘main’:
literal.c:5:48: warning: integer overflow in expression of type ‘int’ results in ‘-1702967296’ [-Woverflow]
    5 |     long long ms_per_month = 30 * 24 * 60 * 60 * 1000;
      |                                                ^
```

The variable is large enough, and still the result is wrong. You know the reason from [the division of two `int`s](02-05-numbers-with-a-decimal-point.md): C works out the right side first, and does not look at the type on the left. All the factors are `int`, so it calculates with `int`, and that overflows. The number in the warning, -1702967296, is what is left of the result.

The solution is to give the first factor a larger type. For literals, there are **suffixes**, letters at the end: `30LL` is a 30 of the type `long long`. For a variable, use a cast.

```c file=literal-fixed.c
#include <stdio.h>

int main(void)
{
    int days = 30;
    long long a = 30LL * 24 * 60 * 60 * 1000;
    long long b = (long long)days * 24 * 60 * 60 * 1000;

    printf("%lld %lld\n", a, b);
    return 0;
}
```

```output for=literal-fixed.c
2592000000 2592000000
```

Because C works from left to right, one `long long` at the *beginning* is enough. Each following step then has a `long long` on its left side.

| Suffix | Type | Example |
|---|---|---|
| `U` | `unsigned int` | `255U` |
| `L` | `long` | `100L` |
| `LL` | `long long` | `5000000000LL` |
| `ULL` | `unsigned long long` | `1ULL` |

Write them as capital letters. A small `l` looks like the digit 1.

```quiz
Q: `int a = 100000; long long square = a * a;` What happens? (An `int` has 32 bits.)
- [x] The multiplication overflows, because both operands are `int` :: Yes. `(long long)a * a` is right.
- [ ] `square` is 10,000,000,000 :: That number would fit into `square`, but it is never worked out correctly.
- [ ] GCC reports an error :: Not even a warning, because the value of `a` could be small.
why: The type of the variable on the left has no influence on the calculation.
```

### The whole family in one table

Now you can read the complete list. This program lets the computer print it, so the numbers are certainly right for this system:

```c file=family.c
#include <limits.h>
#include <stdio.h>

int main(void)
{
    printf("signed char         %d to %d\n", SCHAR_MIN, SCHAR_MAX);
    printf("unsigned char       0 to %d\n", UCHAR_MAX);
    printf("short               %d to %d\n", SHRT_MIN, SHRT_MAX);
    printf("unsigned short      0 to %d\n", USHRT_MAX);
    printf("int                 %d to %d\n", INT_MIN, INT_MAX);
    printf("unsigned int        0 to %u\n", UINT_MAX);
    printf("long                %ld to %ld\n", LONG_MIN, LONG_MAX);
    printf("unsigned long       0 to %lu\n", ULONG_MAX);
    printf("long long           %lld to %lld\n", LLONG_MIN, LLONG_MAX);
    printf("unsigned long long  0 to %llu\n", ULLONG_MAX);
    printf("char                %d to %d\n", CHAR_MIN, CHAR_MAX);
    return 0;
}
```

```output for=family.c
signed char         -128 to 127
unsigned char       0 to 255
short               -32768 to 32767
unsigned short      0 to 65535
int                 -2147483648 to 2147483647
unsigned int        0 to 4294967295
long                -9223372036854775808 to 9223372036854775807
unsigned long       0 to 18446744073709551615
long long           -9223372036854775808 to 9223372036854775807
unsigned long long  0 to 18446744073709551615
char                -128 to 127
```

`long` and `long long` have the same limits here, because both have 8 bytes on this system. On Windows, `long` would have the limits of `int`.

And this is how you work with each of them:

| Type | Bytes on Linux, 64 bit | Names of the limits | `printf` | `scanf` |
|---|---|---|---|---|
| `char` | 1 | `CHAR_MIN`, `CHAR_MAX` | `%c`, or `%d` for the number | `%c` |
| `signed char` | 1 | `SCHAR_MIN`, `SCHAR_MAX` | `%d` | `%hhd` |
| `unsigned char` | 1 | `UCHAR_MAX` | `%d` | `%hhu` |
| `short` | 2 | `SHRT_MIN`, `SHRT_MAX` | `%d` | `%hd` |
| `unsigned short` | 2 | `USHRT_MAX` | `%d` | `%hu` |
| `int` | 4 | `INT_MIN`, `INT_MAX` | `%d` | `%d` |
| `unsigned int` | 4 | `UINT_MAX` | `%u` | `%u` |
| `long` | 8 | `LONG_MIN`, `LONG_MAX` | `%ld` | `%ld` |
| `unsigned long` | 8 | `ULONG_MAX` | `%lu` | `%lu` |
| `long long` | 8 | `LLONG_MIN`, `LLONG_MAX` | `%lld` | `%lld` |
| `unsigned long long` | 8 | `ULLONG_MAX` | `%llu` | `%llu` |

Three things to notice:

- An unsigned type has no name for its smallest value, because this is always 0.
- For the types that are smaller than `int`, the letters for `printf` and for `scanf` are not the same. The compiler turns each small number into an `int` before it hands it to `printf`, so `%d` is right. But `scanf` has to *store* the number, and must know how much room there is. One `h` in front means one size smaller than `int`, so `%hd` is for a `short`. Two of them mean two sizes smaller, so `%hhd` is for a `signed char`.
- `char` is a special case. Whether it can be negative depends on the system. Here, it goes from -128 to 127. On a Cortex-M, it goes from 0 to 255 with GCC. That is why there are `signed char` and `unsigned char` for small numbers.

`bool` is a whole number type as well, with only two values, 0 and 1. You do not have to learn this table by heart. Come back when you need it. Much later, when you know many more types, [a chapter in Part 13](13-23-all-types-and-specifiers.md) continues it.

## Types with exact sizes [Core]

Sometimes "at least 16 bits" is not good enough. Suppose that two devices send each other numbers, and each number has exactly 2 bytes. Or a file contains numbers of exactly 4 bytes. Then you need to be sure. For this, there is the header `stdint.h`:

| Type | Exactly | Range |
|---|---|---|
| `int8_t` | 8 bits | -128 to 127 |
| `uint8_t` | 8 bits | 0 to 255 |
| `int16_t` | 16 bits | -32,768 to 32,767 |
| `uint16_t` | 16 bits | 0 to 65,535 |
| `int32_t`, `uint32_t` | 32 bits | like `int` and `unsigned int` on a PC |
| `int64_t`, `uint64_t` | 64 bits | like `long long` and `unsigned long long` |

The names are easy to read: `u` for unsigned, then the number of bits, and `_t` for "type". On the computer, `int32_t` is simply another name for one of the normal types, whichever has 32 bits there.

How do you print them, if you do not know which type is behind the name? The header `inttypes.h` has a name for each format. It looks strange, but it is always right:

```c file=exact.c
#include <inttypes.h>
#include <stdio.h>

int main(void)
{
    uint8_t level = 200;
    int32_t height = -431;
    uint64_t distance = 149597870700;

    printf("level:    %d\n", level);
    printf("height:   %" PRId32 " m\n", height);
    printf("distance: %" PRIu64 " m\n", distance);
    return 0;
}
```

```output for=exact.c
level:    200
height:   -431 m
distance: 149597870700 m
```

Take it apart, step by step:

1. `PRId32` is a name for a short text: the letters that `printf` needs for an `int32_t`. On this computer, it is `"d"`. On another one, it may be `"ld"`.
2. So the compiler sees three texts next to each other: `"height: %"`, `"d"` and `" m\n"`.
3. When texts stand next to each other in C, the compiler joins them. The result is `"height: %d m\n"`.

That is why the `%` stands at the end of the first text: the letters follow directly. All these names are built in the same way: `PRI`, then `d` for signed or `u` for unsigned, then the number of bits. So `PRIu64` is for a `uint64_t`.

 `inttypes.h` includes `stdint.h`, so you need only one of them. For the types with 8 and 16 bits, `%d` is fine, because they are turned into an `int` before `printf` gets them.

When should you use which?

```flow alt="Does the exact number of bits matter, for hardware, files or messages? Then use stdint.h. If not, can the number exceed two billion? Then use long long. Otherwise int."
Does the exact number of bits matter? -yes-> `int32_t`, `uint8_t` and so on
Does the exact number of bits matter? -no-> Can it be larger than 2 billion? -yes-> `long long`
Can it be larger than 2 billion? -no-> `int`
```

::: in-firmware The normal case
On a PC, exact sizes are an exception. In firmware, they are the rule. Memory is short, so a value from 0 to 255 is stored in a `uint8_t`. The places through which a program controls the chip, its *registers*, have exactly 8, 16 or 32 bits, and a message over a wire has an exact number of bytes. And the same code should run on a chip whose `int` has only 16 bits. In Parts 16 to 19, you will see `uint32_t` on nearly every page.
:::

## sizeof and size_t [Core]

`sizeof` looks like a function, but it is an operator. The compiler works it out while it compiles. It can be used in two ways:

```c file=sizeof.c
#include <stdio.h>

int main(void)
{
    double price = 9.99;

    printf("%zu\n", sizeof(double));
    printf("%zu\n", sizeof price);
    return 0;
}
```

```output for=sizeof.c
8
8
```

With a type, you need the brackets. With a variable, you can leave them out. The second way is often better: if somebody changes the type of `price`, the line is still right.

The result has a type of its own, **`size_t`**. It is an unsigned type that is large enough for the size of everything that fits into memory. You will meet it whenever something is measured in bytes, from Part 5 on: in texts, in long lists of numbers, and in memory. On your PC, it has 64 bits, and on a small chip often 32. Always print it with `%zu`.

## Mistakes everyone makes [Core]

::: mistake Too large for its type
```c file=too-large.c broken
#include <stdint.h>
#include <stdio.h>

int main(void)
{
    uint8_t percent = 90;

    percent = percent * 3;
    printf("%d\n", percent);
    return 0;
}
```

```output for=too-large.c
14
```

**What you see:** 14 in place of 270, and no warning.

**Why:** C turns small types such as `uint8_t` into an `int` before it calculates with them. ([04-08](04-08-integer-conversions.md) explains this rule.) So 270 is no problem at first. But 270 needs nine bits, and `percent` has room for eight:

```layers alt="270 in binary is 1 0000 1110. The first bit, worth 256, has no room and is lost. The eight bits on the right, 0000 1110, are stored. They mean 14."
270 in binary | `1` | `0000 1110`
What happens | no room: lost | stored in `percent`
Worth | 256 | 14
```

So 270 - 256 = 14 is left. For unsigned types, exactly this result is guaranteed. (For signed types such as `int8_t`, it is implementation-defined.)

**Fixed:** make `percent` an `int`: `int percent = 90;`. Use small types only if you have a reason, for example to save memory in a long list, and only for values that certainly fit.

**How to avoid it:** ask yourself for each small type: what is the largest value that can ever occur, also in between? The option `-Wconversion`, which you will use from [04-08](04-08-integer-conversions.md) on, finds many such places. But it is not perfect: GCC does not report this one, because both `percent` and `3` would fit into 8 bits themselves.
:::

::: mistake Counting on the size of long
**What you see:** a program works on Linux. On Windows, or on a chip, the numbers above 2 billion are nonsense.

**Why:** `long` has 64 bits on one system and 32 on the other. Both are correct C.

**Fixed:** `long long`, or `int64_t` if it has to be exactly 64 bits.

**How to avoid it:** use only what the standard promises, or a type that has its size in its name.
:::

Some shorter ones:

- **`%d` for the result of `sizeof`.** GCC warns you. It is `%zu`.
- **`printf("%c", level)` for a `uint8_t`.** Then you see a character. For the number, use `%d`.
- **`scanf("%d", &level)` for a `uint8_t`.** `scanf` writes four bytes, but the variable has only one. The other three overwrite whatever lies next to it, for example another variable of your program. GCC warns you. So read into an `int` first: `int n = 0;`, `scanf("%d", &n)`. Then check that `n` is from 0 to 255, and store it with `level = (uint8_t)n;`.
- **`int x = 3000000000;`** GCC warns: `overflow in conversion`. The number does not fit.
- **`byte`, `word`, `dword`.** These are not C types. Some companies define them. Use the names from `stdint.h`.

::: wondering
**Why not always use `long long`, and have peace?** You could, on a PC. But a million numbers of 8 bytes need twice as much memory as with 4 bytes, and that also costs time. On a small chip, calculating with 64 bits takes many more instructions.

**Is a `short` faster than an `int`?** No, usually not. An `int` normally has the size with which the processor works best. Small types are good for saving memory.

**Is there something larger than `long long`?** Not in C17. For very large numbers, as in cryptography, there are libraries that calculate with several numbers put together. GCC has an extension with 128 bits, and C23 has `_BitInt`.
:::

::: tip Estimate before you choose
Before you choose a type, write down the largest value that you can imagine, and add three zeros. If it still fits, the type is right. Views, users, bytes and milliseconds have a habit of growing.
:::

## More about the types [Deeper]

The full names are longer: `short` is `signed short int`, and `unsigned` alone means `unsigned int`. You may write the words in any order, but nobody expects `int long unsigned`.

`stdint.h` has more than the exact types. The types with an exact size exist only on computers that have them. Practically all do. For the rest, there are these:

| Type | Meaning |
|---|---|
| `int_least16_t` | the smallest type with at least 16 bits |
| `int_fast16_t` | the fastest type with at least 16 bits |
| `intmax_t` | the largest whole number type |
| `intptr_t`, `uintptr_t` | large enough to hold an address, a place in memory (Part 6) |

It also has limits, such as `UINT8_MAX` and `INT32_MIN`. And if you need a literal of a certain type, you can write, for example, `UINT64_C(1)`: a 1 of the unsigned type with at least 64 bits.

There is one more detail about `sizeof`. The expression in it is *not* worked out. `sizeof(n++)` tells you the size, and `n` stays as it is. (There is one rare exception, which belongs to Part 5.)

## The type of a literal [Expert]

A decimal literal without a suffix gets the first of these types into which it fits: `int`, `long`, `long long`. It never becomes unsigned. For literals in hex (or in octal, the system with eight digits), the unsigned types are tried as well: `int`, `unsigned int`, `long`, `unsigned long`, and so on. With a 32-bit `int`, `0xFFFFFFFF` is therefore an `unsigned int`, while 4294967295, the same number, is a `long` on Linux.

This can matter in comparisons: `-1 < 0xFFFFFFFF` is false, and `-1 < 4294967295` is true. (Why, you will see in [04-08](04-08-integer-conversions.md).)

It is also the reason for a famous curiosity. `-2147483648` is not a literal. It is a minus sign and the literal 2147483648, which is too large for an `int`. So this literal is a `long` on Linux, and the whole expression is a `long` as well. But `INT_MIN` has to be an `int`. That is why it is defined as `(-2147483647 - 1)`: here, each part fits into an `int`.

`char` is a type of its own. It behaves like `signed char` or like `unsigned char`, but it is neither of them, even if it has the same range. For characters, use `char`. For small numbers, use `signed char` or `unsigned char`, or better `int8_t` and `uint8_t`.

`sizeof(char)` is 1 by definition. The standard calls the size of a `char` a byte, and it promises only that this is *at least* 8 bits. On all PCs and nearly all chips, it is exactly 8, as you have learned. But there are a few special processors, for example for sound, on which it is 16. They have no `uint8_t`. `CHAR_BIT` tells you the number.

## Exercises [Core]

Save your answers in `my-work/04-06/`, and check them from there with
`python3 ../../tools/try.py 04-06 1`.

::: exercise 1 Predict, then change
Which three numbers does this program print?

```c file=ex1-start.c
#include <stdint.h>
#include <stdio.h>

int main(void)
{
    uint8_t a = 250;
    int b = a + 10;
    uint8_t c = a + 10;

    printf("%d %d %zu\n", b, c, sizeof c);
    return 0;
}
```

```output for=ex1-start.c predict
260 4 1
```

Save it as `ex1.c`, and change the type of only *one* variable, so that the second number is also 260. Choose the smallest type that is large enough for it. Does the third number change?

::: hint
260 needs nine bits. Which exact type is the next larger one?
:::

::: hint
`uint16_t` holds up to 65,535.
:::

::: solution
```c file=ex1.c
#include <stdint.h>
#include <stdio.h>

int main(void)
{
    uint8_t a = 250;
    int b = a + 10;
    uint16_t c = a + 10;

    printf("%d %d %zu\n", b, c, sizeof c);
    return 0;
}
```

```output for=ex1.c
260 260 2
```

`a` may stay as it is. The addition is done with `int`, and only the storing was the problem.
:::
:::

::: exercise 2 Complete the light-year
Light travels 299,792,458 metres in one second. How many metres is that in one year of 365 days? Save this program as `ex2.c`, and complete it. It should print the number, a space and `m`. The result has 16 digits.

```c file=ex2-starter.c starter
#include <stdio.h>

int main(void)
{
    int speed = 299792458;
    int days = 365;

    printf("%d m\n", speed * days);
    return 0;
}
```

::: hint
Which type is large enough for 16 digits, and which letters print it?
:::

::: hint
The seconds of a year are `days * 24 * 60 * 60`. Make sure that the *first* factor is already a `long long`.
:::

::: solution
```c file=ex2.c
#include <stdio.h>

int main(void)
{
    int speed = 299792458;
    int days = 365;

    long long metres = (long long)speed * days * 24 * 60 * 60;

    printf("%lld m\n", metres);
    return 0;
}
```

```output for=ex2.c
9454254955488000 m
```
:::
:::

::: exercise 3 Repair the statistics
This program should print the three lines below. It has four mistakes that have to do with types and formats. GCC reports three of them. Save it as `ex3.c`.

```
people: 8100000000
size of the counter: 8 bytes
seconds in 100 years: 3155760000
```

```c file=ex3-starter.c starter
#include <stdio.h>

int main(void)
{
    int people = 8100000000;
    int hours_per_year = 8766;
    long long seconds = hours_per_year * 3600 * 100;

    printf("people: %d\n", people);
    printf("size of the counter: %d bytes\n", sizeof people);
    printf("seconds in 100 years: %d\n", seconds);
    return 0;
}
```

::: hint
Begin with the type of `people`. After that, some of the letters have to change as well.
:::

::: hint
The fourth mistake is in the calculation of `seconds`. In which type is it done?
:::

::: solution
```c file=ex3.c
#include <stdio.h>

int main(void)
{
    long long people = 8100000000;
    int hours_per_year = 8766;
    long long seconds = hours_per_year * 3600LL * 100;

    printf("people: %lld\n", people);
    printf("size of the counter: %zu bytes\n", sizeof people);
    printf("seconds in 100 years: %lld\n", seconds);
    return 0;
}
```

```output for=ex3.c
people: 8100000000
size of the counter: 8 bytes
seconds in 100 years: 3155760000
```
:::
:::

::: exercise 4 From an empty file
Write a program `ex4.c` with a function `bool can_multiply(int a, int b)`. It says whether `a * b` fits into an `int`, *without* causing an overflow. `a` and `b` are not negative. (Think of 0.) Check it with `assert` for at least four cases, with the names from `limits.h`. Then `main` reads two numbers. It prints only the product, such as `2000000000`, or `Too large.`:

```
Two numbers: 50000 50000
Too large.
```

For a wrong or negative input, return 1 without a message.

::: hint
`a * b <= INT_MAX` is the question, but you may not calculate it like this. In the example for the addition, `b` was taken away on both sides. Here, divide by `b` on both sides.
:::

::: hint
If `b` is not 0, the test is `a <= INT_MAX / b`. (The division cuts off the part after the point. That does no harm, because `a` is a whole number: if `a` is not above 3.5, it is not above 3 either.) And if `b` is 0?
:::

::: solution
```c file=ex4.c input="50000 50000\n"
#include <assert.h>
#include <limits.h>
#include <stdbool.h>
#include <stdio.h>

bool can_multiply(int a, int b)
{
    assert(a >= 0);
    assert(b >= 0);
    return b == 0 || a <= INT_MAX / b;
}

void test_can_multiply(void)
{
    assert(can_multiply(6, 7));
    assert(can_multiply(INT_MAX, 0));
    assert(can_multiply(INT_MAX, 1));
    assert(can_multiply(1, INT_MAX));
    assert(!can_multiply(INT_MAX, 2));
    assert(can_multiply(INT_MAX / 2, 2));
}

int main(void)
{
    int a = 0;
    int b = 0;

    test_can_multiply();

    printf("Two numbers: ");
    if (scanf("%d %d", &a, &b) != 2 || a < 0 || b < 0) {
        return 1;
    }
    if (can_multiply(a, b)) {
        printf("%d\n", a * b);
    } else {
        printf("Too large.\n");
    }
    return 0;
}
```

```output for=ex4.c
Two numbers: 50000 50000
Too large.
```

```output for=ex4.c input="40000 50000\n"
Two numbers: 40000 50000
2000000000
```

```output for=ex4.c input="0 7\n"
Two numbers: 0 7
0
```
:::
:::

::: challenge 5 How long do the priests need?
In [the last chapter](04-05-recursion.md), you read that the priests need about 585 billion years for 64 discs, with one move per second. Check it. Write a program with these two functions:

- `unsigned long long moves(int discs)` hands back the number of moves: 2 multiplied by itself `discs` times, minus 1. It must also be right for 64 discs, where the result is the largest `unsigned long long` there is.
- `unsigned long long years(unsigned long long seconds)` turns seconds into full years of 365.25 days, without a `double`.

`main` reads the number of discs, from 1 to 64, and prints:

```
Discs: 64
moves: 18446744073709551615
years: 584542046090
```

For a wrong input, return 1.

::: hint
2 to the power of 64 does not fit. But with each disc, the number of moves becomes "twice as many, plus one". Begin with 0.
:::

::: hint
A year of 365.25 days has 31,557,600 seconds, a whole number. The letters for printing are `%llu`.
:::

::: solution
```c file=ex5.c input="64\n"
#include <assert.h>
#include <limits.h>
#include <stdio.h>

unsigned long long moves(int discs)
{
    unsigned long long result = 0;

    for (int i = 0; i < discs; i++) {
        result = 2 * result + 1;
    }
    return result;
}

unsigned long long years(unsigned long long seconds)
{
    return seconds / 31557600;
}

int main(void)
{
    int discs = 0;

    assert(moves(3) == 7);
    assert(moves(8) == 255);
    assert(years(31557600) == 1);

    printf("Discs: ");
    if (scanf("%d", &discs) != 1 || discs < 1 || discs > 64) {
        return 1;
    }
    printf("moves: %llu\n", moves(discs));
    printf("years: %llu\n", years(moves(discs)));
    return 0;
}
```

```output for=ex5.c
Discs: 64
moves: 18446744073709551615
years: 584542046090
```

```output for=ex5.c input="8\n"
Discs: 8
moves: 255
years: 0
```

No step in `moves` becomes larger than the result itself. That is why it works up to the very limit.
:::
:::

## Quiz [Core]

```quiz
Q: You need to count something that can go up to 10 billion. The program must run on Linux and on Windows. Which type?
- [ ] `int` :: It ends at about 2.1 billion on both.
- [ ] `long` :: On Linux, that works. On Windows, a `long` has only 32 bits.
- [x] `long long` :: Yes. It has at least 64 bits everywhere.
why: Rely on what the standard promises, not on what your computer happens to have.

Q: What is `sizeof(int)`?
- [x] The number of bytes that an `int` has with this compiler. Often 4 :: Yes. It is implementation-defined.
- [ ] 4, by the rules of C :: On your PC, yes. But the standard promises only 16 bits.
- [ ] The largest number that fits into an `int` :: That is `INT_MAX`.
why: `sizeof` asks, so that you do not have to guess.

Q: A chip sends you a value of exactly 16 bits without a sign. Which type fits best?
- [ ] `short` :: It has at least 16 bits, and it has a sign.
- [x] `uint16_t` :: Yes. The name says it all.
- [ ] `int` :: It is large enough, but it does not tell the reader what the chip sends.
why: For hardware, files and messages, use the exact types.

Q: How do you check whether `a + b` fits into an `int`, if both are positive?
- [ ] `a + b <= INT_MAX` :: The addition overflows before anything is compared.
- [ ] `a + b > 0` :: After an overflow, C promises nothing, not even a negative number.
- [x] `a <= INT_MAX - b` :: Yes. Here, no step can become too large.
why: Check before you calculate, with values that cannot overflow.
```

## Summary [Core]

::: summary
- Whole number types differ in size. The sizes are implementation-defined, and the standard promises only a minimum.
- `limits.h` has the limits, and `sizeof` tells you the number of bytes.
- The whole family with sizes, limits and letters is in the table "The whole family in one table".
- For more than two billion, use `long long`. For an exact number of bits, use the types from `stdint.h`.
- A calculation is done in the type of its operands. Make the first one larger with a suffix or a cast.
- Check for an overflow *before* the calculation.

| Type | Print with | Literal |
|---|---|---|
| `int` | `%d` | `42` |
| `unsigned int` | `%u` | `42U` |
| `long` | `%ld` | `42L` |
| `long long` | `%lld` | `42LL` |
| `unsigned long long` | `%llu` | `42ULL` |
| `size_t` | `%zu` | |
| `int32_t` | `"%" PRId32` | |
:::

You know now *how much* fits into each type. But why does an `int` go from -2,147,483,648 to 2,147,483,647, with one more on the negative side? And how does a pattern of bits become a negative number? The next chapter looks inside.
