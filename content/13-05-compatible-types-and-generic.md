# Compatible types and _Generic

Two people write a program together. One of them stores a total, in the file `counter.c`:

```c file=counter.c part
int total = 7;
int next = 9;

void add(int n)
{
    total += n;
}
```

The other one uses it, in the file `shop.c`. "It was a `long`, wasn't it?"

```c file=shop.c part
#include <stdio.h>

extern long total;
void add(int n);

int main(void)
{
    add(3);
    printf("%ld\n", total);
    return 0;
}
```

7 plus 3 is 10. The compiler has no objections, and neither has the linker:

```console
$ gcc -std=c17 -Wall -Wextra -Wpedantic shop.c counter.c -o shop
$ ./shop
38654705674
```

Where does this number come from? `main` has read 8 bytes at the place of `total`, but the variable has only 4. The other four belong to `next`, which happens to lie behind it. The lowest byte comes first, so the 9 in `next` became the upper half of the `long`: 9 times 4,294,967,296 (2 to the power of 32), plus 10.

Each of the two files is correct by itself. The mistake lies *between* them. In this chapter, you learn when two types count as the same for C, and why nobody has complained here. And you get to know the only tool of C that can choose according to a type.

::: goals
- Say when two types are compatible, and what happens if they are not
- Find different opinions between two files
- Write a macro with `_Generic` that treats each type in its own way
- Know why `'a'` is an `int`, and what this means for the choice
:::

## Two files, two opinions [Core]

The compiler looks at one `.c` file at a time. In `shop.c`, it sees only `extern long total;` and believes it. The linker then joins names: `total` here, `total` there, fine. An ordinary object file of a C program contains **no information about the types**. So the linker cannot compare anything.

The standard says: all declarations of the same variable or function must have **compatible types**. If they do not, the behaviour is undefined. If both declarations are in the *same* file, the compiler must report the contradiction. If they are in two files, neither the compiler nor the linker has to report anything.

From this follows the most important rule for programs with several files, and you have followed it since Part 9:

```flow alt="The declaration stands only once, in a header. The file that defines the variable includes the header, too. So the compiler sees the declaration and the definition together, and reports a contradiction."
The declaration stands only *once*, in a header -> *All* files include it, also the one that contains the definition -> There, the compiler sees both together -> Each contradiction is an error [good]
```

With the header, the mistake is found at once. Suppose that `counter.c` begins with `#include "counter.h"`, as it should. (The first command makes such a version of the file: the line with the `#include`, and then everything from `counter.c`.)

```c file=counter.h
#ifndef COUNTER_H
#define COUNTER_H

extern long total;
void add(int n);

#endif
```

```console
$ (echo '#include "counter.h"'; cat counter.c) > with-header.c
$ gcc -std=c17 -c with-header.c 2>&1 | grep error
with-header.c:2:5: error: conflicting types for ‘total’; have ‘int’
```

Now somebody has to decide which of the two is right, and change the header or the variable. This is the reason why a module always includes its *own* header. And there is a second possibility: with `-flto` ("link-time optimisation"), GCC writes the types into the object files, and compares them when it links:

```console
$ gcc -std=c17 -O2 -flto shop.c counter.c -o shop 2>&1 | grep warning
shop.c:3:13: warning: type of ‘total’ does not match original declaration [-Wlto-type-mismatch]
```

::: mental-model Two halves of a contract
Two people sign a contract, each on their own sheet, in two different rooms. Nobody lays the sheets next to each other. As long as the same thing stands on both, all goes well. If "4 bytes" stands on one, and "8 bytes" on the other, each one acts correctly according to their own sheet, and the result is still wrong.

The header is *one* sheet for both.

**Where this breaks down:** with people, a different opinion comes to light when they talk. Two object files never talk about types.
:::

## When are types compatible? [Core]

"Compatible" does not mean "can be converted". An `int` can be converted into a `double`, and still, they are not compatible. It means: for C, they are *the same type*, perhaps with parts that are still open.

