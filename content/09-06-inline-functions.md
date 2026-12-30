# Inline functions

```c file=clamp.c
#include <stdio.h>

static inline int clamp(int x, int low, int high)
{
    return x < low ? low : x > high ? high : x;
}

int main(void)
{
    printf("%d %d %d\n", clamp(-5, 0, 100), clamp(42, 0, 100), clamp(500, 0, 100));
    return 0;
}
```

```output for=clamp.c
0 42 100
```

Everything in this program is familiar, except for one word: `inline`. Ask ten programmers what it means, and nine will say: "It makes the function faster." That is nearly always wrong. The tenth one says: "It allows me to write the function into a header file, so that several files can use it." That is the answer that you need for the next chapter.

::: goals
- Say what a function call costs, and when the compiler avoids it
- Know what `static inline` really means
- Know the trap with `inline` alone
- Decide which functions are suitable for it
:::

## What does a call cost? [Core]

Calling a function is a small detour. The program puts the parameters into registers and jumps to the function. There, it sets up a stack frame, does the work, and clears the frame away. Then it jumps back. You have seen it in [The stack up close](07-05-the-stack-up-close.md). That takes perhaps one or two nanoseconds. For a function that does something substantial, this does not matter. But `clamp` consists of two comparisons. There, the detour takes longer than the work.

So the compiler has a trick: it does not call the function, but **inserts its content at the place of the call**. This is called *inlining*. Look at a function that calls a tiny one:

```c file=add-tax.c part
static int twice(int x)
{
    return x * 2;
}

int twice_plus_one(int x)
{
    return twice(x) + 1;
}
```

```console
$ gcc -std=c17 -O0 -S -masm=intel -fno-asynchronous-unwind-tables -o - add-tax.c | grep -E '^\s+(call|add|lea|ret)'
	add	eax, eax
	ret
	call	twice
	add	eax, 1
	leave
	ret
$ gcc -std=c17 -O2 -S -masm=intel -fno-asynchronous-unwind-tables -o - add-tax.c | grep -E '^\s+(call|add|lea|ret)'
	lea	eax, 1[rdi+rdi]
	ret
```

Without optimisation, there is a `call`. (The first two lines are the function `twice`: `add eax, eax` doubles the number. The rest is `twice_plus_one`. `leave` clears the stack frame away.)

With `-O2`, there is no `call`. The two functions have become one single instruction: `lea` calculates `rdi + rdi + 1` here, and puts the result into `eax`. `rdi` is the register in which `x` arrives, and `eax` the one for the return value. Nobody calls `twice` any more, and so it has been left out completely.

Written by hand in C, the inserted version would look like this:

```c part
int twice_plus_one(int x)
{
    int copy = x;           /* the parameter of twice */
    return copy * 2 + 1;
}
```

The parameter becomes a small variable of its own, which gets the value from the call. So inserting never changes the result.

Look closely: in this example, the word `inline` does *not* appear. The compiler has decided this by itself. With `-O2`, it does so for small functions, and for `static` ones that are called at only one place. And with `-O0`, it does not do it, even if `inline` is written there.

So inside one file, you need not do anything for the speed. Write small functions with good names. With `-O2`, they usually cost nothing.

## What the word is good for [Core]

For inlining, the compiler has to *see* the content of the function. And it only ever sees one translation unit. If `clamp` is in `math.c`, and you call it in `main.c`, then the compiler knows only the prototype. It must produce a call.

If the function is to be inserted everywhere, its *definition* must be in a header file. But you know what happens then: every file that includes it contains the function, and the linker reports "multiple definition".

With `static`, that would be solved: each file gets its private copy. But then, GCC warns in every file that includes the header and does not use the function. You can see this without a header file as well, because `#include` only copies the text into the file:

```c file=unused.c part
static int clamp_plain(int x)
{
    return x < 0 ? 0 : x;
}

static inline int clamp_inline(int x)
{
    return x < 0 ? 0 : x;
}
```

```console continue
$ gcc -std=c17 -Wall -c unused.c
unused.c:1:12: warning: ‘clamp_plain’ defined but not used [-Wunused-function]
    1 | static int clamp_plain(int x)
      |            ^~~~~~~~~~~
```

Only the one without `inline` is reported. So this is what **`static inline`** means in practice:

