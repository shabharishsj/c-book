# Precedence

Which operator is grouped first? The higher a row stands in this table, the more tightly its operators hold their operands. The idea is explained in [Arithmetic](02-04-arithmetic.md) and [Order in expressions](04-10-order-in-expressions.md).

## The table [Core]

| | Operators | Meaning | Equal ones are grouped |
|---|---|---|---|
| 1 | `a++` `a--` `f()` `a[i]` `s.m` `p->m` `(type){...}` | behind the operand: count, call, index, member, compound literal | from the left |
| 2 | `++a` `--a` `+a` `-a` `!a` `~a` `(type)a` `*p` `&a` `sizeof` `_Alignof` | in front of the operand | from the right |
| 3 | `a * b` `a / b` `a % b` | multiply, divide, remainder | from the left |
| 4 | `a + b` `a - b` | add, subtract | from the left |
| 5 | `a << b` `a >> b` | shift bits | from the left |
| 6 | `a < b` `a <= b` `a > b` `a >= b` | compare sizes | from the left |
| 7 | `a == b` `a != b` | equal, not equal | from the left |
| 8 | `a & b` | bitwise and | from the left |
| 9 | `a ^ b` | bitwise exclusive or | from the left |
| 10 | `a \| b` | bitwise or | from the left |
| 11 | `a && b` | logical and | from the left |
| 12 | `a \|\| b` | logical or | from the left |
| 13 | `a ? b : c` | choice | from the right |
| 14 | `=` `+=` `-=` `*=` `/=` `%=` `<<=` `>>=` `&=` `^=` `\|=` | assignment | from the right |
| 15 | `a, b` | first a, then b | from the left |

"From the left" means: `a - b - c` is `(a - b) - c`. "From the right" means: `a = b = c` is `a = (b = c)`.

::: tip Three rules are enough
Nobody has to know this table by heart.

1. Behind the operand comes before in front of it: `*p++` is `*(p++)`.
2. Calculate, then compare, then `&&`, then `||`, then `=`. This works as you expect.
3. For everything else, above all for `&`, `|`, `^`, `<<` and `?:`, write parentheses.
:::

## The traps [Core]

In some rows, C does exactly what most people want. They are here because one has to think about them.

| You write | C reads | Did you mean this? |
|---|---|---|
| `x & 1 == 0` | `x & (1 == 0)` | `(x & 1) == 0` |
| `1 << 2 + 3` | `1 << (2 + 3)` | `(1 << 2) + 3` |
| `*p++` | `*(p++)`: take the value, then move the pointer on. Very common | or `(*p)++`: count the value up |
| `*s.m` | `*(s.m)`: follow the pointer that is the member m | or `(*s).m`, if s itself is a pointer. Better `s->m` |
| `a = b == c` | `a = (b == c)` | this. But write the parentheses |
| `c = getchar() != EOF` | `c = (getchar() != EOF)` | `(c = getchar()) != EOF` |
| `!a == b` | `(!a) == b` | `a != b` |
| `a \|\| b && c` | `a \|\| (b && c)` | perhaps `(a \|\| b) && c` |
| `(char)a + b` | `((char)a) + b` | perhaps `(char)(a + b)` |
| `sizeof a + b` | `(sizeof a) + b` | perhaps `sizeof(a + b)` |
| `a < b < c` | `(a < b) < c`: 0 or 1 compared with c | `a < b && b < c` |

`-Wall` warns for the rows with `&`, `<<`, `!a`, `a || b && c` and `a < b < c`. For the others, there is no warning.

This program shows for the rows of the table that C really reads them as in the second column, and that the third column gives something else:

```c file=traps.c drop="-Wall -Wextra"
#include <assert.h>
#include <stdio.h>

int main(void)
{
    int x = 6;
    int a = 2;
    int b = 1;
    int c = 0;
    int values[] = {10, 20};
    int *p = values;
    struct {
        int *m;
    } s = {values};

    assert((x & 1 == 0) == (x & (1 == 0)) && (x & 1 == 0) != ((x & 1) == 0));
    assert((1 << 2 + 3) == 32 && ((1 << 2) + 3) == 7);
    assert(*p++ == 10 && *p == 20 && values[0] == 10);
    assert(*s.m == 10);
    assert((!a == b) == 0 && (a != b) == 1);
    assert((a || b && c) == 1 && ((a || b) && c) == 0);
    assert((char)100 + 100 == 200 && (char)(100 + 100) != 200);
    assert(sizeof(char) + b == 2 && sizeof((char)a + b) == sizeof(int));
    assert((3 < 2 < 1) == 1 && (3 < 2 && 2 < 1) == 0);
    c = a == b;
    assert(c == 0);
    c = 'A' != EOF;                     /* as in c = getchar() != EOF */
    assert(c == 1);
    assert(8 - 4 - 2 == 2 && 64 / 8 / 2 == 4 && -7 / 2 == -3);
    a = b = 5;
    assert(a == 5 && b == 5);
    printf("the table is right\n");
    return 0;
}
```

```output for=traps.c
the table is right
```

## Precedence is not order in time [Core]

The table says who belongs to whom. It does not say what happens *first*. In `f() + g() * h()`, the multiplication belongs together, but the three functions may be called in any order. Only four operators fix the order in time: `&&`, `||`, `?:` and the comma operator. See [Order in expressions](04-10-order-in-expressions.md).

## Reading declarations [Core]

The same precedence is behind declarations: `[]` and `()` come before `*`.

| Declaration | Read |
|---|---|
| `int *a[3]` | a is an array of 3 pointers to `int` |
| `int (*a)[3]` | a is a pointer to an array of 3 `int` |
| `int *f(void)` | f is a function that returns a pointer to `int` |
| `int (*f)(void)` | f is a pointer to a function that returns `int` |
| `int (*f[4])(char)` | f is an array of 4 pointers to functions that take a `char` and return `int` |
| `const char *p` | the characters are constant, the pointer may move |
| `char *const p` | the pointer is constant, the characters may change |

More about it in [Reading declarations](06-07-reading-declarations.md).
