# Macros

Sixteen divided by the square of two is four. Is it?

```c file=square.c broken
#include <stdio.h>

#define SQUARE(x) x * x

int main(void)
{
    printf("%d\n", 16 / SQUARE(2));
    printf("%d\n", SQUARE(1 + 2));
    return 0;
}
```

```output for=square.c
16
5
```

16 and 5, in place of 4 and 9. No warning, no error. And `SQUARE` looks so harmless!

You already know why. The preprocessor does not calculate. It replaces *text*. After it, there is `16 / 2 * 2` in the program, and `1 + 2 * 1 + 2`. The compiler has worked out both correctly.

Macros are one of the oldest tools in C, and a dangerous one. In this chapter, you learn how to use them safely. And above all, when to take a different tool.

::: goals
- Write macros without and with parameters, with all the necessary round brackets
- Recognise the three classic traps before they snap shut
- Write a macro with several statements correctly
- Decide between a macro, an `enum` and an inline function
:::

## Two kinds [Core]

**Object-like macros** are a name for a text. The preprocessor puts the text in the place of the name. This is called *expanding* the macro, and GCC speaks of an "expansion" in its messages.

```c part
#define BUFFER_SIZE 128
#define GREETING "Hello"
```

**Function-like macros** have parameters. The opening bracket must stand *directly* behind the name:

```c part
#define SQUARE(x) ((x) * (x))
```

`#undef NAME` forgets a macro again. After that, the name is free.

Three properties hold for all of them:

- A macro has no type. The compiler itself works with the replaced text. (GCC only remembers where a text came from, so that it can name the macro in a message.)
- It holds from its line on to the end of the translation unit, no matter in which block. There is no scope.
- In string literals, nothing is replaced: `"BUFFER_SIZE"` stays as it is.

By convention, macros are written in CAPITAL LETTERS. This is not decoration but a warning sign for the reader: "Careful, this is not a function!"

## Trap 1: missing brackets [Core]

The rule for every macro that *calculates* something is simple:

**Put round brackets around each parameter, and around the whole.**

```c file=brackets.c
#include <stdio.h>

#define SQUARE(x) ((x) * (x))
#define TWICE(x) ((x) + (x))

int main(void)
{
    printf("%d %d\n", 16 / SQUARE(2), SQUARE(1 + 2));
    printf("%d\n", 10 * TWICE(3));
    return 0;
}
```

```output for=brackets.c
4 9
60
```

Why both? The inner ones protect the *argument* from its new surroundings: `1 + 2 * 1 + 2`. The outer ones protect the *result* from the surroundings of the call: `16 / 2 * 2`. If you leave one of them out, it goes wrong sooner or later, in a call that you did not think of.

This is true for object-like macros, too. With `#define HOUR 60 * 60`, `7200 / HOUR` becomes `7200 / 60 * 60`, and that is 7200 and not 2. So write `(60 * 60)`. With `#define LIMIT (-1)`, the brackets are hardly ever really needed. But it is a good habit to put them around everything that is more than a single number.

## Trap 2: calculated twice [Core]

Now everything is in brackets. And still:

```c file=twice.c broken
#include <stdio.h>

#define SQUARE(x) ((x) * (x))

static int calls;

static int measure(void)
{
    calls++;
    return calls;
}

int main(void)
{
    int result = SQUARE(measure());

    printf("%d, %d calls\n", result, calls);
    return 0;
}
```

```output for=twice.c
2, 2 calls
```

What did you expect? `measure` gives 1, squared is 1, one call. But after the replacement, there is `((measure()) * (measure()))`. The function is called *twice*, and the second time it gives something else.

With `SQUARE(i++)`, it becomes even worse: `((i++) * (i++))` changes `i` twice without a fixed order, and that is **undefined**.

There is *no* pair of brackets against this. It lies in the nature of the replacement: whatever is written in there twice is calculated twice. So:

- When you call a macro, the argument should only *read* something. It should not change anything: no `++`, no `=`, and no function that changes something. (If you know for certain that the macro uses its parameter only once, it is all right.)
- And if you write a macro yourself, ask: does each parameter appear exactly once? If not: is an inline function not better?

## Trap 3: several statements [Core]

A macro that swaps two values:

```c file=swap-bad.c broken
#include <stdio.h>

#define SWAP(a, b) int t = a; a = b; b = t;

int main(void)
{
    int x = 1;
    int y = 2;

    if (x > y)
        SWAP(x, y)
    printf("%d %d\n", x, y);
    return 0;
}
```

```output for=swap-bad.c tool=compiler
swap-bad.c: In function ‘main’:
swap-bad.c:3:20: error: expected expression before ‘int’
    3 | #define SWAP(a, b) int t = a; a = b; b = t;
      |                    ^~~
swap-bad.c:11:9: note: in expansion of macro ‘SWAP’
   11 |         SWAP(x, y)
      |         ^~~~
swap-bad.c:3:20: warning: macro expands to multiple statements [-Wmultistatement-macros]
    3 | #define SWAP(a, b) int t = a; a = b; b = t;
      |                    ^~~
swap-bad.c:11:9: note: in expansion of macro ‘SWAP’
   11 |         SWAP(x, y)
      |         ^~~~
swap-bad.c:10:5: note: some parts of macro expansion are not guarded by this ‘if’ clause
   10 |     if (x > y)
      |     ^~
swap-bad.c:3:42: error: ‘t’ undeclared (first use in this function)
    3 | #define SWAP(a, b) int t = a; a = b; b = t;
      |                                          ^
swap-bad.c:11:9: note: in expansion of macro ‘SWAP’
   11 |         SWAP(x, y)
      |         ^~~~
swap-bad.c:3:42: note: each undeclared identifier is reported only once for each function it appears in
    3 | #define SWAP(a, b) int t = a; a = b; b = t;
      |                                          ^
swap-bad.c:11:9: note: in expansion of macro ‘SWAP’
   11 |         SWAP(x, y)
      |         ^~~~
```

The compiler does not even accept it, and that is lucky. A declaration may not stand alone behind an `if`. (GCC then ignores the declaration, and so `t` is unknown a moment later.) Without the word `int`, with a `t` that was declared before, it would be worse: it could be translated, but the `if` without braces would take only the *first* of the three statements, and the others would always be executed. GCC's warning says exactly this: "macro expands to multiple statements".

So put braces around it? `{ int t = ...; }`. Then a different trap appears: `if (...) SWAP(x, y); else ...`. After the closing brace, the `if` is already complete. The semicolon behind it is one more statement, an empty one. Then comes the `else`, and there is no `if` directly in front of it. GCC reports: "`else` without a previous `if`".

The solution looks strange the first time, and you will see it in every C project:

```c file=swap-good.c
#include <stdio.h>

#define SWAP_INT(a, b)     \
    do {                   \
        int swap_t = (a);  \
        (a) = (b);         \
        (b) = swap_t;      \
    } while (0)

int main(void)
{
    int x = 9;
    int y = 2;

    if (x > y)
        SWAP_INT(x, y);
    else
        printf("already in order\n");
    printf("%d %d\n", x, y);
    return 0;
}
```

```output for=swap-good.c
2 9
```

**`do { ... } while (0)`** is a loop that runs exactly once. It is not there to repeat something. It is there because it is *one single statement*, and *needs* a semicolon at the end. So you can write the macro wherever you could write the call of a `void` function as a statement. (The backslashes at the ends of the lines continue the line. There must be nothing behind them, not even a space.)

And why `swap_t` and not `t`? Because of this: `SWAP_INT(t, x)` with a variable of the user that is called `t` would become `int t = (t);`. The new `t` hides the one of the user, and begins with its own value, which nobody has set. So give variables in macros names that nobody else uses.

```quiz
Q: `#define TRIPLE(x) (x * 3)`. What is `TRIPLE(1 + 2)`?
- [ ] 9 :: This would be so with a function, or with `((x) * 3)`.
- [x] 7 :: Yes. It becomes `(1 + 2 * 3)`.
- [ ] An error of the compiler :: It is valid C, but not what was meant.
why: The outer brackets are there, but the inner ones around `x` are missing.
```

::: mental-model Find and replace
Macros are the "replace all" of a text editor. It works in seconds, in the whole document, and it understands nothing. If you replace "can" with "may", "candle" becomes "maydle", and "a can of beans" becomes "a may of beans".

A function, on the other hand, is an assistant to whom you give a task. They look at what they get, and ask if something does not fit.

**Where this breaks down:** the preprocessor at least only replaces whole words, so "candle" is safe. And the replacement is not saved: your source text stays as it was. This is exactly what makes it so difficult. You never see what really arrives, unless you ask for it with `gcc -E`.
:::

## Macro, enum or function? [Core]

Most macros in old programs are superfluous today. There is a better tool for nearly every purpose:

| You want | In the past | Better |
|---|---|---|
| a whole number as a constant | `#define SIZE 10` | `enum { SIZE = 10 };` |
| another constant | `#define PI 3.14159` | `static const double pi = 3.14159;` |
| a tiny calculation | `#define SQUARE(x) ...` | `static inline int square(int x)` |
| a type name | `#define BYTE unsigned char` | `typedef unsigned char Byte;` |

