# Clever macros

When an `assert` fails, it prints this:

```c file=assert-demo.c broken exit=SIGABRT
#include <assert.h>
#include <stdio.h>

int main(void)
{
    int level = 120;

    printf("checking\n");
    fflush(stdout);
    assert(level <= 100 && "tank overflow");
    return 0;
}
```

```output for=assert-demo.c
checking
prog: assert-demo.c:10: main: Assertion `level <= 100 && "tank overflow"' failed.
```

It knows the file. It knows the line. It knows the name of the function. That is already surprising. But it also knows the *text* of your condition, letter by letter: `level <= 100 && "tank overflow"`. (The text behind `&&` is a popular trick: a string literal always counts as true, so it changes nothing. But it appears in the message.) The finished program consists of machine code. It does not contain your source text. So how can it print it?

No function in the world could do this. It only gets the result, a 0. But `assert` is a macro. The preprocessor works with the text, *before* anything is calculated. And there is a small sign, `#`, with which it can make a string literal out of this text. The string is then stored in the program like any other one.

::: goals
- Turn the source text of an argument into a string with `#`
- Glue two names together with `##`
- Write macros with any number of arguments
- Produce an enum, its names and more from one single list, with X-macros
:::

## # turns text into a string [Core]

In a function-like macro, **`#x`** makes a string literal out of the argument, exactly as it was written. A plain `x` beside it is replaced as usual:

```c file=stringify.c
#include <stdio.h>

#define SHOW(expression) printf("%s = %d\n", #expression, (expression))

int main(void)
{
    int apples = 7;

    SHOW(apples);
    SHOW(apples * 2 + 1);
    SHOW((int)sizeof(int));
    return 0;
}
```

```output for=stringify.c
apples = 7
apples * 2 + 1 = 15
(int)sizeof(int) = 4
```

A practical helper for searching for mistakes: you see the question and the answer, and write the expression only once. (You could also write `#expression " = %d\n"`: two string literals side by side are joined into one by the compiler.)

Together with a few names that the preprocessor always knows, `assert` is no secret any more:

| Name | Meaning |
|---|---|
| `__FILE__` | the name of the file, as a string |
| `__LINE__` | the number of the line |
| `__func__` | the name of the function (this one is not a macro, but a variable) |

```c file=my-check.c
#include <stdio.h>

#define CHECK(condition)                                        \
    do {                                                        \
        if (!(condition)) {                                     \
            printf("%s:%d: %s: not true: %s\n",                 \
                   __FILE__, __LINE__, __func__, #condition);   \
        }                                                       \
    } while (0)

static void test_tank(int level)
{
    CHECK(level >= 0);
    CHECK(level <= 100);
}

int main(void)
{
    test_tank(120);
    return 0;
}
```

```output for=my-check.c
my-check.c:14: test_tank: not true: level <= 100
```

Why must this be a macro? In a function `check`, `__LINE__` would always be the line of *that function*. The macro is inserted at the place of the call, and so it knows this place.

## ## glues together [Core]

**`a ## b`** joins two pieces (tokens, such as names or numbers) into one new one:

```c file=paste.c
#include <stdio.h>

#define BUTTON_HANDLER(name)                  \
    static void on_ ## name(void)             \
    {                                         \
        printf("button %s pressed\n", #name); \
    }

BUTTON_HANDLER(start)
BUTTON_HANDLER(stop)

int main(void)
{
    on_start();
    on_stop();
    return 0;
}
```

```output for=paste.c
button start pressed
button stop pressed
```

`on_ ## name` with `start` becomes `on_start`: a new name that did not exist before. Here, a macro writes two whole functions.

Use this sparingly. If somebody looks for `on_start` in your project, no search finds the place at which this function is written! It only exists after the preprocessor. For a few functions, writing them out is better.

There is one **trap** with both signs. What if the argument is itself the name of a macro? Normally, it is replaced by its text first. But next to `#` or `##`, the argument is taken *as you wrote it*:

```c file=two-steps.c
#include <stdio.h>

#define VERSION 42
#define TEXT_DIRECT(x) #x
#define TEXT(x) TEXT_DIRECT(x)

int main(void)
{
    printf("%s\n", TEXT_DIRECT(VERSION));
    printf("%s\n", TEXT(VERSION));
    return 0;
}
```