| Type 1 | Type 2 | Compatible? |
|---|---|---|
| `int` | `signed int`, or a `typedef` for it | yes, only another name |
| `int` | `long` | **no**, even where they have the same size |
| `long` | `long long` | **no**, although both have 64 bits here |
| `char` | `signed char` | **no**. `char`, `signed char` and `unsigned char` are three different types. |
| `int` | `const int` | **no** |
| `int *` | `const int *` | **no** (but the first one may be assigned to the second one) |
| `int[10]` | `int[]` | yes: the size is still open |
| `int[10]` | `int[20]` | **no** |
| `int (int)` | `int ()` | yes in C17: the parameters are still open |
| `enum color` | an integer type | yes, with *one* of them. The compiler chooses which. |
| `struct point` in two files | with the same tag and the same members | yes |
| two structures with equal members in the *same* file | but different tags | **no** |

Three of these lines need a sentence more.

- **`int` and `long`.** On a Cortex-M, both have 32 bits. So our shop would print 10 there, although its behaviour is just as undefined. The mistake shows itself only when the program moves to a PC.
- **`int32_t`** is a `typedef`. On a PC, it is an `int`. With the compiler for Cortex-M, it is a `long`. So `int *` and `int32_t *` are compatible on the one, and not on the other. That is why such mixtures give warnings only when you build for the chip.
- **`enum`.** GCC chooses `unsigned int` if no constant is negative. So the `enum` type is compatible with `unsigned int`, and not with `int`. The constants themselves are always `int`.

### Two descriptions become one

If there are two compatible declarations, and one knows more than the other, C puts them together. The result is called the **composite type**:

```c file=composite.c
#include <stdio.h>

extern int table[];                     /* how many? Not known yet. */

int table[5] = {1, 2, 3, 4, 5};

int main(void)
{
    printf("%zu\n", sizeof table / sizeof table[0]);
    return 0;
}
```

```output for=composite.c
5
```

Directly after the line with `extern`, `sizeof table` would be an error, because the size is missing. After the definition, the type is complete: `int[5]`. This is why one can write `extern int table[];` into a header, although only one `.c` file knows the size. (All other files can use the elements of `table`, but not `sizeof table`.)

```quiz
Q: In `a.c` stands `int speed;`, and in `b.c` stands `extern unsigned int speed;`. What does the standard say?
- [ ] Fine, both have 32 bits :: The size is not the question.
- [x] The types are not compatible, so the behaviour is undefined :: Yes. Mostly, it "works". But nobody promises it.
- [ ] The linker reports an error :: It does not know any types.
why: Each declaration belongs into a header that both files include.
```

::: fun-fact When a missing line became an error
In the first C, one could call a function that nobody had declared. The compiler then simply assumed: it returns an `int`. This was convenient, and on the machines of that time, an address and an `int` often had the same size.

On 64-bit computers, it became a trap. If somebody forgot `#include <stdlib.h>` and wrote `int *p = malloc(100);`, the compiler took the address for an `int`. Only 32 of its 64 bits arrived, and the program crashed, but only if the address was large enough.

C99 forbade this in 1999. But GCC went on giving only a warning, so that old programs could still be built, and many people did not read the warning. With GCC 14, this ended. Now it is an error, and there is no program at all. Since then, it is also an error to assign a pointer to an `int`, or to a pointer of another type without a cast. The makers of GCC wrote a guide of several pages about how to repair old programs.
:::

## Choosing by type: _Generic [Core]

In [Macros](09-10-macros.md), you saw a first example of `_Generic`. Now we look at it properly. It is a kind of `switch`, but for *types*, and it is decided while translating:

```c file=names.c
#include <stdio.h>

#define TYPE_NAME(x) _Generic((x), \
    char: "char",                  \
    int: "int",                    \
    unsigned int: "unsigned int",  \
    long: "long",                  \
    float: "float",                \
    double: "double",              \
    char *: "char *",              \
    int *: "int *",                \
    default: "something else")

int main(void)
{
    char letter = 'a';
    const int fixed = 5;
    short small = 1;
    int list[3] = {0};

    printf("%s\n", TYPE_NAME(letter));
    printf("%s\n", TYPE_NAME(fixed));
    printf("%s\n", TYPE_NAME(small));
    printf("%s\n", TYPE_NAME(small + small));
    printf("%s\n", TYPE_NAME(list));
    printf("%s\n", TYPE_NAME("text"));
    printf("%s\n", TYPE_NAME('a'));
    printf("%s\n", TYPE_NAME(letter == 'a'));
    return 0;
}
```

```output for=names.c
char
int
something else
int
int *
char *
int
int
```