> You may put this small function into a header file. Each file that uses it has its own copy. If a file does not need it, there is no warning.

Remember the two words as a fixed expression. In this form, there are no traps.

```c file=larger.h
static inline int larger(int a, int b)
{
    return a > b ? a : b;
}
```

```c file=first.c with="second.c"
#include <stdio.h>
#include "larger.h"

int largest_of_three(int a, int b, int c);

int main(void)
{
    printf("%d %d\n", larger(3, 8), largest_of_three(4, 9, 2));
    return 0;
}
```

```c file=second.c part
#include "larger.h"

int largest_of_three(int a, int b, int c)
{
    return larger(larger(a, b), c);
}
```

```output for=first.c
8 9
```

Two files with the same function, and the linker is satisfied.

::: mental-model A recipe in the recipe
In a cookbook, it says: "Make a white sauce (see page 80)." You turn to page 80, read, and turn back. That is a function call. If the sauce is only "melt butter, stir in flour", a good cookbook prints these four words directly in the recipe. Then nobody has to turn pages.

But if one did this with every long recipe, the book would be ten times as thick. Then the next recipe is far away, and one turns more pages than before.

**Where this breaks down:** in a book, a correction would have to be made at every place. In C, you change one line in the header file and compile again, and the compiler inserts the new version everywhere.
:::

```quiz
Q: What is the main reason for writing `static inline`?
- [ ] The function is guaranteed to be inserted :: The compiler decides this for itself.
- [ ] The function needs no memory :: If it is not inserted, it is as large as any other one.
- [x] The function may be in a header file, without errors from the linker and without warnings :: Yes.
why: It is about the *place* where the function stands, and only indirectly about speed.
```

## What is suitable? [Core]

- **Very small functions**, with one to three lines: `clamp`, `larger`, converting units, testing one bit of a number.
- **Functions that are called very often**, or from many files.
- **Functions that will hardly ever change.** If one changes, all files that include the header must be compiled again.

And what is not? Everything that is longer. If a function with fifty lines is inserted at a hundred places, the program becomes large. And large programs are often *slower*, because the machine code no longer fits into the [cache](07-08-virtual-memory-and-cache.md), the small fast memory of the processor.

```flow alt="Is the function needed in several files? If no, write static, without inline. If yes: is it only one to three lines long? If yes, static inline in the header file. If no, a normal function in a .c file with a prototype in the header file."
Is the function needed in more than one file? -no-> `static`, in the `.c` file
Is the function needed in more than one file? -yes-> Has it only one to three lines? -yes-> `static inline`, in the `.h` file
Has it only one to three lines? -no-> A normal function in one `.c` file, with its prototype in the `.h` file
```

In old code, you will often find a macro for such small jobs. A macro only replaces text, and that has its own traps. They come in [Macros](09-10-macros.md). An inline function is a real function, with types that the compiler checks. So prefer it.

::: in-firmware Access without a detour
In firmware, one often wants to set one single bit at a special address that belongs to the hardware, for example to switch on a lamp. As a normal function, with a call, this costs perhaps ten steps of the processor. Inserted, it is only two or three. So the header files of chip manufacturers are full of `static inline` functions such as `GPIO_SetPin(...)`. One reads the code like normal functions, and gets the speed of handwritten assembly. But also here: only with optimisation switched on. With `-O0`, each of them is a real call, and some programs that have to be very fast then miss their deadlines.
:::

## Mistakes everyone makes [Core]

::: mistake inline without static
```c file=alone.c part
inline int twice(int x)
{
    return x * 2;
}

int main(void)
{
    return twice(21);
}
```

```console continue
$ gcc -std=c17 -O0 alone.c -o alone
/usr/bin/x86_64-linux-gnu-ld.bfd: /tmp/ccRnIxxm.o: in function `main':
alone.c:(.text+0xe): undefined reference to `twice'
collect2: error: ld returned 1 exit status
$ gcc -std=c17 -O2 alone.c -o alone && ./alone; echo "result $?"
result 42
```

**What you see:** "undefined reference to `twice`", although the function is directly above it! And with `-O2`, everything is fine.

**Why:** `inline` alone says in C: "This is only a template for inserting. The real function is in another file." With `-O2`, the compiler inserts it and needs no real function. With `-O0`, it produces a call, and the linker finds no function `twice` to which it could lead.