The advantages are nearly the same each time: types are checked, the debugger knows the name, and there is a scope. And a function calculates each argument only once.

`#define` still has its place for constants, though: if it should be possible to set a constant from the command line (`gcc -DSIZE=10`), or if the preprocessor itself must know it. It can leave out parts of the program with `#if`, for example with `#if SIZE > 100`. Both come in [Conditional compilation](09-12-conditional-compilation.md). And many people use it for plain numbers out of habit. That is harmless. Only *one* thing should be avoided: a function-like macro where an inline function would do.

And when does one really need a function-like macro? If something is to be done that a function *cannot* do:

- handing over a **type**, as in `container_of(p, struct person, link)` from [Flexible members and container_of](08-09-flexible-members-and-container-of.md),
- using the **text** or the **place** of the call. `assert(x > 0)` can print the text `x > 0`, the file and the number of the line. A function only gets the value,
- something that works for **every type**: `ARRAY_SIZE(a)`,
- leaving something out completely while translating, as `assert` does in a release build.

```c file=array-size.c
#include <stdio.h>

#define ARRAY_SIZE(a) (sizeof (a) / sizeof (a)[0])

int main(void)
{
    const double prices[] = {1.5, 2.0, 9.9};
    const char *const names[] = {"a", "b"};

    printf("%zu %zu\n", ARRAY_SIZE(prices), ARRAY_SIZE(names));
    return 0;
}
```

```output for=array-size.c
3 2
```

This one is safe although `a` appears twice: `sizeof` does not calculate its operand. And a function could not do it, because an array arrives there as an address. For the same reason, use `ARRAY_SIZE` only where the array itself is visible, and never with a parameter or a pointer. There, the result is wrong. (GCC warns about it with `-Wall`.)

```flow alt="Do I need a macro? Is it a constant? Then enum or static const, or define for if-directives. Is it a calculation that a function can do? Then static inline. Does it need a type, the text of the call, or must it work for any type? Then a macro, with all brackets."
Is it a constant for `#if`, or for the option `-D`? -no-> Is it another constant? -no-> Can a function do it? -no-> A macro, with all brackets
Is it a constant for `#if`, or for the option `-D`? -yes-> `#define`
Is it another constant? -yes-> `enum` or `static const`
Can a function do it? -yes-> `static inline` [good]
```

::: in-firmware Registers are macros
In the header files of chip manufacturers, you will find thousands of lines like this: `#define PORTA (*(volatile uint8_t *)0x3B)`. This is a macro that looks like a variable. Read it from the inside. `0x3B` is a number. The cast makes an address of it, "pointer to a `uint8_t`". The `*` in front means "what is at this address". So `PORTA = 5;` becomes "write 5 to the address 0x3B". At this address, there is no normal memory, but a part of the hardware, for example eight wires that can be switched on and off. And [`volatile`](09-02-what-the-optimiser-may-do.md) makes sure that the compiler really writes each time. In [Registers and bit masks](16-03-registers-and-bit-masks.md), you will write such lines yourself.
:::

## Mistakes everyone makes [Core]

::: mistake A semicolon in the macro
```c file=semicolon.c should-fail
#include <stdio.h>

#define LIMIT 10;

int main(void)
{
    int values[LIMIT];

    values[0] = 1;
    printf("%d\n", values[0]);
    return 0;
}
```

