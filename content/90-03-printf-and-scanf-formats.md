# printf and scanf formats

Everything that can stand behind a `%`. The basics are in [Printing with printf](02-03-printing-with-printf.md) and [Reading input with scanf](03-03-reading-input-with-scanf.md), and all types with their specifiers in [All types and specifiers](13-23-all-types-and-specifiers.md).

## printf: the pattern [Core]

```text
%  flags  width  .precision  length  letter
%  -0+ #  10     .2          l       d
```

Only the `%` and the letter are necessary.

| Letter | For | Example | Prints |
|---|---|---|---|
| `d`, `i` | `int` | `-42` | `-42` |
| `u` | `unsigned int` | `42u` | `42` |
| `x`, `X` | `unsigned int`, hexadecimal | `255u` | `ff`, `FF` |
| `o` | `unsigned int`, octal | `8u` | `10` |
| `b` | `unsigned int`, binary. Only since C23 | `5u` | `101` |
| `f`, `F` | `double`, with a point | `2.5` | `2.500000` |
| `e`, `E` | `double`, with an exponent | `1500.0` | `1.500000e+03` |
| `g`, `G` | `double`, like `e` for very large and very small numbers, otherwise like `f`. Without zeros at the end | `1500.0` | `1500` |
| `a`, `A` | `double`, hexadecimal, exact | `1.0` | `0x1p+0` |
| `c` | a character (as `int`) | `'A'` | `A` |
| `s` | a string (`char *`) | `"hi"` | `hi` |
| `p` | `void *`. Cast other pointers | `(void *)&x` | an address |
| `n` | `int *`: stores how many characters were printed. Avoid it | | nothing |
| `%` | nothing | | `%` |

### Length: for other types

| Length | With `d`, `i` | With `u`, `x`, `o` |
|---|---|---|
| `hh` | `signed char` | `unsigned char` |
| `h` | `short` | `unsigned short` |
| none | `int` | `unsigned int` |
| `l` | `long` | `unsigned long` |
| `ll` | `long long` | `unsigned long long` |
| `z` | (the signed partner of `size_t`) | `size_t` |
| `t` | `ptrdiff_t` | |
| `j` | `intmax_t` | `uintmax_t` |

A `float` always becomes a `double` here. So `%f` fits both. Only for a `long double`, one writes `%Lf`, `%Le` or `%Lg`.

For types with a fixed width, there are macros in `<inttypes.h>`: `printf("%" PRIu32 "\n", n);` for a `uint32_t`. The names are `PRI` + letter + width: `PRId8`, `PRIx16`, `PRIu64`. Since C23, there are also `%w32u` and similar.

### Flags, width, precision

| Written | Meaning | `printf` with 42 or 3.14159 |
|---|---|---|
| `%5d` | at least 5 places, on the right | `[   42]` |
| `%-5d` | on the left | `[42   ]` |
| `%05d` | fill with zeros | `[00042]` |
| `%+d` | always show the sign | `[+42]` |
| `% d` | a space in place of `+` | `[ 42]` |
| `%#x` | with `0x` in front | `[0x2a]` |
| `%.3d` | at least 3 digits | `[042]` |
| `%.2f` | 2 digits after the point, rounded | `[3.14]` |
| `%8.2f` | 8 places altogether | `[    3.14]` |
| `%.3g` | 3 digits altogether, not counting zeros in front | `[3.14]` |
| `%.3s` | at most 3 characters of the text | `[hel]` for `"hello"` |
| `%*d` | the width comes as an argument (`int`) | `printf("%*d", 5, 42)` |
| `%.*s` | the precision comes as an argument (`int`) | `printf("%.*s", 3, "hello")` |

This program shows them:

```c file=formats.c
#include <inttypes.h>
#include <stddef.h>
#include <stdio.h>

int main(void)
{
    size_t size = 7;
    uint32_t n = 3000000000u;

    printf("[%5d] [%-5d] [%05d] [%+d] [% d]\n", 42, 42, 42, 42, 42);
    printf("[%#x] [%.3d] [%X] [%o]\n", 42u, 42, 255u, 8u);
    printf("[%.2f] [%8.2f] [%e] [%g]\n", 3.14159, 3.14159, 1500.0, 1500.0);
    printf("[%g] [%g] [%.0f] [%.0f]\n", 0.0001, 0.00001, 2.5, 3.5);
    printf("[%.3s] [%8s] [%-8s] [%.*s]\n", "hello", "hello", "hello", 2, "hello");
    printf("[%zu] [%" PRIu32 "] [%lld] [%c] [%%]\n", size, n, -5LL, 'A');
    return 0;
}
```