**Fixed:** `static inline int twice(int x)`

**How to avoid it:** always write `static inline` in your own programs. (C++ handles this differently, and there, `inline` alone is right.)
:::

::: mistake Believing in inline as a turbo
Somebody writes `inline` in front of every function, and measures: nothing changes.

**Why:** the compiler has been deciding this by itself for a long time. It looks at the size of the function and the number of calls, and takes `inline` at most as a small hint.

**Fixed:** switch on `-O2`. It is as simple as that.

**How to avoid it:** first measure, then think about it. If a call really costs too much time in one single place, GCC has a stronger form: `__attribute__((always_inline)) static inline int twice(int x)`. This is an order and not a hint, and it works even with `-O0`. You will hardly ever need it.
:::

Some shorter ones:

- **A `static` variable in a `static inline` function in a header file.** Each file gets its *own* variable. A counter then counts separately in each file.
- **Long functions in the header file**, "so that everything is together". Every change then costs the translation of all files.
- **Searching for a function in the debugger that has been inserted.** With `-O0`, it is back.

::: wondering
**Can a recursive function be inserted?** Only a few times. The compiler can insert the function into itself once or twice, but not for ever. After that, there is a normal call.

**What about functions from other files, if I do not want to put them into a header?** There is *link-time optimisation*: with `-flto`, the compiler postpones the decision until linking, and then sees everything. This can make large programs faster and smaller.

**Does the address of an inserted function exist?** If you take the address, as for `qsort`, the compiler also produces a real function.
:::

::: tip First normal, then perhaps inline
Write each function in a `.c` file first. Move it into a header file as `static inline` only when there is a reason. The other way round, a header file soon becomes half a program, and nobody knows any more why.
:::

::: bug-story The inline disease
At the end of 2005, a discussion broke out among the developers of the Linux kernel. Somebody had counted: there were more than 22,000 functions with the word `inline`, and they were inserted at about 100,000 places. Many of them were not small at all. Over the years, everybody had written `inline`, because it sounds fast. And at that time, the kernel had redefined the word, so that every `inline` was the strong form `always_inline`. GCC had to obey, however large the function was.

According to one estimate, all this copying made the kernel 20 to 30 percent larger than necessary. And larger means: less of the code fits into the cache at the same time, the processor has to wait for the slow memory more often, and everything can become slower. The word that was meant to make things faster had done the opposite.

The kernel developer Arjan van de Ven then suggested a new section for the coding rules of the kernel, with the heading "The inline disease". It is still in there today. The rule of thumb: do not write `inline` in front of functions with more than three lines. And if a `static` function is called at only one place, the compiler inserts it anyway, without any help.
:::

## The three forms [Deeper]

You can write programs for a whole life with `static inline` alone. But in other people's code, you will meet the other forms. Here are all that C knows:

| Written | The compiler produces |
|---|---|
| `static inline int f(...) { ... }` | insert it, or a private function in this file |
| `inline int f(...) { ... }` | insert it, or a call of a function that is somewhere else |
| `extern inline int f(...) { ... }`, or the second form plus a declaration `extern int f(...);` | insert it, and *also* a real public function |

The second and the third form are used together, in two steps:

1. The header file contains the function with `inline` alone. In every file that includes it, this is only a template for inserting.
2. Exactly one `.c` file includes the header and also has the line `extern int f(int x);`. It says to the compiler: "in this file, make a real function out of the template, visible for all the others".

So there is one real function for all calls that are not inserted, in place of a private copy in each file. This makes the program a little smaller:

```c file=half.h
inline int half(int x)
{
    return x / 2;
}
```

```c file=half.c part
#include "half.h"

extern int half(int x);     /* here, the real function is created */
```

```c file=use-half.c with="half.c"
#include <stdio.h>
#include "half.h"

int main(void)
{
    printf("%d\n", half(10));
    return 0;
}
```

```output for=use-half.c
5
```

It works with and without optimisation. But it is so easy to get wrong that most projects take `static inline`. In old code, you will also see `__inline__`, an older way of writing `inline` in GCC. And before C had this word officially (in C99), GCC gave the second and third form *exactly the opposite* meanings. With `-std=gnu89`, it still does.

## The exact rules [Expert]