The form is `_Generic(expression, type: result, type: result, default: result)`. The compiler determines the type of the expression, looks for the *compatible* type in the list, and puts its result in place of the whole thing. The expression itself is **never calculated**. `_Generic(i++, ...)` does not change `i`.

Look at the output. It is a good test of what you know about types:

- `fixed` is found as `int`. The type of the *value* counts, and a value has no `const`. (This is only about the variable itself. A `const char *` stays a `const char *`, because there, `const` belongs to the characters that it points to.)
- `small + small` is an `int`: small types become `int` when one calculates. You know this from [Integer conversions](04-08-integer-conversions.md).
- `list` becomes a pointer to its first element, as nearly everywhere.
- **`'a'` is an `int`**, and not a `char`. This is so in C, and different in C++.
- A comparison gives an `int` as well, and not a `bool`.

Nothing is converted for the choice. A `short` does not land at `int`, although it would fit. It lands at `default`. If there is no `default`, and no type fits, you get an error. Often, this is just what you want: an unknown type should *not* pass.

### Choosing a function

The most frequent use is one name for several functions:

```c file=show.c flags="-Wshadow -Wconversion"
#include <stdio.h>

static void show_int(int x)
{
    printf("%d\n", x);
}

static void show_double(double x)
{
    printf("%.2f\n", x);
}

static void show_text(const char *x)
{
    printf("\"%s\"\n", x);
}

#define SHOW(x) _Generic((x),  \
    int: show_int,             \
    double: show_double,       \
    char *: show_text,         \
    const char *: show_text)(x)

int main(void)
{
    const char *name = "Ada";

    SHOW(42);
    SHOW(2.5);
    SHOW("text");
    SHOW(name);
    return 0;
}
```

```output for=show.c
42
2.50
"text"
"Ada"
```

Look at the end of the macro: `)(x)`. `_Generic` chooses only the *name* of the function. After that comes the call, once for all of them. Why not write `int: show_int(x), char *: show_text(x)`? Because **all** entries must be correct C, also those that are not chosen. With `x = 42`, the line `show_text(42)` would be an error, although nobody ever wants to carry it out.

`char *` and `const char *` are two types, so both must be in the list. A text in quotes has the type `char *` in C, although one must not change it. (`const` came into the language only later.) And `name` is a `const char *`.

::: tip When is it worth it?
Not often. Three functions with good names, `show_int`, `show_double` and `show_text`, are easier to read and to search for. `_Generic` is worth it if many callers would otherwise choose the wrong function: for absolute values, for test macros, for logging. Then a wrong type becomes an error, where before there was a silent conversion.
:::

::: in-firmware Registers of three sizes
The registers of a chip have 8, 16 or 32 bits, and each one must be written in its own size. If a register with 8 bits is written with 32, the three bytes behind it are changed as well, and these are other registers. Some teams therefore use a macro that chooses the size by the type of the pointer:

```c part
#define REG_WRITE(address, value) _Generic((address), \
    volatile uint8_t *: write8,                       \
    volatile uint16_t *: write16,                     \
    volatile uint32_t *: write32)((address), (value))
```

If somebody hands over an ordinary number in place of a pointer, there is no fitting entry, and the program is not translated.
:::

## Mistakes everyone makes [Core]

::: mistake Two entries for the same type
```c file=twice.c broken
#include <stddef.h>
#include <stdio.h>

#define KIND(x) _Generic((x),       \
    unsigned long: "unsigned long", \
    size_t: "size_t",               \
    default: "other")

int main(void)
{
    printf("%s\n", KIND(sizeof(int)));
    return 0;
}
```

```output for=twice.c tool=compiler
twice.c: In function ‘main’:
twice.c:6:5: error: ‘_Generic’ specifies two compatible types
    6 |     size_t: "size_t",               \
      |     ^~~~~~
twice.c:11:20: note: in expansion of macro ‘KIND’
   11 |     printf("%s\n", KIND(sizeof(int)));
      |                    ^~~~
twice.c:5:5: note: compatible type is here
    5 |     unsigned long: "unsigned long", \
      |     ^~~~~~~~
twice.c:11:20: note: in expansion of macro ‘KIND’
   11 |     printf("%s\n", KIND(sizeof(int)));
      |                    ^~~~
twice.c:6:5: error: ‘_Generic’ selector matches multiple associations
    6 |     size_t: "size_t",               \
      |     ^~~~~~
twice.c:11:20: note: in expansion of macro ‘KIND’
   11 |     printf("%s\n", KIND(sizeof(int)));
      |                    ^~~~
twice.c:5:5: note: other match is here
    5 |     unsigned long: "unsigned long", \
      |     ^~~~~~~~
twice.c:11:20: note: in expansion of macro ‘KIND’
   11 |     printf("%s\n", KIND(sizeof(int)));
      |                    ^~~~
```