```output for=formats.c
[   42] [42   ] [00042] [+42] [ 42]
[0x2a] [042] [FF] [10]
[3.14] [    3.14] [1.500000e+03] [1500]
[0.0001] [1e-05] [2] [4]
[hel] [   hello] [hello   ] [he]
[7] [3000000000] [-5] [A] [%]
```

(2.5 becomes 2 and 3.5 becomes 4: halves are rounded to the even number. See [Math](10-04-math.md).)

**What it returns:** the number of characters, or a negative number after an error. `snprintf(buffer, size, ...)` returns how many characters the whole text *would* have. If this is not less than `size`, it was cut off.

## scanf: the pattern [Core]

```text
%  *  width  length  letter
```

`*` means: read it, but do not store it. The width is the largest number of characters to read.

| Letter | Argument | Skips white space first |
|---|---|---|
| `d` | `int *` | yes |
| `i` | `int *`. Also understands `0x1F` and `017` | yes |
| `u`, `x`, `o` | `unsigned int *` | yes |
| `f`, `e`, `g`, `a` | **`float *`** | yes |
| `lf` | **`double *`** | yes |
| `Lf` | `long double *` | yes |
| `s` | `char *`: a word. Always with a width | yes |
| `c` | `char *`: one character, or as many as the width. Without a `'\0'` | **no** |
| `[abc]`, `[a-z]`, `[^\n]` | `char *`: only these characters, or all except these. Always with a width | **no** |
| `n` | `int *`: how many characters were read until now. Does not count in the result | no |
| `%` | nothing: a percent sign must come | yes |

The lengths are the same as for `printf`: `%hhd`, `%hd`, `%ld`, `%lld`, `%zu`. For types with a fixed width: `SCNu32` and similar from `<inttypes.h>`.

::: mistake The two differences that everybody stumbles over
- `printf` prints a `double` with `%f`. `scanf` reads a `double` with **`%lf`**. `%f` means `float` there.
- `%s` needs a width that is *one smaller* than the array: `char word[20]; scanf("%19s", word);`. The `'\0'` needs a place, too. The same holds for `%[...]`.
:::

| In the format | Matches |
|---|---|
| a space or `\n` | any amount of white space, also none. At the *end* of a format, it waits until something else is typed. So leave it out there |
| another character | exactly this one |

**What it returns:** how many values were stored, or `EOF` if the input ended before the first one. Always compare: `if (scanf("%d", &n) == 1)`.

```c file=reading.c
#include <stdio.h>

int main(void)
{
    int day = 0;
    int month = 0;
    double price = 0.0;
    char word[6] = "";
    char rest[20] = "";
    char c = '?';
    int used = 0;

    printf("%d", sscanf("24.12.", "%d.%d.", &day, &month));
    printf(" -> %d %d\n", day, month);
    printf("%d", sscanf("cost: 9.95 euros", "cost: %lf", &price));
    printf(" -> %.2f\n", price);
    printf("%d", sscanf("wonderful day", "%5s%19[^\n]", word, rest));
    printf(" -> [%s] [%s]\n", word, rest);
    printf("%d", sscanf("  x", " %c%n", &c, &used));
    printf(" -> %c, %d characters\n", c, used);
    printf("%d\n", sscanf("abc", "%d", &day));
    printf("%d\n", sscanf("", "%d", &day));
    return 0;
}
```

```output for=reading.c
2 -> 24 12
1 -> 9.95
2 -> [wonde] [rful day]
1 -> x, 3 characters
0
-1
```

For numbers from people, `fgets` with `strtol` is safer, because `scanf` has undefined behaviour if a number is too large for its type. See [Safe input](06-13-safe-input.md).

## strftime: date and time [Core]

| | Prints | | Prints |
|---|---|---|---|
| `%Y` | year, 2026 | `%H` | hour, 00 to 23 |
| `%m` | month, 01 to 12 | `%M` | minute, 00 to 59 |
| `%d` | day, 01 to 31 | `%S` | second, 00 to 60 |
| `%F` | `2026-05-03` | `%T` | `14:05:09` |
| `%a`, `%A` | day of the week, short or long | `%b`, `%B` | month as a word, short or long |
| `%j` | day of the year, 001 to 366 | `%V` | week of the year (ISO), together with `%G` for its year |
| `%z` | difference to UTC, `+0200` | `%%` | `%` |

See [Time](10-07-time.md).