- `inline` suggests that calls should be as fast as possible. To what extent this has an effect is implementation-defined.
- If all declarations of a function in a translation unit contain `inline` without `extern`, the definition is an *inline definition*. This is the "template" from above: it does not create a function for the other files. If there is a real function as well, it is unspecified which of the two a call uses. So both must do the same.
- A function with only `inline` may not contain a `static` variable that can be changed (a `const` one is allowed), and may not use anything that is `static` in its file. Otherwise, the template and the real function would work with different variables. (GCC warns about it.)
- `main` must not be `inline` on normal systems.
- The word `_Noreturn` is written in the same place as `inline`, in front of the function: `_Noreturn void stop(void)`. It says that a function never returns, such as `exit`. (The newer standard C23 writes `[[noreturn]]`.)

## Exercises [Core]

Save your answers in `my-work/09-06/`, and check them from there with
`python3 ../../tools/try.py 09-06 1`.

::: exercise 1 Predict, then change
What does this program print? Pretend that you are the compiler, and insert the body of `square_plus` at the place of the call.

```c file=ex1-start.c
#include <stdio.h>

static inline int square_plus(int x, int plus)
{
    x = x * x;
    return x + plus;
}

int main(void)
{
    int x = 3;
    int y = square_plus(x + 1, 2);

    printf("%d %d\n", x, y);
    return 0;
}
```

```output for=ex1-start.c predict
3 18
```

Save it as `ex1.c`, and change only the call, so that the output is `3 11`.

::: hint
Is the `x` in the function the same one as in `main`? Inserting must not change the meaning.
:::

::: hint
11 is 3 × 3 + 2.
:::

::: solution
```c file=ex1.c
#include <stdio.h>

static inline int square_plus(int x, int plus)
{
    x = x * x;
    return x + plus;
}

int main(void)
{
    int x = 3;
    int y = square_plus(x, 2);

    printf("%d %d\n", x, y);
    return 0;
}
```

```output for=ex1.c
3 11
```

An inline function behaves *exactly* like a normal one. Its parameters are copies. That is the great difference from a macro.
:::
:::

::: exercise 2 Complete the bit functions
In firmware, there is a header file like this one in nearly every project. Complete the four functions as `static inline`. Save the program as `ex2.c`.

```c file=ex2-starter.c starter
#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

/* bit is always from 0 to 31 */

static inline uint32_t bit_set(uint32_t value, int bit)
{
    /* your code here */
}

/* also: bit_clear, bit_toggle, and bool bit_test */

int main(void)
{
    uint32_t v = 0;

    v = bit_set(v, 0);
    v = bit_set(v, 31);
    assert(v == 0x80000001u);
    assert(bit_test(v, 31) && !bit_test(v, 30));
    v = bit_clear(v, 0);
    v = bit_clear(v, 5);
    assert(v == 0x80000000u);
    v = bit_toggle(bit_toggle(v, 4), 31);
    assert(v == 0x10u);
    printf("All tests passed.\n");
    return 0;
}
```

::: hint
The four sentences from [Enums and flags](08-04-enums-and-flags.md), with `UINT32_C(1) << bit` in place of the flag. (`UINT32_C(1)` is a 1 with at least 32 bits, from `stdint.h`.)
:::

::: hint
`return value & ~(UINT32_C(1) << bit);`
:::

::: solution
```c file=ex2.c
#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

/* bit is always from 0 to 31 */

static inline uint32_t bit_set(uint32_t value, int bit)
{
    return value | UINT32_C(1) << bit;
}

static inline uint32_t bit_clear(uint32_t value, int bit)
{
    return value & ~(UINT32_C(1) << bit);
}

static inline uint32_t bit_toggle(uint32_t value, int bit)
{
    return value ^ UINT32_C(1) << bit;
}

static inline bool bit_test(uint32_t value, int bit)
{
    return (value >> bit & 1u) != 0;
}

int main(void)
{
    uint32_t v = 0;

    v = bit_set(v, 0);
    v = bit_set(v, 31);
    assert(v == 0x80000001u);
    assert(bit_test(v, 31) && !bit_test(v, 30));
    v = bit_clear(v, 0);
    v = bit_clear(v, 5);
    assert(v == 0x80000000u);
    v = bit_toggle(bit_toggle(v, 4), 31);
    assert(v == 0x10u);
    printf("All tests passed.\n");
    return 0;
}
```

```output for=ex2.c
All tests passed.
```
:::
:::