```output for=two-steps.c
VERSION
42
```

`TEXT_DIRECT(VERSION)` gives the text "VERSION". In `TEXT(VERSION)`, on the other hand, there is no `#` next to the parameter. There, the normal rule holds: the argument is replaced *first*, so `VERSION` becomes 42. Only then does `TEXT_DIRECT(42)` arise, and from it `"42"`. You will meet such pairs of macros in every larger project, often with names such as `STR` (the direct one) and `XSTR` (the one with the additional step). Now you know why there are two of them.

```quiz
Q: `#define NAME(x) #x`. What is `NAME(1 + 1)`?
- [x] `"1 + 1"` :: Yes, the text exactly as you wrote it.
- [ ] `"2"` :: Nothing is calculated. The preprocessor only knows text.
- [ ] `1 + 1` :: The `#` makes a string literal out of it.
why: Text in, text out, only with quotation marks.
```

## Any number of arguments [Core]

`printf` takes any number of arguments. A macro can pass them on. `...` stands for all the others, and **`__VA_ARGS__`** is replaced with them:

```c file=log.c
#include <stdio.h>

#define LOG(...)                                   \
    do {                                           \
        printf("[%s:%d] ", __func__, __LINE__);    \
        printf(__VA_ARGS__);                       \
        printf("\n");                              \
    } while (0)

int main(void)
{
    int level = 120;

    LOG("start");
    LOG("level %d of %d", level, 100);
    return 0;
}
```

```output for=log.c
[main:14] start
[main:15] level 120 of 100
```

A log with the place, without having to type the place each time. Real projects can often remove all these calls from the finished product with one option. (How this works is shown in [the next chapter](09-12-conditional-compilation.md).)

Why does `LOG` not have a parameter of its own for the format? Many people try this first: `#define LOG(format, ...) printf("[log] " format "\n", __VA_ARGS__)`. With `LOG("level %d", 5)`, it works. But `LOG("start")` becomes `printf("[log] " "start" "\n", )`. There is a comma too many, and that is an error.

The simplest solution is the one above, with only `...`. In other people's code, you will see two other solutions:

- `printf(format, ##__VA_ARGS__)`. This is an extension of GCC. Here, `##` does not glue. It removes the comma if nothing comes after it.
- `printf(format __VA_OPT__(,) __VA_ARGS__)`. This is new in C23. What stands in the brackets of `__VA_OPT__` appears only if there are further arguments.

## One list, many uses: X-macros [Core]

You know this problem from [Enums and flags](08-04-enums-and-flags.md): an enum, and beside it a table with the names. If you add a possibility, you have to think of both. With designated initialisers, the order can no longer go wrong. But you can still *forget* one.

What if there were only *one* list? And everything else came out of it by itself?

```c file=x-macro.c
#include <stdio.h>

/* The one and only list. */
#define FRUITS(X) \
    X(APPLE, 120) \
    X(BANANA, 80) \
    X(CHERRY, 5)

#define AS_ENUM(name, grams) FRUIT_ ## name,
#define AS_TEXT(name, grams) [FRUIT_ ## name] = #name,
#define AS_GRAMS(name, grams) [FRUIT_ ## name] = (grams),

enum fruit { FRUITS(AS_ENUM) FRUIT_COUNT };

static const char *const fruit_names[] = { FRUITS(AS_TEXT) };
static const int fruit_grams[] = { FRUITS(AS_GRAMS) };

int main(void)
{
    for (int i = 0; i < FRUIT_COUNT; i++) {
        printf("%d %s %d g\n", i, fruit_names[i], fruit_grams[i]);
    }
    return 0;
}
```

```output for=x-macro.c
0 APPLE 120 g
1 BANANA 80 g
2 CHERRY 5 g
```

This is called an **X-macro**. It uses something that you have not seen yet: you can hand over the *name of a macro* as an argument. The preprocessor puts it in, and then looks at the result once more. If there is now `AS_ENUM(APPLE, 120)`, it replaces this, too. (`AS_ENUM` alone, without a bracket behind it, stays as it is.)