```output for=semicolon.c tool=compiler lines=1-8
semicolon.c: In function ‘main’:
semicolon.c:3:17: error: expected ‘]’ before ‘;’ token
    3 | #define LIMIT 10;
      |                 ^
semicolon.c:7:16: note: in expansion of macro ‘LIMIT’
    7 |     int values[LIMIT];
      |                ^~~~~
semicolon.c:9:5: error: ‘values’ undeclared (first use in this function)
[...]
```

**What you see:** an error "before `;`", although no `;` is wrong in the line with `values`. GCC first shows the line with `#define`, and then says with "in expansion of macro `LIMIT`" where the macro was used.

**Why:** the semicolon belongs to the text. So it says `int values[10;];`.

**Fixed:** `#define LIMIT 10`

**How to avoid it:** no semicolon at the end of a `#define`. And if a message contains "in expansion of macro", look at the macro first, and then at the line that uses it.
:::

::: mistake A space before the bracket
```c file=space.c should-fail
#include <stdio.h>

#define HALF (x) ((x) / 2)

int main(void)
{
    printf("%d\n", HALF(10));
    return 0;
}
```

```output for=space.c tool=compiler lines=1-7
space.c: In function ‘main’:
space.c:3:15: error: ‘x’ undeclared (first use in this function)
    3 | #define HALF (x) ((x) / 2)
      |               ^
space.c:7:20: note: in expansion of macro ‘HALF’
    7 |     printf("%d\n", HALF(10));
      |                    ^~~~
[...]
```

**What you see:** `x` is "undeclared", although it is a parameter.

**Why:** with a space behind the name, it is an *object-like* macro. Its text is `(x) ((x) / 2)`. So `HALF(10)` becomes `(x) ((x) / 2)(10)`.

**Fixed:** `#define HALF(x) ((x) / 2)`

**How to avoid it:** in the *definition*, there must not be a space in front of the bracket. (In the call, it does not matter.)
:::

Some shorter ones:

- **`#define PRICE = 5`.** Then `= 5` is in the text. No equals sign.
- **Small names such as `#define max(a, b)`.** Then nobody can write a function `max(a, b)` any more, not even in the header files of others: its prototype would be replaced, too. With `#define max 100`, not even a variable or a member can have this name.
- **A comment with `//` at the end of a macro line** that is continued with a backslash. The backslash makes one long line of all of them, and so the rest of the macro becomes part of the comment.
- **Changing a macro by a second `#define`** without `#undef`. GCC warns: "redefined".
- **`#define TRUE 1` and `if (x == TRUE)`.** If `x` is 2, `if (x)` is true, but `x == TRUE` is false. Take `stdbool.h`.

::: wondering
**Why do macros exist at all?** When C came into being, there was no `const`, no `enum`, and no `inline`. Macros were the only way to give a number a name and to avoid the cost of a call.

**Can a macro call itself?** No. While it is being replaced, its own name stays as it is. You built this rule yourself in [How the build works](09-03-how-the-build-works.md).

**How large may a macro be?** There is hardly any limit. But with more than three lines, it should be a function. One cannot step through a macro in the debugger.
:::

::: tip Look with -E
If a macro does something incomprehensible, let GCC show you its result: `gcc -E file.c | tail -n 20`. (`tail` shows the last lines. Before them is only the text of the header files.) What you see there is what the compiler really gets. In nine out of ten cases, you recognise the mistake at once.
:::

::: fun-fact Bournegol
In the 1970s, Steve Bourne wrote the shell of Unix at Bell Labs. You use its descendant each time you type a command. Before that, he had worked with the language ALGOL 68, and he liked it so much that he did not want to do without it in C. So he wrote himself a small header file with lines such as `#define BEGIN {` and `#define END }`, and others for `IF`, `THEN`, `FI`, `WHILE` and `OD`.

After that, the source text of the shell looked like ALGOL. The preprocessor turned it into C, the compiler was satisfied, and everybody else who had to read it was in despair. The dialect was given the nickname "Bournegol".

This example, together with the source text of `finger`, another Unix program that was hard to read, gave two programmers an idea: a contest for the *most unreadable* C program. The International Obfuscated C Code Contest has existed since the 1980s, and the preprocessor plays a leading role in many entries.

When the shell was revised for a later version of Unix, the macros were taken out again. If you ever feel like improving the language with `#define`: think of your readers.
:::

## Safe macros with GCC [Deeper]

GCC knows an extension with which a macro can calculate each argument only once:

```c file=statement-expr.c drop="-Wpedantic"
#include <stdio.h>

#define MAX_OF(a, b)             \
    ({                           \
        __typeof__(a) max_a = (a); \
        __typeof__(b) max_b = (b); \
        max_a > max_b ? max_a : max_b; \
    })

int main(void)
{
    int i = 5;
    int larger = MAX_OF(i++, 3);

    printf("%d %d\n", larger, i);
    printf("%.1f\n", MAX_OF(1.5, 0.5));
    return 0;
}
```

```output for=statement-expr.c
5 6
1.5
```

`({ ... })` is a *statement expression*: a block whose value is its last line. And `__typeof__(a)` is the type of `a`. So the macro works for every type, and `i++` happens only once. The Linux kernel is full of it. It is no standard C, and so GCC warns about it with `-Wpedantic`. (This example was compiled without this option.) GCC and Clang know it. (`typeof` alone has been in the standard since C23.)

In standard C since C11, there is **`_Generic`**: a selection by type while translating.

```c file=generic.c
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#define ABS(x) _Generic((x),   \
        int: abs,              \
        long: labs,            \
        float: fabsf,          \
        default: fabs)(x)

int main(void)
{
    printf("%d %ld %.1f\n", ABS(-3), ABS(-4L), ABS(-2.5));
    return 0;
}
```

```output for=generic.c
3 4 2.5
```

`_Generic` chooses *one* entry of its list, by the type of `x`. The result is the name of a function: `abs` for an `int`, `labs` for a `long`, `fabsf` for a `float`, and `fabs` for everything else. The `(x)` behind it then calls this function. The argument is calculated only once, because the selection only looks at the type. The standard library has a header file that works in this way: with `tgmath.h`, you can write `sqrt(x)` for a `float` and a `double`, and get the right function each time.

## The exact rules [Expert]

- When replacing, the arguments are first expanded completely themselves (except next to the operators `#` and `##` from the next chapter). Then they are inserted. After that, the result is searched through once more, together with the rest of the text.
- A macro whose name turns up in its own replacement is not replaced there.
- A function-like macro without a bracket behind it is not replaced. That is why `(getchar)()` calls the real function, even if `getchar` is also a macro.
- Every function of the standard library may additionally be a macro. The standard then guarantees that each argument is calculated exactly once. The exceptions are `getc` and `putc`.
- A second `#define` of the same name is allowed only if the text is exactly the same (apart from the amount of white space).
- Names that begin with an underscore and a capital letter, or with two underscores, belong to the compiler and its library. Do not define any yourself.
- The result of a macro is never treated as a directive, even if it looks like `#include`.

## Exercises [Core]

Save your answers in `my-work/09-10/`, and check them from there with
`python3 ../../tools/try.py 09-10 1`.

::: exercise 1 Predict, then change
What does this program print? Replace by hand first.

```c file=ex1-start.c
#include <stdio.h>

#define ADD(a, b) a + b
#define NEGATE(x) (-(x))
#define LAST 5

int main(void)
{
    printf("%d\n", 2 * ADD(3, 4));
    printf("%d\n", NEGATE(LAST - 7));
#undef LAST
#define LAST 1
    printf("LAST %d\n", LAST);
    return 0;
}
```

```output for=ex1-start.c predict
10
2
LAST 1
```

Save it as `ex1.c`, and change only the macro `ADD`, so that the first line is 14.

::: hint
`2 * 3 + 4`
:::

::: hint
Brackets around each parameter, and around the whole.
:::

::: solution
```c file=ex1.c
#include <stdio.h>

#define ADD(a, b) ((a) + (b))
#define NEGATE(x) (-(x))
#define LAST 5

int main(void)
{
    printf("%d\n", 2 * ADD(3, 4));
    printf("%d\n", NEGATE(LAST - 7));
#undef LAST
#define LAST 1
    printf("LAST %d\n", LAST);
    return 0;
}
```

```output for=ex1.c
14
2
LAST 1
```
:::
:::

::: exercise 2 Complete the test macro
Write a macro `CHECK(condition)` for small tests. If the condition is true, it only adds 1 to `passed`. If not, it adds 1 to `failed`. It must behave like a single statement, and calculate the condition only once. Save the program as `ex2.c`.