::: exercise 3 Repair the ticket machine
Make a folder `ex3` with three files: `main.c` (from `ex3-starter.c`), `office.c` (from `ex3-office-starter.c`) and `ticket.h` (from `ex3-ticket-starter.h`). Every call of `next_ticket` should give the next number, no matter from which file. The program should print `1 2 3 4`. There are two mistakes. The linker reports the first one, if you compile without optimisation. (GCC may also give a warning about `number`. It belongs to the second mistake.) The second one shows only in the output, after you have repaired the first.

```c file=ex3-ticket-starter.h
inline int next_ticket(void)
{
    static int number = 0;

    number++;
    return number;
}
```

```c file=ex3-starter.c starter with="ex3-office-starter.c"
#include <stdio.h>
#include "ex3-ticket-starter.h"

int office_ticket(void);

int main(void)
{
    printf("%d ", next_ticket());
    printf("%d ", office_ticket());
    printf("%d ", next_ticket());
    printf("%d\n", office_ticket());
    return 0;
}
```

```c file=ex3-office-starter.c part
#include "ex3-ticket-starter.h"

int office_ticket(void)
{
    return next_ticket();
}
```

(Write `#include "ticket.h"` in your files.)

::: hint
Write `static inline` first. Now it can be linked. What does the program print, and why?
:::

::: hint
How many variables `number` are there now? For a function with a memory, there must be exactly one. So it does not belong into a header file at all. Put it into one of the `.c` files, and leave only its prototype in `ticket.h`.
:::

::: solution
`ticket.h`:

```c file=ex3-ticket.h
int next_ticket(void);
```

`main.c`:

```c file=ex3.c with="ex3-office.c"
#include <stdio.h>
#include "ex3-ticket.h"

int office_ticket(void);

int main(void)
{
    printf("%d ", next_ticket());
    printf("%d ", office_ticket());
    printf("%d ", next_ticket());
    printf("%d\n", office_ticket());
    return 0;
}
```

`office.c`:

```c file=ex3-office.c part
#include "ex3-ticket.h"

int next_ticket(void)
{
    static int number = 0;

    number++;
    return number;
}

int office_ticket(void)
{
    return next_ticket();
}
```

```output for=ex3.c
1 2 3 4
```

With `static inline`, the output is `1 1 2 2`: two files, two counters. It would be better still to put `next_ticket` into a file `ticket.c` of its own.
:::
:::

::: exercise 4 From an empty file
Many small chips cannot calculate with `double` quickly. There, one takes *fixed-point numbers*: an `int32_t` that counts in units of 1/256. So 1.0 is stored as 256, and 2.5 as 640, because 2.5 × 256 = 640.

Write a program `ex4.c` with a type `typedef struct { int32_t raw; } Fixed;` and these small functions as `static inline`:

- `Fixed fixed_from_int(int n)`
- `Fixed fixed_from_ratio(int a, int b)`, the value a / b, so 5 and 2 give 2.5; multiply first and divide afterwards
- `Fixed fixed_add(Fixed a, Fixed b)`
- `Fixed fixed_mul(Fixed a, Fixed b)`; calculate with `int64_t` in between
- `double fixed_to_double(Fixed f)`, only for printing

Calculate 2.5 × 4 + 1/3, and print the result with four digits, and its raw value:

```
10.3320 (2645)
```

::: hint
2.5 × 4 is stored as 640 and 1024. Their product is 655360, but 10 should be stored as 2560. That is 256 times too much, because each of the two numbers brought its own 256 along. So divide by 256 once.
:::

::: hint
Why is it 10.3320 and not 10.3333? 1/3 becomes 85/256, because 85.33 is cut off.
:::