Read it slowly, in three steps:

1. **`FRUITS(X)`** is a list. For each entry, it says: "apply `X` to it". What `X` is, it does not know. It is a parameter.
2. **`AS_ENUM`, `AS_TEXT`, `AS_GRAMS`** are three small macros that each say what is to be made of *one* entry.
3. **`FRUITS(AS_ENUM)`** puts the name `AS_ENUM` in the place of `X`, in the whole list: `AS_ENUM(APPLE, 120) AS_ENUM(BANANA, 80) AS_ENUM(CHERRY, 5)`, and out of this comes `FRUIT_APPLE, FRUIT_BANANA, FRUIT_CHERRY,`.

Let the preprocessor show you. (`grep -A3` prints three more lines after each hit.)

```console
$ gcc -std=c17 -E x-macro.c | grep -A3 '^enum fruit'
enum fruit { FRUIT_APPLE, FRUIT_BANANA, FRUIT_CHERRY, FRUIT_COUNT };

static const char *const fruit_names[] = { [FRUIT_APPLE] = "APPLE", [FRUIT_BANANA] = "BANANA", [FRUIT_CHERRY] = "CHERRY", };
static const int fruit_grams[] = { [FRUIT_APPLE] = (120), [FRUIT_BANANA] = (80), [FRUIT_CHERRY] = (5), };
```