(The *selector* is the expression that decides, and an *association* is one entry of the list.)

**What you see:** an error on 64-bit Linux. For a Cortex-M, the same file is translated without a word.

**Why:** `size_t` is only another name, on 64-bit Linux for `unsigned long`. So the same type would stand in the list twice. On the chip, `size_t` is an `unsigned int`, and there, they are two types.

**Fixed:** list only the basic types: `unsigned int`, `unsigned long`, `unsigned long long`. Then every `size_t` is among them.

**How to avoid it:** never put a basic type and a `typedef` name into the same list. A list of nothing but `uint8_t`, `uint16_t` and `uint32_t` is fine, because these three are always different from each other.
:::

::: mistake A declaration written by hand
"I need only one function from this module. I will not include the whole header for it."

```c part
extern int sensor_read(int channel);        /* in main.c */
```

**What you see:** it works. A year later, somebody changes the function so that it returns a `float`, in `sensor.c` and in `sensor.h`. All files are translated without any message, and `main.c` calculates with nonsense.

**Why:** the line in `main.c` is a second sheet of the contract, and nobody has updated it.

**How to avoid it:** never declare functions of other modules by hand. If you search for `extern` in all `.c` files, you find such lines.
:::

Some shorter ones:

- **Expecting `'a'` to go to `char:`.** It is an `int`. Only a *variable* of the type `char` gets there.
- **`float` forgotten.** `2.5f` is a `float`, and is not converted into a `double` for the choice.
- **`bool` and comparisons.** `x > 3` is an `int`. If you want to have a `bool`, write `(bool)(x > 3)`.
- **`int f();` for a function without parameters.** In C17, this says *nothing* about the parameters, and is compatible with nearly everything. Write `int f(void);`. (In C23, `int f();` means the same as `int f(void);`.)

::: wondering
**Is `_Generic` a function?** No. While the program is running, nothing is left of it. It is gone after translating, like a macro.

**Can one do this with C++ or Rust more nicely?** Yes. There, a function can exist several times with different parameters (*overloading*), or be written once for all types. C has only this small tool.

**Why this ugly name?** Names that begin with an underscore and a capital letter have always been reserved for the language. So no existing program could contain a variable with this name when it was introduced in C11.
:::

## More about the choice [Deeper]

One can use `_Generic` to *check* a type. This macro does not translate if its argument is anything other than an `int *`:

```c file=check-type.c
#include <stdio.h>

#define IS_INT_POINTER(p) _Generic((p), int *: 1, default: 0)

#define COUNT(array) \
    (sizeof(array) / sizeof((array)[0]) \
     + 0 * sizeof(char[_Generic(&(array), int (*)[sizeof(array) / sizeof(int)]: 1)]))

int main(void)
{
    int list[7] = {0};
    int *p = list;

    printf("%d %d\n", IS_INT_POINTER(p), IS_INT_POINTER(2.5));
    printf("%zu\n", COUNT(list));
    /* printf("%zu\n", COUNT(p));          does not compile: p is no array */
    return 0;
}
```

```output for=check-type.c
1 0
7
```

`COUNT` is the well-known macro for the number of elements, and its second line is a guard. Read it from the inside to the outside:

- `int (*)[7]` means "pointer to an array of 7 `int`". This is the type of `&list`. So the entry fits, and `_Generic` gives 1.
- `sizeof(char[1])` is 1, and 0 times 1 is 0. So the guard adds nothing to the result. It is only there so that the compiler has to look at the `_Generic`.
- `&p` is an `int **`. No entry fits, and there is no `default`. So the most frequent mistake with this macro becomes an error of the compiler. (This one works only for arrays of `int`. For all types, one needs `typeof`, which belongs to the language from C23 on.)

## The exact rules [Expert]