::: solution
```c file=ex4.c
#include <assert.h>
#include <stdint.h>
#include <stdio.h>

enum { FIXED_ONE = 256 };

typedef struct {
    int32_t raw;                /* the value times 256 */
} Fixed;

static inline Fixed fixed_from_int(int n)
{
    return (Fixed){n * FIXED_ONE};
}

static inline Fixed fixed_from_ratio(int a, int b)
{
    return (Fixed){a * FIXED_ONE / b};
}

static inline Fixed fixed_add(Fixed a, Fixed b)
{
    return (Fixed){a.raw + b.raw};
}

static inline Fixed fixed_mul(Fixed a, Fixed b)
{
    return (Fixed){(int32_t)((int64_t)a.raw * b.raw / FIXED_ONE)};
}

static inline double fixed_to_double(Fixed f)
{
    return (double)f.raw / FIXED_ONE;
}

int main(void)
{
    Fixed product = fixed_mul(fixed_from_ratio(5, 2), fixed_from_int(4));
    Fixed result = fixed_add(product, fixed_from_ratio(1, 3));

    assert(product.raw == 10 * FIXED_ONE);
    printf("%.4f (%d)\n", fixed_to_double(result), (int)result.raw);
    return 0;
}
```

```output for=ex4.c
10.3320 (2645)
```

The structure prevents you from adding a `Fixed` and an `int` by accident. And because all the functions are inserted, it costs nothing at all.
:::
:::

::: challenge 5 The inserter
Write a program that does the inserting for you, as text. The input first contains definitions with one parameter (a single small letter), and then lines with expressions:

```
twice(x) = x * 2
inc(n) = n + 1
twice(5) + 1
twice(inc(4))
```

The program reads until the end of the input. Every call is replaced with the body in round brackets, and in it, the parameter with the argument, also in round brackets:

```
((5) * 2) + 1
((((4) + 1)) * 2)
```

Check the second line by hand first. `inc(4)` becomes `((4) + 1)`. This is the argument of `twice`, and so it gets round brackets around it once more.

A line is a definition if it contains an `=`. Names consist of small letters. The bodies contain no calls, and no words in which the letter of the parameter appears. The arguments may contain calls and round brackets themselves. Unknown functions stay as they are, but their arguments are treated. At most 20 definitions, lines of at most 200 characters, and no function calls itself.

::: hint
A recursive function that goes through a text and prints: if it finds a name with a bracket behind it, look for the matching closing bracket (count!), and cut out the argument.
:::

::: hint
Printing directly is difficult, because the argument first has to be treated and then appears perhaps twice. Write the result into a buffer: `void expand(const char *text, char *out, size_t size)`. Then the treated argument is a text that you can insert several times.
:::

::: solution
```c file=ex5.c input="twice(x) = x * 2\ninc(n) = n + 1\ntwice(5) + 1\ntwice(inc(4))\n"
#include <ctype.h>
#include <stdio.h>
#include <string.h>

enum { FUNCTIONS = 20, NAME = 32, LINE = 202, RESULT = 4000 };

struct function {
    char name[NAME];
    char parameter;
    char body[LINE];
};

static struct function functions[FUNCTIONS];
static int function_count;

static void append(char *out, size_t size, const char *text, size_t length)
{
    size_t used = strlen(out);

    snprintf(out + used, size - used, "%.*s", (int)length, text);
}

static const struct function *find(const char *name, size_t length)
{
    for (int i = 0; i < function_count; i++) {
        if (strlen(functions[i].name) == length
            && strncmp(functions[i].name, name, length) == 0) {
            return &functions[i];
        }
    }
    return NULL;
}

/* text begins with '('. Hands back the number of characters up to the matching ')'. */
static size_t bracket_length(const char *text)
{
    int depth = 0;
    size_t i = 0;

    for (; text[i] != '\0'; i++) {
        if (text[i] == '(') {
            depth++;
        } else if (text[i] == ')') {
            depth--;
            if (depth == 0) {
                return i;
            }
        }
    }
    return i;
}

/* Puts the body into out, with (argument) in place of the parameter. */
static void insert_body(const struct function *f, const char *argument, char *out, size_t size)
{
    append(out, size, "(", 1);
    for (const char *p = f->body; *p != '\0'; p++) {
        if (*p == f->parameter) {
            append(out, size, "(", 1);
            append(out, size, argument, strlen(argument));
            append(out, size, ")", 1);
        } else {
            append(out, size, p, 1);
        }
    }
    append(out, size, ")", 1);
}

/* Appends the text to out, with all known functions inserted. */
static void expand(const char *text, char *out, size_t size)
{
    while (*text != '\0') {
        size_t length = 0;

        while (isalpha((unsigned char)text[length])) {
            length++;
        }
        if (length == 0) {
            append(out, size, text, 1);
            text++;
            continue;
        }
        if (text[length] != '(') {
            append(out, size, text, length);
            text += length;
            continue;
        }

        const struct function *f = find(text, length);
        const char *open = text + length;
        size_t inside = bracket_length(open);
        char argument[LINE] = "";
        char treated[RESULT] = "";

        append(argument, sizeof argument, open + 1, inside > 0 ? inside - 1 : 0);
        expand(argument, treated, sizeof treated);
        if (f != NULL) {
            insert_body(f, treated, out, size);
        } else {
            append(out, size, text, length + 1);
            append(out, size, treated, strlen(treated));
            append(out, size, ")", 1);
        }
        text = open + inside;
        if (*text == ')') {
            text++;
        }
    }
}

static void define(const char *line)
{
    struct function *f = &functions[function_count];

    if (function_count < FUNCTIONS
        && sscanf(line, "%31[a-z](%c) = %201[^\n]", f->name, &f->parameter, f->body) == 3) {
        function_count++;
    }
}

int main(void)
{
    char line[LINE] = "";

    while (fgets(line, sizeof line, stdin) != NULL) {
        line[strcspn(line, "\n")] = '\0';
        if (strchr(line, '=') != NULL) {
            define(line);
        } else {
            static char result[RESULT];

            result[0] = '\0';
            expand(line, result, sizeof result);
            printf("%s\n", result);
        }
    }
    return 0;
}
```