```c file=ex2-starter.c starter
#include <stdio.h>

static int passed;
static int failed;

#define CHECK(condition) /* your code here */

static int next(void)
{
    static int n = 0;

    n++;
    return n;
}

int main(void)
{
    CHECK(1 + 1 == 2);
    CHECK(next() == 1);
    CHECK(next() == 2);
    if (passed == 3)
        CHECK(5 > 7);
    else
        printf("unexpected\n");
    printf("%d passed, %d failed\n", passed, failed);
    return 0;
}
```

The output should be `3 passed, 1 failed`.

::: hint
`do { ... } while (0)`, with a backslash at the end of each line except the last one.
:::

::: hint
Put braces around the inner `if` and `else`. Then nothing can get mixed up with the `else` of the caller.
:::

::: solution
```c file=ex2.c
#include <stdio.h>

static int passed;
static int failed;

#define CHECK(condition)   \
    do {                   \
        if (condition) {   \
            passed++;      \
        } else {           \
            failed++;      \
        }                  \
    } while (0)

static int next(void)
{
    static int n = 0;

    n++;
    return n;
}

int main(void)
{
    CHECK(1 + 1 == 2);
    CHECK(next() == 1);
    CHECK(next() == 2);
    if (passed == 3)
        CHECK(5 > 7);
    else
        printf("unexpected\n");
    printf("%d passed, %d failed\n", passed, failed);
    return 0;
}
```

```output for=ex2.c
3 passed, 1 failed
```

In the next chapter, this macro learns to print the text of the condition and the line as well.
:::
:::

::: exercise 3 Repair the conversions
The program should print `212 F`, then `3600 s`, then `ok`. All the mistakes are in the four macros. Save it as `ex3.c`.

```c file=ex3-starter.c starter
#include <stdio.h>

#define TO_FAHRENHEIT(c) c * 9 / 5 + 32;
#define MINUTE 60
#define HOUR MINUTE * MINUTE
#define IS_DIGIT (c) ((c) >= '0' && (c) <= '9')

int main(void)
{
    int inside = 60;

    printf("%d F\n", TO_FAHRENHEIT(inside + 40));
    printf("%d s\n", 7200 / HOUR * HOUR / 2);
    printf("%s\n", IS_DIGIT('7') && !IS_DIGIT('x') ? "ok" : "wrong");
    return 0;
}
```

::: hint
Look at the result with `gcc -E ex3.c | tail -n 12`.
:::

::: hint
There are five things: `TO_FAHRENHEIT` has three mistakes, and `HOUR` and `IS_DIGIT` have one each.
:::

::: solution
```c file=ex3.c
#include <stdio.h>

#define TO_FAHRENHEIT(c) ((c) * 9 / 5 + 32)
#define MINUTE 60
#define HOUR (MINUTE * MINUTE)
#define IS_DIGIT(c) ((c) >= '0' && (c) <= '9')

int main(void)
{
    int inside = 60;

    printf("%d F\n", TO_FAHRENHEIT(inside + 40));
    printf("%d s\n", 7200 / HOUR * HOUR / 2);
    printf("%s\n", IS_DIGIT('7') && !IS_DIGIT('x') ? "ok" : "wrong");
    return 0;
}
```

```output for=ex3.c
212 F
3600 s
ok
```

`IS_DIGIT` calculates its parameter twice, by the way. With `IS_DIGIT(getchar())`, it would read two characters. That is one more reason to use `isdigit`.
:::
:::

::: exercise 4 From an empty file
Rewrite this program without any function-like macro, and without `#define` at all. It should print the same.

```c file=ex4-before.c
#include <stdio.h>

#define SENSORS 3
#define SCALE 0.5
#define TO_VOLTS(raw) ((raw) * SCALE)
#define LARGER(a, b) ((a) > (b) ? (a) : (b))
#define FOR_EACH(i) for (int i = 0; i < SENSORS; i++)

int main(void)
{
    const int raw[SENSORS] = {4, 10, 6};
    double highest = 0.0;

    FOR_EACH(i) {
        highest = LARGER(highest, TO_VOLTS(raw[i]));
    }
    printf("%.1f V\n", highest);
    return 0;
}
```

```output for=ex4-before.c
5.0 V
```

Save it as `ex4.c`. Which tool fits which macro?

::: hint
A whole number that is needed as an array size: `enum`. A `double`: `static const`.
:::