- Compatible types are described in 6.2.7 of the standard, and for the single kinds in 6.7.2 to 6.7.6.
- For structures in *different* files, the tag must be the same, and the members must correspond in number, order, name and type. In the same file, each structure with a tag of its own is a new type. (C23 has relaxed this: two complete declarations with the same tag and the same content in one file are now allowed, and compatible.)
- Pointers are compatible if the types that they point to are, and if both have the same qualifiers (`const`, `volatile`, `restrict`). Functions are compatible if their return types are, and their parameters in number and type. For this, `const` at a parameter itself is not counted: `void f(int)` and `void f(const int)` are compatible.
- In `_Generic`, the expression loses its qualifiers, arrays become pointers, and functions become pointers to functions. This was clarified after C11. Early compilers did it differently.
- In the next version of the standard, called C2Y for the time being, a type may stand in the first place of `_Generic` as well.

## Exercises [Core]

Save your answers in `my-work/13-05/`, and check them from there with
`python3 ../../tools/try.py 13-05 1`.

::: exercise 1 Predict, then change
What does this program print?

```c file=ex1-start.c
#include <stdio.h>

#define KIND(x) _Generic((x), int: "whole", double: "with a point", default: "unknown")

int main(void)
{
    float f = 1.0f;
    char c = 'x';

    printf("%s\n", KIND(10 / 4));
    printf("%s\n", KIND(10 / 4.0));
    printf("%s\n", KIND(f));
    printf("%s\n", KIND(f * 2.0));
    printf("%s\n", KIND(c));
    printf("%s\n", KIND(c + 1));
    return 0;
}
```

```output for=ex1-start.c predict
whole
with a point
unknown
with a point
unknown
whole
```

Save it as `ex1.c`, and change `KIND` so that `float` counts as `with a point`, and `char` as `letter`. Then the third line and the fifth one are different.

::: hint
Each type needs its own entry, even if the result is the same.
:::

::: solution
```c file=ex1.c flags="-Wshadow"
#include <stdio.h>

#define KIND(x) _Generic((x),  \
    char: "letter",            \
    int: "whole",              \
    float: "with a point",     \
    double: "with a point",    \
    default: "unknown")

int main(void)
{
    float f = 1.0f;
    char c = 'x';

    printf("%s\n", KIND(10 / 4));
    printf("%s\n", KIND(10 / 4.0));
    printf("%s\n", KIND(f));
    printf("%s\n", KIND(f * 2.0));
    printf("%s\n", KIND(c));
    printf("%s\n", KIND(c + 1));
    return 0;
}
```

```output for=ex1.c
whole
with a point
with a point
with a point
letter
whole
```

`f * 2.0` is a `double`, because 2.0 is one, and the larger type wins. `c + 1` is an `int`.
:::
:::

::: exercise 2 Complete the largest one
The usual macro `MAX(a, b)` calculates one of its arguments twice. A function does not do that. With `_Generic`, one name can call the right function for each type. Complete the macro so that it calls the right one of the three functions, by the type of the *first* argument. For any other type, there should be an error. Save the program as `ex2.c`.

```c file=ex2-starter.c starter
#include <stdio.h>
#include <string.h>

static int max_int(int a, int b)
{
    return a > b ? a : b;
}

static double max_double(double a, double b)
{
    return a > b ? a : b;
}

/* The one that comes later in the dictionary. */
static const char *max_text(const char *a, const char *b)
{
    return strcmp(a, b) > 0 ? a : b;
}

#define MAX(a, b) max_int(0, 0)     /* your code here */

int main(void)
{
    int i = 5;

    printf("%g\n", (double)MAX(i++, 3));
    printf("%d\n", i);
    printf("%g\n", (double)MAX(2.5, 2.75));
    (void)max_double;
    (void)max_text;
    return 0;
}
```

It should print 5, 6 and 2.75. Then delete the two lines with `(void)`, and add a line that prints the later one of `"Ada"` and `"Grace"` with `%s`.

::: hint
First choose only the name of the function. The call `((a), (b))` stands behind `_Generic`.
:::

::: hint
Which type has `"Ada"` for the choice? And which one would a variable `const char *name` have?
:::