```output for=ex5.c
twice(x) = x * 2
inc(n) = n + 1
twice(5) + 1
((5) * 2) + 1
twice(inc(4))
((((4) + 1)) * 2)
```

```output for=ex5.c input="sq(a) = a * a\nsq(1 + 2)\nprint(sq(sq(3)), y)\n"
sq(a) = a * a
sq(1 + 2)
((1 + 2) * (1 + 2))
print(sq(sq(3)), y)
print(((((3) * (3))) * (((3) * (3)))), y)
```

In the second example, you see a danger: the argument appears twice, and so would be calculated twice. A real compiler first stores it in a variable. That is exactly the difference between an inline function and a macro.
:::
:::

## Quiz [Core]

```quiz
Q: What happens with `static inline` functions with `-O0`?
- [x] They are called normally, and every file has its own copy :: Yes. It works, it is only slower.
- [ ] They are inserted :: Without optimisation, GCC does not insert anything.
- [ ] The linker reports an error :: This happens with `inline` *without* `static`.
why: The meaning is the same with every option. Only the speed changes.

Q: A function with 40 lines is needed in ten files. Where does it belong?
- [x] Into a `.c` file, with its prototype in a header file :: Yes. The call costs nothing worth mentioning compared with its work.
- [ ] As `static inline` into the header file :: Then there would be up to ten copies, and every change would cost ten translations.
- [ ] As `static` into each of the ten files :: Ten copies that will soon differ from each other.
why: Inline is for tiny functions.

Q: What does `inline` without `static` or `extern` mean in C?
- [ ] The same as `static inline` :: Unfortunately not.
- [x] "This is a template for inserting, and the real function is somewhere else" :: Yes. If it is not there, linking can fail.
- [ ] It is an error :: It is allowed, but hardly anybody means it.
why: That is why it works with `-O2` and not with `-O0`.

Q: Who decides whether a function is inserted?
- [ ] The word `inline` :: It is only a hint.
- [ ] The linker :: Only with `-flto`, and then it is the compiler again.
- [x] The compiler, by size, number of calls and options :: Yes.
why: Write clearly, switch on `-O2`, and let it do its job.
```

## Summary [Core]

::: summary
- Inlining means that the compiler puts the content of a function at the place of the call.
- With `-O2`, it decides this by itself. The word `inline` hardly has any influence on it.
- `static inline` is for tiny functions in header files: a copy for each file, and no trouble with the linker.
- `inline` alone needs a real function somewhere else. Avoid it.
- Do not put functions with a `static` variable into a header file: each file would get its own variable.
- Long functions belong into a `.c` file.

| Place and use | Write this |
|---|---|
| only in one file | `static int helper(int x)` |
| tiny, in a header file | `static inline int clamp(int x)` |
| normal, for all files | prototype in `.h`, function in `.c` |
| for speed | `-O2` |
:::

Several times now, a header file has appeared here, as if it were a matter of course. It is time to do this properly: what belongs in it, what does not, how does the compiler find it, and what happens if it is included twice?