::: hint
The loop is best written out. Everybody can read a `for` loop, but nobody knows `FOR_EACH`.
:::

::: solution
```c file=ex4.c
#include <stdio.h>

enum { SENSORS = 3 };

static const double scale = 0.5;

static inline double to_volts(int raw)
{
    return raw * scale;
}

static inline double larger(double a, double b)
{
    return a > b ? a : b;
}

int main(void)
{
    const int raw[SENSORS] = {4, 10, 6};
    double highest = 0.0;

    for (int i = 0; i < SENSORS; i++) {
        highest = larger(highest, to_volts(raw[i]));
    }
    printf("%.1f V\n", highest);
    return 0;
}
```

```output for=ex4.c
5.0 V
```

With `LARGER(highest, TO_VOLTS(raw[i]))`, the conversion was calculated up to twice for each value. Here, it is calculated once.
:::
:::

::: challenge 5 The macro inspector
Write a program that reads `#define` lines of function-like macros from the standard input and reports the typical mistakes. (For any other line, print `not a macro with one parameter`.) For each line, it prints the name and all the problems found, separated by commas, or `ok`. For this input:

```
#define SQUARE(x) x * x
#define DOUBLE(x) ((x) + (x));
#define HALF(x) ((x) / 2)
```

```
SQUARE: parameter without brackets, no brackets around the whole, used twice
DOUBLE: semicolon at the end, used twice
HALF: ok
```

The second box is the output. In the rules, "the text" is everything behind the bracket with the parameter, without the spaces at the beginning. There is always exactly one parameter, with one or more letters:

1. *semicolon at the end*: the text ends with `;`. (For the other checks, leave the semicolon out.)
2. *parameter without brackets*: at one place, the parameter does not have a `(` directly before it and a `)` directly after it.
3. *no brackets around the whole*: the text does not begin with a `(` that is closed only by the very last character.
4. *used twice*: the parameter appears more than once.

Print the problems in the order: semicolon, parameter, whole, twice. Lines have at most 200 characters.

::: hint
A function that finds the next *whole word* in the text: the character before it and the one after it must not be a letter, a digit or an underscore.
:::

::: hint
For rule 3: count the brackets: +1 for each `(`, and -1 for each `)`. If the result is 0 before the last character, the first bracket does not enclose everything. `(x) * (x)` is an example.
:::

::: solution
```c file=ex5.c input="#define SQUARE(x) x * x\n#define DOUBLE(x) ((x) + (x));\n#define HALF(x) ((x) / 2)\n#define PRODUCT(n) (n) * (n)\n"
#include <ctype.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

enum { LINE = 202, NAME = 64 };

static bool is_name_char(char c)
{
    return isalnum((unsigned char)c) || c == '_';
}

/* The next place at which name stands as a whole word, or NULL. */
static const char *find_word(const char *text, const char *start, const char *name)
{
    size_t length = strlen(name);
    const char *p = start;

    while ((p = strstr(p, name)) != NULL) {
        bool free_before = p == text || !is_name_char(p[-1]);

        if (free_before && !is_name_char(p[length])) {
            return p;
        }
        p++;
    }
    return NULL;
}

/* Does the first bracket enclose everything? */
static bool is_enclosed(const char *text)
{
    size_t length = strlen(text);
    int depth = 0;

    if (length < 2 || text[0] != '(') {
        return false;
    }
    for (size_t i = 0; i < length; i++) {
        if (text[i] == '(') {
            depth++;
        } else if (text[i] == ')') {
            depth--;
        }
        if (depth == 0) {
            return i == length - 1;
        }
    }
    return false;
}

/* Prints a comma before every problem except the first one. */
static void report(bool problem, const char *text, int *problems)
{
    if (problem) {
        printf("%s%s", *problems > 0 ? ", " : " ", text);
        (*problems)++;
    }
}

static void inspect(const char *name, const char *parameter, char *text)
{
    size_t length = strlen(text);
    bool semicolon = length > 0 && text[length - 1] == ';';
    bool naked = false;
    int uses = 0;
    int problems = 0;
    const char *p = text;

    if (semicolon) {
        text[length - 1] = '\0';
    }
    while ((p = find_word(text, p, parameter)) != NULL) {
        const char *after = p + strlen(parameter);

        if (p == text || p[-1] != '(' || *after != ')') {
            naked = true;
        }
        uses++;
        p = after;
    }

    printf("%s:", name);
    report(semicolon, "semicolon at the end", &problems);
    report(naked, "parameter without brackets", &problems);
    report(!is_enclosed(text), "no brackets around the whole", &problems);
    report(uses > 1, "used twice", &problems);
    printf("%s\n", problems == 0 ? " ok" : "");
}

int main(void)
{
    char line[LINE] = "";
    char name[NAME] = "";
    char parameter[NAME] = "";
    char text[LINE] = "";

    while (fgets(line, sizeof line, stdin) != NULL) {
        if (sscanf(line, "#define %63[A-Za-z0-9_](%63[A-Za-z]) %201[^\n]",
                   name, parameter, text) == 3) {
            inspect(name, parameter, text);
        } else {
            printf("not a macro with one parameter\n");
        }
    }
    return 0;
}
```