::: solution
```c file=ex2.c flags="-Wshadow -Wconversion"
#include <stdio.h>
#include <string.h>

static int max_int(int a, int b)
{
    return a > b ? a : b;
}

static double max_double(double a, double b)
{
    return a > b ? a : b;
}

/* The one that comes later in the dictionary. */
static const char *max_text(const char *a, const char *b)
{
    return strcmp(a, b) > 0 ? a : b;
}

#define MAX(a, b) _Generic((a), \
    int: max_int,               \
    double: max_double,         \
    char *: max_text,           \
    const char *: max_text)((a), (b))

int main(void)
{
    int i = 5;

    printf("%g\n", (double)MAX(i++, 3));
    printf("%d\n", i);
    printf("%g\n", (double)MAX(2.5, 2.75));
    printf("%s\n", MAX("Ada", "Grace"));
    return 0;
}
```

```output for=ex2.c
5
6
2.75
Grace
```

`i++` is carried out exactly once, although `a` stands in the macro twice: `_Generic` does not calculate its first part. One weakness remains: `MAX(1, 2.5)` chooses `max_int`, and cuts off the 2.5. `_Generic((a) + (b), ...)` would be better for numbers, but this does not work with texts.
:::
:::

::: exercise 3 The wrong line
This log macro should write each value with its kind: `int` for all whole numbers, `real`, `letter`, or `flag` with `yes` or `no` for a `bool`. But three of the five lines are wrong. Repair the macro and the functions, and add a function if you need one. `main` must stay as it is. Save the program as `ex3.c`.

```c file=ex3-starter.c starter quiet
#include <stdbool.h>
#include <stdio.h>

static void log_int(int x) { printf("int %d\n", x); }
static void log_real(double x) { printf("real %.1f\n", x); }
static void log_letter(char x) { printf("letter %c\n", x); }

#define LOG(x) _Generic((x), \
    double: log_real,        \
    char: log_letter,        \
    default: log_int)(x)

int main(void)
{
    char grade = 'b';
    bool ready = true;
    float level = 0.5f;
    long distance = 5000000000;

    LOG(7);
    LOG(grade);
    LOG(ready);
    LOG(level);
    LOG(distance);
    return 0;
}
```

It should print:

```
int 7
letter b
flag yes
real 0.5
int 5000000000
```

::: hint
`default` has swallowed everything that is not in the list. Leave it out, and see what the compiler says.
:::

::: solution
```c file=ex3.c flags="-Wshadow"
#include <stdbool.h>
#include <stdio.h>

static void log_int(long long x) { printf("int %lld\n", x); }
static void log_real(double x) { printf("real %.1f\n", x); }
static void log_letter(char x) { printf("letter %c\n", x); }
static void log_flag(bool x) { printf("flag %s\n", x ? "yes" : "no"); }

#define LOG(x) _Generic((x), \
    float: log_real,         \
    double: log_real,        \
    char: log_letter,        \
    bool: log_flag,          \
    int: log_int,            \
    long: log_int,           \
    long long: log_int)(x)

int main(void)
{
    char grade = 'b';
    bool ready = true;
    float level = 0.5f;
    long distance = 5000000000;

    LOG(7);
    LOG(grade);
    LOG(ready);
    LOG(level);
    LOG(distance);
    return 0;
}
```

```output for=ex3.c
int 7
letter b
flag yes
real 0.5
int 5000000000
```

The `float` was converted into an `int`, and lost everything behind the point. The `long` lost its upper half. A `default` with a function is dangerous, because C then converts without asking. Without `default`, a missing type is an error.
:::
:::

::: exercise 4 From an empty file
A list should contain values of different types. In [Unions](08-05-unions.md), you have built a structure with a label for this. Now, a macro should set the label by itself.

Write `ex4.c` with

- a type `struct value` that contains a whole number (`long long`), a `double` or a text (`const char *`), and a label,
- a macro `VALUE(x)` that turns an `int`, `long`, `long long`, `float`, `double`, `char *` or `const char *` into a `struct value`,
- a function `static void value_print(const struct value *v)`: whole numbers with `%lld`, `double` with `%g`, and texts in quotes.

The program contains this array, and prints all of it on one line:

```c part
const struct value list[] = {VALUE(1), VALUE(2.5), VALUE("three"), VALUE(4000000000)};
```

```
[1, 2.5, "three", 4000000000]
```

::: hint
Three small functions, `value_from_int`, `value_from_real` and `value_from_text`, each return a `struct value`.
:::