And now add a line `X(DATE, 7)` at the end of the list. (The line above it then needs a `\` at its end.) The enum, the names, the weights and `FRUIT_COUNT`: all of them are right by themselves. Nothing can be forgotten, because there is only one place.

When is it worthwhile? If the same list is needed **in three or more forms**: error codes with names and texts, commands with help and function, settings with name and default value. For an enum with two names in a table, the normal way is easier to read.

```flow alt="The list FRUITS is applied three times: with AS_ENUM it becomes the enum, with AS_TEXT the table of names, with AS_GRAMS the table of weights."
One list: `FRUITS` -> with `AS_ENUM` -> `enum fruit`
One list: `FRUITS` -> with `AS_TEXT` -> the table `fruit_names`
One list: `FRUITS` -> with `AS_GRAMS` -> the table `fruit_grams`
```

::: mental-model The stencil and the guest list
You have a guest list: Ada, Bob, Cleo. For the party, you need place cards, name tags, and labels for the presents. You could write each name three times by hand. Or you take *one* list and three stencils: "Place of ___", "Hello, I am ___", "For ___". You put each stencil over the whole list. If a guest is added, you write them on the list, and run the three stencils over it again.

The list is `FRUITS`, and the stencils are `AS_ENUM` and its siblings.

**Where this breaks down:** a guest list is easy to read. A list of `X(...)` needs a comment for everybody who sees it for the first time.
:::

::: in-firmware Error codes from one list
Devices report errors as numbers: "E17". In the firmware, there is an enum for it. On the display, there should be a text. In the manual, a table. And in the service program on the PC, there is the same list once more. If they are maintained separately, sooner or later E17 means "sensor missing" in one place, and "battery empty" in another. That is why one likes to keep such lists as an X-macro in a file of their own, `errors.def` (how, is shown below). The firmware and the PC program include the same file. And a small third program includes it, too, and prints the table for the manual.
:::

## Mistakes everyone makes [Core]

::: mistake Only one step with # or ##
```c file=one-step.c broken
#include <stdio.h>

#define PORT 5
#define PIN_NAME(port) "pin_" #port

int main(void)
{
    printf("%s\n", PIN_NAME(PORT));
    return 0;
}
```

```output for=one-step.c
pin_PORT
```

**What you see:** `pin_PORT` in place of `pin_5`.

**Why:** next to `#`, the argument is not replaced.

**Fixed:** with the two macros `TEXT_DIRECT` and `TEXT` from above: `#define PIN_NAME(port) "pin_" TEXT(port)`. This gives `pin_5`.

**How to avoid it:** as soon as the argument itself can be a macro, use `TEXT(x)` in place of `#x`.
:::

::: mistake A comma that belongs to nobody
```c file=comma.c should-fail
#include <stdio.h>

#define PRINT_TWICE(statement) statement; statement

struct pair {
    int a;
    int b;
};

int main(void)
{
    PRINT_TWICE(printf("%d\n", 5));
    PRINT_TWICE(struct pair p = {1, 2});
    return 0;
}
```

```output for=comma.c tool=compiler lines=1-3
comma.c: In function ‘main’:
comma.c:13:39: error: macro ‘PRINT_TWICE’ passed 2 arguments, but takes just 1
   13 |     PRINT_TWICE(struct pair p = {1, 2});
[...]
```

**What you see:** the first call works, although there is a comma in it. The second one: "macro `PRINT_TWICE` passed 2 arguments, but takes just 1".

**Why:** the preprocessor cuts the arguments at the commas. Commas in *round* brackets do not count. But it does not know braces. So the two arguments here are `struct pair p = {1` and `2}`.

**Fixed:** do not hand over such a declaration to the macro. Write it in front, `struct pair p = {1, 2};`, and then use `p`. If a macro really must accept such commas, one writes it with `...` and `__VA_ARGS__`: `#define PRINT_TWICE(...) __VA_ARGS__; __VA_ARGS__`.

**How to avoid it:** be suspicious if a message counts arguments that you have not written.
:::

Some shorter ones:

- **`##` with something that gives no valid name, number or operator**: `a ## +`. GCC reports an error.
- **A backslash with a space behind it.** Strictly speaking, the macro ends there. GCC is generous. It continues the line all the same, and warns: "backslash and newline separated by space". Remove the space, because other compilers are not generous.
- **`LOG(text)` with a text from the user.** Then `text` is the format, and a `%s` in it is dangerous. Always `LOG("%s", text)`.
- **Hiding a `return` or `goto` in a macro.** Nobody who reads the call expects the function to end there.

::: wondering
**Why is it called X-macro?** The parameter is traditionally called `X`. It means nothing more than "something is to be put in here".

**Can the preprocessor repeat something?** A macro may contain a `for` loop, but this loop runs later, in the program. The preprocessor itself cannot say "do this for each entry". X-macros are the usual substitute.

**Do X-macros exist in other languages?** Many newer languages, such as Python or Java, do not need them. A program there can ask an enum for its names. In C, this information is gone after compiling.
:::

::: tip A comment with the result
Write a comment with an example above every macro that uses `##` or that is an X-macro: `/* BUTTON_HANDLER(start) creates on_start() */`. This costs one line, and saves every reader the use of `gcc -E`. It also helps with searching: if somebody looks for `on_start`, they find at least the comment.
:::

::: fun-fact An idea from the sixties
X-macros look like a modern trick. In fact, they are older than C. In the 1960s, programs were written in assembly, and an assembly programmer had the same problem as you: several tables whose entries must match, and nobody who checks it. The assemblers of the large computers had powerful macros. So somebody came up with the idea of writing the list only once, and running over it with different macros. Who it was does not seem to be recorded anywhere.

When the programmers moved over to C, they took the trick with them. It went from project to project, mostly without any explanation, and many a person has discovered it for themselves. In 2001, Randy Meyers described it in a magazine for C programmers, and wrote that the assembly programmers of the sixties needed such tools to keep a clear head.

The idea is still good. For a list that appears in four places, it is the best that C has to offer.
:::

## The list in a file of its own [Deeper]

If the list is long, or if several programs need it, it goes into a file of its own. By convention, it ends in `.def`, and has *no* include guard, because it is meant to be included several times:

```text file=colours.def
COLOUR(red,    0xff0000)
COLOUR(green,  0x00ff00)
COLOUR(blue,   0x0000ff)
```

```c file=colours.c
#include <stdio.h>
#include <string.h>

enum colour {
#define COLOUR(name, rgb) COLOUR_ ## name,
#include "colours.def"
#undef COLOUR
    COLOUR_COUNT
};

static const struct {
    const char *name;
    unsigned int rgb;
} colours[COLOUR_COUNT] = {
#define COLOUR(name, rgb) [COLOUR_ ## name] = {#name, rgb},
#include "colours.def"
#undef COLOUR
};

int main(void)
{
    for (int i = 0; i < COLOUR_COUNT; i++) {
        if (strcmp(colours[i].name, "green") == 0) {
            printf("green is number %d, %06x\n", i, colours[i].rgb);
        }
    }
    return 0;
}
```

```output for=colours.c
green is number 1, 00ff00
```

Before each `#include`, it is said what `COLOUR` means this time. After it, the macro is forgotten again. Compare it with the first form: there, the macro was handed over as a parameter, `FRUITS(AS_ENUM)`. Here, there is no parameter. The list always calls `COLOUR`, and `COLOUR` is defined differently each time. You will meet this form in compilers and in the Linux kernel.

## The exact rules [Expert]

- `#` may only stand in front of a parameter of a function-like macro. White space between the tokens of the argument becomes one space, and at the beginning and end it disappears. If the argument contains a string literal, the preprocessor puts a backslash in front of its quotation marks. So `#x` with `"a"` gives `"\"a\""`, and this prints `"a"`.
- A *token* is one word of the language: a name, a number, a string literal, or a sign such as `+` or `<=`. The result of `##` must be a single valid token. Otherwise, the behaviour is undefined. (GCC reports it.)
- If `#` and `##` stand directly side by side, as in `# a ## b`, it is unspecified which one comes first. So do not write this. If they stand in different places of the same macro, there is no problem.
- An empty argument is allowed. `a ## ` with nothing gives `a`.
- If a macro has a parameter in front of the `...`, as in `LOG(format, ...)`, then up to C17 a call must contain at least one comma. `LOG("a")` is not allowed, strictly speaking. GCC accepts it, and warns with `-Wpedantic`. C23 allows it.
- `__func__` is a variable that the compiler creates by itself: as though `static const char __func__[] = "name";` stood at the beginning of the function. That is why it cannot be joined with string literals.
- Neighbouring string literals are joined only after the preprocessor has finished with the macros. That is why `"pin_" #port` works.

## Exercises [Core]

Save your answers in `my-work/09-11/`, and check them from there with
`python3 ../../tools/try.py 09-11 1`.

::: exercise 1 Predict, then change
What does this program print?

```c file=ex1-start.c
#include <stdio.h>

#define SHOW(x) printf(#x ": %d\n", x)
#define MAKE(a, b) a ## b
#define TWO 2

int main(void)
{
    int value1 = 10;
    int value2 = 20;

    SHOW(value1 + 1);
    SHOW(MAKE(value, 2));
    SHOW(TWO);
    return 0;
}
```

```output for=ex1-start.c predict
value1 + 1: 11
MAKE(value, 2): 20
TWO: 2
```

Save it as `ex1.c`. Add one more macro, and change only the line `SHOW(TWO);`, so that it prints `2: 2`.

::: hint
Next to `#`, nothing is replaced.
:::

::: hint
`#define SHOW2(x) SHOW(x)`. What is replaced first?
:::

::: solution
```c file=ex1.c
#include <stdio.h>

#define SHOW(x) printf(#x ": %d\n", x)
#define SHOW_VALUE(x) SHOW(x)
#define MAKE(a, b) a ## b
#define TWO 2

int main(void)
{
    int value1 = 10;
    int value2 = 20;

    SHOW(value1 + 1);
    SHOW(MAKE(value, 2));
    SHOW_VALUE(TWO);
    return 0;
}
```

```output for=ex1.c
value1 + 1: 11
MAKE(value, 2): 20
2: 2
```
:::
:::

::: exercise 2 Complete the tests
Complete the macro `EXPECT_EQ(actual, expected)` for `int` values. If they are equal, only `passed` grows. If not, it prints the line, the text of the first argument, and both values, and `failed` grows. Each argument may be calculated only once. Save the program as `ex2.c`.

```c file=ex2-starter.c starter
#include <stdio.h>

static int passed;
static int failed;

#define EXPECT_EQ(actual, expected) /* your code here */

static int add(int a, int b)
{
    return a + b;
}

static int calls;

static int count(void)
{
    calls++;
    return calls;
}

int main(void)
{
    EXPECT_EQ(add(2, 3), 5);
    EXPECT_EQ(count(), 1);
    EXPECT_EQ(add(2, 2), 5);
    EXPECT_EQ(calls, 1);
    printf("%d passed, %d failed\n", passed, failed);
    return 0;
}
```

The output should be (your line number may be a different one):

```
line 37: add(2, 2) is 4, expected 5
3 passed, 1 failed
```

::: hint
Store both arguments in local variables of the macro first.
:::

::: hint
Choose names for them that nobody else uses, such as `expect_a` and `expect_e`.
:::

::: solution
```c file=ex2.c
#include <stdio.h>

static int passed;
static int failed;

#define EXPECT_EQ(actual, expected)                          \
    do {                                                     \
        int expect_a = (actual);                             \
        int expect_e = (expected);                           \
                                                             \
        if (expect_a == expect_e) {                          \
            passed++;                                        \
        } else {                                             \
            failed++;                                        \
            printf("line %d: %s is %d, expected %d\n",       \
                   __LINE__, #actual, expect_a, expect_e);   \
        }                                                    \
    } while (0)

static int add(int a, int b)
{
    return a + b;
}

static int calls;

static int count(void)
{
    calls++;
    return calls;
}

int main(void)
{
    EXPECT_EQ(add(2, 3), 5);
    EXPECT_EQ(count(), 1);
    EXPECT_EQ(add(2, 2), 5);
    EXPECT_EQ(calls, 1);
    printf("%d passed, %d failed\n", passed, failed);
    return 0;
}
```

```output for=ex2.c
line 37: add(2, 2) is 4, expected 5
3 passed, 1 failed
```

All test frameworks for C are built on this idea. In contrast to `assert`, the program goes on after a failure, and you see all of them at once.
:::
:::

::: exercise 3 Repair the traffic light
The program should print `0 red 30`, `1 yellow 3`, `2 green 25`. It has three mistakes. Save it as `ex3.c`.

```c file=ex3-starter.c starter
#include <stdio.h>

#define LIGHTS(X) \
    X(red, 30) \
    X(yellow, 3)
    X(green, 25)

#define AS_ENUM(name, seconds) LIGHT_ # name,
#define AS_NAME(name, seconds) name,
#define AS_SECONDS(name, seconds) seconds,

enum light { LIGHTS(AS_ENUM) LIGHT_COUNT };

static const char *const names[] = { LIGHTS(AS_NAME) };
static const int seconds[] = { LIGHTS(AS_SECONDS) };

int main(void)
{
    for (int i = 0; i < LIGHT_COUNT; i++) {
        printf("%d %s %d\n", i, names[i], seconds[i]);
    }
    return 0;
}
```

::: hint
A macro over several lines needs something at the end of each line except the last one.
:::

::: hint
Gluing or making a string: which sign is for which? In `AS_ENUM` and `AS_NAME`, something about this is wrong.
:::

::: solution
```c file=ex3.c
#include <stdio.h>

#define LIGHTS(X) \
    X(red, 30) \
    X(yellow, 3) \
    X(green, 25)

#define AS_ENUM(name, seconds) LIGHT_ ## name,
#define AS_NAME(name, seconds) #name,
#define AS_SECONDS(name, seconds) seconds,

enum light { LIGHTS(AS_ENUM) LIGHT_COUNT };

static const char *const names[] = { LIGHTS(AS_NAME) };
static const int seconds[] = { LIGHTS(AS_SECONDS) };

int main(void)
{
    for (int i = 0; i < LIGHT_COUNT; i++) {
        printf("%d %s %d\n", i, names[i], seconds[i]);
    }
    return 0;
}
```

```output for=ex3.c
0 red 30
1 yellow 3
2 green 25
```
:::
:::

::: exercise 4 From an empty file
A device has these settings:

| Name | Default | Smallest | Largest |
|---|---|---|---|
| `volume` | 5 | 0 | 10 |
| `brightness` | 80 | 10 | 100 |
| `timeout` | 30 | 1 | 600 |

Write them down exactly *once*, as an X-macro. From it, produce:

- a structure `struct settings` with one `int` member for each setting,
- a constant `defaults` of this type,
- a function `bool settings_set(struct settings *s, const char *name, int value)`, which returns `false` for an unknown name or a value outside of the limits,
- a function that prints all of them.

The program `ex4.c` reads pairs of name and value until the end of the input, prints `cannot set NAME` for each one that is not possible, and all the settings at the end:

```
volume 7
brightness 500
cannot set brightness
speed 3
cannot set speed
volume = 7
brightness = 80
timeout = 30
```

(The lines with a name and a number are typed.)

::: hint
For the structure: `#define AS_MEMBER(name, value, low, high) int name;`
:::

::: hint
For `settings_set`: each entry becomes an `if` that compares the name, checks the limits, and stores: `if (strcmp(name, #member) == 0) { ... }`. Be careful that the parameter of the function and that of the macro do not have the same name.
:::

::: solution
```c file=ex4.c input="volume 7\nbrightness 500\nspeed 3\n"
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

/* X(name, default, smallest, largest) */
#define SETTINGS(X)           \
    X(volume, 5, 0, 10)       \
    X(brightness, 80, 10, 100) \
    X(timeout, 30, 1, 600)

#define AS_MEMBER(member, preset, low, high) int member;
#define AS_DEFAULT(member, preset, low, high) .member = (preset),

struct settings { SETTINGS(AS_MEMBER) };

static const struct settings defaults = { SETTINGS(AS_DEFAULT) };

/* false: unknown name, or outside of the limits */
static bool settings_set(struct settings *s, const char *name, int value)
{
#define AS_SETTER(member, preset, low, high)      \
    if (strcmp(name, #member) == 0) {             \
        if (value < (low) || value > (high)) {    \
            return false;                         \
        }                                         \
        s->member = value;                        \
        return true;                              \
    }

    SETTINGS(AS_SETTER)
    return false;
}

static void settings_print(const struct settings *s)
{
#define AS_PRINT(member, preset, low, high) printf("%s = %d\n", #member, s->member);

    SETTINGS(AS_PRINT)
}

int main(void)
{
    struct settings s = defaults;
    char name[32] = "";
    int value = 0;

    while (scanf("%31s %d", name, &value) == 2) {
        if (!settings_set(&s, name, value)) {
            printf("cannot set %s\n", name);
        }
    }
    settings_print(&s);
    return 0;
}
```

```output for=ex4.c
volume 7
brightness 500
cannot set brightness
speed 3
cannot set speed
volume = 7
brightness = 80
timeout = 30
```

One more setting is one more line, and everything else is added by itself: the member, the default, the check and the output.
:::
:::

::: challenge 5 A calculator from a list
Write a program with a list of operations as an X-macro. Each entry has a name, the sign, and the *expression*:

```c part
#define OPERATIONS(X)      \
    X(add, "+", a + b)     \
    X(subtract, "-", a - b) \
    X(multiply, "*", a * b) \
    X(power, "^", power_of(a, b))
```

From the list, produce:

1. for each operation, a function `static long op_add(long a, long b)`, and so on,
2. a table with sign, name and function pointer,
3. the line of help that appears for an unknown sign: `use one of: + (add) - (subtract) * (multiply) ^ (power)`

The program gets three arguments, `ex5 6 '*' 7`, and prints `6 multiply 7 = 42`. For wrong input, it prints the line of help on `stderr` and returns 1. (You may assume that nothing overflows. You must also write the function `power_of(a, b)`, a to the power of b. For a negative exponent, it gives 0. It must stand above the place at which the functions are produced.)

::: hint
`#define AS_FUNCTION(name, sign, expression) static long op_ ## name(long a, long b) { return expression; }`
:::

::: hint
The entries of the table: `{sign, #name, op_ ## name},`. The line of help can be put together from string literals: `" " sign " (" #name ")"`.
:::

::: solution
```c file=ex5.c args="6 * 7"
#include <errno.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* X(name, sign, expression with a and b) */
#define OPERATIONS(X)       \
    X(add, "+", a + b)      \
    X(subtract, "-", a - b) \
    X(multiply, "*", a * b) \
    X(power, "^", power_of(a, b))

static long power_of(long base, long exponent)
{
    long result = exponent < 0 ? 0 : 1;

    for (long i = 0; i < exponent; i++) {
        result *= base;
    }
    return result;
}

/* creates op_add(a, b) and so on */
#define AS_FUNCTION(name, sign, expression)      \
    static long op_ ## name(long a, long b)      \
    {                                            \
        return expression;                       \
    }

OPERATIONS(AS_FUNCTION)

#define AS_ENTRY(name, sign, expression) {sign, #name, op_ ## name},
#define AS_HELP(name, sign, expression) " " sign " (" #name ")"

static const struct {
    const char *sign;
    const char *name;
    long (*run)(long a, long b);
} operations[] = { OPERATIONS(AS_ENTRY) };

static bool parse_long(const char *text, long *result)
{
    char *end = NULL;

    errno = 0;
    *result = strtol(text, &end, 10);
    return end != text && *end == '\0' && errno == 0;
}

int main(int argc, char *argv[])
{
    long a = 0;
    long b = 0;

    if (argc == 4 && parse_long(argv[1], &a) && parse_long(argv[3], &b)) {
        for (size_t i = 0; i < sizeof operations / sizeof operations[0]; i++) {
            if (strcmp(operations[i].sign, argv[2]) == 0) {
                printf("%ld %s %ld = %ld\n", a, operations[i].name, b,
                       operations[i].run(a, b));
                return 0;
            }
        }
    }
    fprintf(stderr, "use one of:" OPERATIONS(AS_HELP) "\n");
    return 1;
}
```

```output for=ex5.c
6 multiply 7 = 42
```

```output for=ex5.c args="2 ^ 10"
2 power 10 = 1024
```

```output for=ex5.c args="2 / 10" exit=1
use one of: + (add) - (subtract) * (multiply) ^ (power)
```

Division is missing. Add it as one line: `X(divide, "/", b == 0 ? 0 : a / b)`. No other place in the program has to be touched.
:::
:::

## Quiz [Core]

```quiz
Q: What does `#x` do in a macro?
- [ ] It counts the characters of `x` :: This would be the job of `sizeof`.
- [ ] It makes a comment out of it :: Comments have long been removed at this point.
- [x] It makes a string literal out of the text of the argument :: Yes.
why: This is how `assert` knows your condition.

Q: Why must a check that prints the line of the *call* be a macro?
- [ ] Because functions cannot use `__LINE__` :: They can. But then it is their own line.
- [x] Because it is inserted at the place of the call, and `__LINE__` is replaced there :: Yes.
- [ ] Because macros are faster :: This does not matter here.
why: The place at which the text lands decides.

Q: What is the main advantage of an X-macro?
- [ ] The program becomes smaller :: The result is the same as when written by hand.
- [x] A list that is needed in several forms is written only once :: Yes. So nothing can be forgotten or contradict itself.
- [ ] It is easier to read :: At first sight, it is harder.
why: One source, several results.

Q: `#define V 7`, `#define S(x) #x`. What is `S(V)`?
- [ ] `"7"` :: For this, a second step would be needed.
- [ ] An error :: It is allowed, and only surprising.
- [x] `"V"` :: Yes. Next to `#`, the argument is not replaced.
why: That is why there are pairs such as `STR` and `XSTR`.
```

## Summary [Core]

::: summary
- `#x` makes a string out of an argument, and `a ## b` glues two tokens together.
- Next to `#` and `##`, arguments are not replaced. If they are to be, a second macro is needed.
- `__FILE__`, `__LINE__` and `__func__` name the place. In a macro, it is the place of the call.
- `...` and `__VA_ARGS__` pass on any number of arguments.
- X-macro: one list with `X(...)`, and a small macro for each form in which it is needed.
- Clever macros need a comment with an example.

| To do this | Write this |
|---|---|
| text of an expression | `#expression` |
| new name | `on_ ## name` |
| value of a macro as text | `#define TEXT_DIRECT(x) #x`, `#define TEXT(x) TEXT_DIRECT(x)` |
| pass on everything | `#define LOG(...) printf(__VA_ARGS__)` |
| one list | `#define LIST(X) X(a) X(b)` |
| use it | `enum { LIST(AS_ENUM) COUNT };` |
:::

One ability of the preprocessor is still missing, and it is perhaps the most important one: it can *leave out* parts of the source text. In this way, one and the same program can be translated for Linux and for Windows, for testing and for the customer, for the large device and for the small one. How this works, and how one avoids getting lost in it, comes next.