```output for=ex5.c
#define SQUARE(x) x * x
SQUARE: parameter without brackets, no brackets around the whole, used twice
#define DOUBLE(x) ((x) + (x));
DOUBLE: semicolon at the end, used twice
#define HALF(x) ((x) / 2)
HALF: ok
#define PRODUCT(n) (n) * (n)
PRODUCT: no brackets around the whole, used twice
```

```output for=ex5.c input="#define HALF (x) ((x) / 2)\n#define MAXIMUM(x) (x > 100 ? 100 : x)\n"
#define HALF (x) ((x) / 2)
not a macro with one parameter
#define MAXIMUM(x) (x > 100 ? 100 : x)
MAXIMUM: parameter without brackets, used twice
```

There are real tools for this: `clang-tidy` has the check `bugprone-macro-parentheses`, which finds rules 2 and 3.
:::
:::

## Quiz [Core]

```quiz
Q: `#define CUBE(x) ((x) * (x) * (x))`. What is dangerous about `CUBE(read_number())`?
- [ ] The brackets are not enough :: All the necessary ones are there.
- [x] Three numbers are read :: Yes. The call appears three times in the text.
- [ ] Macros must not call any functions :: They may. But here, the call is multiplied.
why: What appears three times is calculated three times.

Q: What is `do { ... } while (0)` good for in a macro?
- [ ] For repeating the statements :: It runs exactly once.
- [x] So that several statements behave like a single one, with a semicolon behind it :: Yes, also between `if` and `else`.
- [ ] For speed :: The compiler removes the "loop" completely.
why: The call should look like a function call, and behave like one.

Q: Which is the best way for the size of an array that is used in several places in a file?
- [ ] `#define SIZE = 10;` :: With an equals sign and a semicolon, there are two mistakes in it.
- [ ] `int size = 10;` :: This is a variable. An array with it would be one of variable length.
- [x] `enum { SIZE = 10 };` :: Yes. A real constant with a scope, and the debugger knows it.
why: No replacement of text is needed for a number.

Q: How do you find out what a macro has become?
- [x] With `gcc -E` :: Yes. It shows the text after the preprocessor.
- [ ] In the debugger :: It sees only the result, and mostly does not know the name.
- [ ] With `nm` :: Macros do not appear in any symbol table.
why: Look at what the compiler gets.
```

## Summary [Core]

::: summary
- Macros replace text. They know no types, no scope and no order of calculation.
- Round brackets around each parameter and around the whole.
- Whatever appears twice in the text is calculated twice. No `++`, no calls as an argument.
- Several statements: `do { ... } while (0)`, without a semicolon at the end.
- For constants, `enum` or `static const`, for calculations `static inline`. A macro only if a function cannot do it.
- `gcc -E` shows what has become of it.

| To do this | Write this |
|---|---|
| calculate | `#define SQUARE(x) ((x) * (x))` |
| several statements | `#define F(x) do { ... } while (0)` |
| number of elements | `#define ARRAY_SIZE(a) (sizeof (a) / sizeof (a)[0])` |
| forget | `#undef NAME` |
| look at it | `gcc -E file.c` |
:::

You now know the dangers. But there are things that *only* macros can do: turn a name in the source text into a string, glue two names together into a new one, and produce an enum, its texts and a function from *one* list. That sounds like magic. The next chapter shows the trick.