::: hint
The array lies in `main`, so its elements may be calculated by functions. It would not work outside of functions.
:::

::: solution
```c file=ex4.c flags="-Wshadow -Wconversion"
#include <stdio.h>

enum value_kind { VALUE_INT, VALUE_REAL, VALUE_TEXT };

struct value {
    enum value_kind kind;
    union {
        long long number;
        double real;
        const char *text;
    };
};

static struct value value_from_int(long long x)
{
    return (struct value){.kind = VALUE_INT, .number = x};
}

static struct value value_from_real(double x)
{
    return (struct value){.kind = VALUE_REAL, .real = x};
}

static struct value value_from_text(const char *x)
{
    return (struct value){.kind = VALUE_TEXT, .text = x};
}

#define VALUE(x) _Generic((x),     \
    int: value_from_int,           \
    long: value_from_int,          \
    long long: value_from_int,     \
    float: value_from_real,        \
    double: value_from_real,       \
    char *: value_from_text,       \
    const char *: value_from_text)(x)

static void value_print(const struct value *v)
{
    switch (v->kind) {
    case VALUE_INT:
        printf("%lld", v->number);
        break;
    case VALUE_REAL:
        printf("%g", v->real);
        break;
    case VALUE_TEXT:
        printf("\"%s\"", v->text);
        break;
    }
}

int main(void)
{
    const struct value list[] = {VALUE(1), VALUE(2.5), VALUE("three"), VALUE(4000000000)};
    size_t count = sizeof list / sizeof list[0];

    printf("[");
    for (size_t i = 0; i < count; i++) {
        printf("%s", i == 0 ? "" : ", ");
        value_print(&list[i]);
    }
    printf("]\n");
    return 0;
}
```

```output for=ex4.c
[1, 2.5, "three", 4000000000]
```

The label and the content can no longer contradict each other, because nobody sets them by hand. This is how programs for formats such as JSON often look on the inside.
:::
:::

::: challenge 5 The judge of types
Write `ex5.c`. It reads two lines from the standard input. Each one describes a type in words, from the outside to the inside:

| Description | in C |
|---|---|
| `int`, `unsigned`, `long`, `char` | the type itself |
| `signed` | `signed int`, so the same as `int` |
| `const T` | a T that nobody may change |
| `pointer to T` | |
| `array 5 of T` | an array with 5 elements |
| `array ? of T` | an array whose size is open |

T is again such a description. The program prints `not compatible`, or `compatible: ` and the composite type, in the same language, and with `int` in place of `signed`. For

```
array ? of pointer to signed
array 3 of pointer to int
```

it prints

```
compatible: array 3 of pointer to int
```

- Each line has at most 30 words and 199 characters, and is well formed. Between two words, there is exactly one space.
- The sizes of arrays are written without leading zeros.

::: hint
In C, one would need recursion for such types. In our language of descriptions, there is a trick: because everything is described from the outside to the inside, you can go through both lines *word by word*, at the same time.
:::

::: hint
When may two words be different, and it still fits? There are only two cases: `?` against a number, and `signed` against `int`.
:::

::: solution
```c file=ex5.c flags="-Wshadow -Wconversion" input="array ? of pointer to signed\narray 3 of pointer to int\n"
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

enum { LINE = 200, MAX_WORDS = 30 };

/* Cuts the line into words, in place. Returns how many there are. */
static int split(char *line, const char *words[MAX_WORDS])
{
    int count = 0;

    for (char *w = strtok(line, " \n"); w != NULL && count < MAX_WORDS;
         w = strtok(NULL, " \n")) {
        words[count] = strcmp(w, "signed") == 0 ? "int" : w;
        count++;
    }
    return count;
}

/* The word for the composite type, or NULL if the two do not fit. */
static const char *join(const char *a, const char *b, bool is_size)
{
    if (strcmp(a, b) == 0) {
        return a;
    }
    if (is_size && strcmp(a, "?") == 0) {
        return b;
    }
    if (is_size && strcmp(b, "?") == 0) {
        return a;
    }
    return NULL;
}

int main(void)
{
    char line1[LINE] = "";
    char line2[LINE] = "";
    const char *a[MAX_WORDS] = {NULL};
    const char *b[MAX_WORDS] = {NULL};

    if (fgets(line1, sizeof line1, stdin) == NULL
        || fgets(line2, sizeof line2, stdin) == NULL) {
        return 1;
    }

    int count = split(line1, a);
    bool compatible = split(line2, b) == count;

    for (int i = 0; compatible && i < count; i++) {
        bool is_size = i > 0 && strcmp(a[i - 1], "array") == 0;

        a[i] = join(a[i], b[i], is_size);
        compatible = a[i] != NULL;
    }
    if (!compatible) {
        printf("not compatible\n");
        return 0;
    }
    printf("compatible:");
    for (int i = 0; i < count; i++) {
        printf(" %s", a[i]);
    }
    printf("\n");
    return 0;
}
```

```output for=ex5.c
array ? of pointer to signed
array 3 of pointer to int
compatible: array 3 of pointer to int
```

```output for=ex5.c input="pointer to const int\npointer to int\n"
pointer to const int
pointer to int
not compatible
```

```output for=ex5.c input="array 3 of int\narray 4 of int\n"
array 3 of int
array 4 of int
not compatible
```

```output for=ex5.c input="pointer to array ? of array 4 of long\npointer to array 2 of array 4 of long\n"
pointer to array ? of array 4 of long
pointer to array 2 of array 4 of long
compatible: pointer to array 2 of array 4 of long
```

The compiler does the same with its own description of types: it goes through both at the same time, from the outside to the inside. (Real C has functions as well, and there, the description branches out: one branch for each parameter. Then one does need recursion.)
:::
:::

## Quiz [Core]

```quiz
Q: Why does the linker say nothing if `total` is an `int` in one file, and a `long` in the other?
- [ ] Because both are whole numbers :: It would not say anything about a `double` either.
- [x] Because object files contain names, but no types :: Yes. Only `-flto` changes this.
- [ ] Because `long` is large enough :: This is just what makes the program read too much.
why: The compiler checks types, file by file. The linker only joins names.

Q: What protects best against different opinions between two files?
- [x] The module includes its own header :: Yes. Then the compiler sees the declaration and the definition together.
- [ ] A comment beside the variable :: Nobody reads it at the right moment.
- [ ] `extern` in both files :: Then there is no definition at all.
why: One sheet for everybody.

Q: What is the type of `'a'` in C?
- [ ] `char` :: This is so in C++.
- [x] `int` :: Yes. `sizeof 'a'` is 4 on your PC.
- [ ] `unsigned char` :: No character constant without a prefix has this type.
why: `_Generic('a', char: 1, default: 0)` gives 0.

Q: `_Generic((x), int: f(x), char *: g(x))` with `x = 5` is not translated, if `g` expects a `char *`. Why not?
- [ ] `_Generic` must have a `default` :: Only if no other entry fits.
- [x] The entries that are not chosen must be correct C as well :: Yes, and `g(5)` is not.
- [ ] `f` must stand at the end :: The order plays no role.
why: Choose only the name, and call it behind the bracket.

Q: Which pair is compatible?
- [ ] `long` and `long long`, if both have 64 bits :: They are two different types.
- [ ] `char` and `signed char`, if `char` has a sign :: They are different all the same.
- [x] `int[]` and `int[8]` :: Yes. The first one only leaves the size open.
why: Compatible means "the same type", and not "the same size".
```

## Summary [Core]

::: summary
- All declarations of the same thing must have compatible types. Between two files, neither compiler nor linker checks it, unless you use `-flto`.
- So: one header, and the module includes it itself. Never declare foreign functions by hand.
- Compatible means "the same type, perhaps with open parts". The same size is not enough.
- Two compatible declarations are joined to the composite type: `int[]` and `int[5]` become `int[5]`.
- `_Generic` chooses by the type, while translating. It converts nothing, and calculates nothing.
- All entries must be correct C. So choose functions, and call them behind it.

| To do this | Write this |
|---|---|
| choose by type | `_Generic((x), int: a, double: b, default: c)` |
| choose a function | `_Generic((x), int: f, double: g)(x)` |
| for texts | both entries: `char *:` and `const char *:` |
| forbid unknown types | leave out `default` |
| compare types while linking | `gcc -O2 -flto ...` |
| an array in a header | `extern int table[];` |
:::

From types, back to single bits. You know masks and shifts since Part 4. In the next chapter, you learn the tricks with which one can count bits, find the highest one, and turn a number round, sometimes without a single loop.
