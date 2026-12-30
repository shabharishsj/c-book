# Restrict and inline rules

Here are two functions that multiply each number of an array by a factor. They differ in only two words:

```c file=scale.c part
void scale_plain(float *values, const float *factor, int n)
{
    for (int i = 0; i < n; i++) {
        values[i] *= *factor;
    }
}

void scale_promise(float *restrict values, const float *restrict factor, int n)
{
    for (int i = 0; i < n; i++) {
        values[i] *= *factor;
    }
}
```

Look at the multiplications in the machine code of both:

```console
$ gcc -std=c17 -O2 -S -masm=intel -o - scale.c | grep -E '^scale|mul'
scale_plain:
	mulss	xmm0, DWORD PTR [rsi]
scale_promise:
	mulps	xmm0, xmm1
	mulss	xmm0, xmm2
```

`mulss` multiplies one number. `mulps` multiplies *four* at the same time. So the second function needs only about a quarter of the rounds. (The `mulss` after it is for the rest, if `n` is not a multiple of 4.)

Why does the compiler not do that in the first function? Because of a possibility that you have perhaps never thought of. In this chapter, you see which one this is, and what exactly you promise with `restrict`. The second part is about another small word whose rules hardly anybody knows exactly: `inline`.

::: goals
- Say what the compiler has to fear without `restrict`
- Give the promise only where it is true, and say what happens otherwise
- Read and write `inline`, `static inline` and `extern` correctly in several files
- Recognise the two typical messages of the linker about `inline`
:::

## What the compiler has to fear [Core]

What if somebody calls the first function like this?

```c file=alias.c
#include <stdio.h>

static void scale_plain(float *values, const float *factor, int n)
{
    for (int i = 0; i < n; i++) {
        values[i] *= *factor;
    }
}

int main(void)
{
    float v[4] = {2, 3, 4, 5};

    scale_plain(v, &v[0], 4);           /* the factor lies in the array */
    printf("%g %g %g %g\n", (double)v[0], (double)v[1], (double)v[2], (double)v[3]);
    return 0;
}
```

```output for=alias.c
4 12 16 20
```

`factor` points to `v[0]`. In the first round, `v[0]` becomes 4, and with it, the *factor* has changed. From the second round on, everything is multiplied by 4. This is legal C, and the result is exactly defined. So the compiler has to reckon with it: after each write to `values[i]`, it must load `*factor` again. It cannot simply take four elements at once. (With `-O3`, GCC sometimes makes two versions of a loop, and checks at the start whether the areas overlap. But this costs time and memory as well.)

[Strict aliasing](13-04-strict-aliasing.md) does not help here, because both pointers have the same type, `float`.

With **`restrict`**, you tell the compiler: "This will not happen." In full, the promise is:

> As long as this function runs: if something in memory is *changed*, and I use it through this pointer, then nobody uses it in any other way. (Pointers that were calculated from this one, such as `values + 1`, count as this one.)

::: mental-model Two cooks in one kitchen
Two cooks work in one kitchen. If they share a bowl, they have to be careful. Before each step, each one looks into the bowl: has the other one taken something out, or put something in?

If you promise them "each of you has a bowl of your own", they work much faster. They take several things at once, and never look at the other one.

If your promise was wrong, there is chaos. Nobody checks it, and nobody warns.

**Where this breaks down:** cooks would notice the common bowl after some time. Compiled code never does.
:::

The word stands after the `*`, because it is a property of the *pointer*, and not of the data: `float *restrict values`.

### When is it allowed to be the same place?

If *nothing is changed*, everything is allowed. This is a detail that many people do not know:

```c file=add.c flags="-Wshadow -Wconversion"
#include <stdio.h>

static void add(int *restrict out, const int *restrict a, const int *restrict b, int n)
{
    for (int i = 0; i < n; i++) {
        out[i] = a[i] + b[i];
    }
}

int main(void)
{
    int numbers[3] = {1, 2, 3};
    int doubled[3] = {0};

    add(doubled, numbers, numbers, 3);  /* allowed: numbers is only read */
    printf("%d %d %d\n", doubled[0], doubled[1], doubled[2]);
    return 0;
}
```

```output for=add.c
2 4 6
```

`a` and `b` lead to the same array, but nobody writes there. Forbidden would be `add(numbers, numbers, doubled, 3)`, because `out` changes what is reached through `a`.

Two *different* parts of the same array are allowed as well: `add(v, v + 3, v + 6, 3)`. It is about the elements that are really used, and not about the array to which they belong.

### What happens if the promise is broken?

It is undefined behaviour. In a small example, it looks like this:

```c file=broken.c part
int set_both(int *restrict a, int *restrict b)
{
    *a = 1;
    *b = 2;
    return *a;
}
```

```c file=broken-main.c part
#include <stdio.h>

int set_both(int *restrict a, int *restrict b);

int main(void)
{
    int x = 0;

    printf("%d\n", set_both(&x, &x));
    return 0;
}
```

```console
$ gcc -std=c17 -O0 broken-main.c broken.c -o broken && ./broken
2
$ gcc -std=c17 -O2 broken-main.c broken.c -o broken && ./broken
1
$ gcc -std=c17 -Wall -c broken-main.c 2>&1 | grep warning
broken-main.c:9:29: warning: passing argument 1 to ‘restrict’-qualified parameter aliases with argument 2 [-Wrestrict]
```

GCC warns here, because it sees at the call that the same address is handed over twice (`-Wrestrict`, contained in `-Wall`). If you write `int *p = &x;` and `int *q = &x;` before it, and then call `set_both(p, q)`, it often sees nothing. The sanitizers do not check the promise either.

::: tip Three questions before you write restrict
1. Do I *write* through one of the pointers? If not, it is of no use.
2. Is there a loop that runs so often that the time matters? If not, leave it out.
3. Does everybody who calls the function know about the promise? Write it into the comment: "`out` must not overlap with `a` or `b`".

And measure before and after. Often, there is no difference at all.
:::

### Without the word

If a pointer leads to only *one* value, as `factor` does, you do not need `restrict`. Copy the value into a local variable:

```c part
const float f = *factor;            /* load once: nobody can change f */

for (int i = 0; i < n; i++) {
    values[i] *= f;
}
```

Now the loop does not depend on `factor` any more, and GCC takes four at a time. This version is right even if `factor` lies in the array. Only the result is a different one in that case: everything is multiplied by the *old* factor. That is probably what everybody expected. (For two whole arrays, there is no such simple way.)

```quiz
Q: `void copy(int *restrict to, const int *restrict from, int n)`. Which call breaks the promise?
- [ ] `copy(a, b, 5)` with two different arrays :: This is the normal case.
- [ ] `copy(a, a + 5, 5)` with `int a[10]` :: The parts lie side by side. No element is used twice.
- [x] `copy(a, a + 2, 5)` with `int a[10]` :: Yes. `a[2]`, `a[3]` and `a[4]` are written through `to`, and read through `from`.
why: It is about the elements that are really touched, and whether one of them is changed.
```

::: bug-story A promise that nobody had tested
The language Rust has a strict rule: if there is a changeable reference to something, there is no other one at the same time. The compiler of Rust checks that. So it knows, at nearly every function, exactly what a C programmer promises with `restrict`. And it can hand this promise on to LLVM, the optimiser that it shares with the C compiler Clang. There, the promise is called `noalias`.

This was to make programs faster at thousands of places, for nothing. But in 2018, the compiler of Rust had to stop handing on the promise: some correct Rust programs calculated wrongly. The developers searched, and made the example smaller and smaller, until it was a few lines long. In the end, somebody wrote it in C, with `restrict`, and with an `assert` that the two addresses are different. So the promise was kept. The result: Clang gave a wrong answer with full optimisation. And GCC as well, a *different* wrong one. Two of the best compilers in the world, each with its own mistake, and in C, nobody had ever noticed it.

How is that possible? In C, `restrict` is written by hand, and so it is rare. Rust used it nearly everywhere, and was, without wanting to, the first thorough test. It took until March 2021, with a repaired LLVM, for the promise to be handed on again.

What is hardly used is hardly tested. This holds for compilers, too.
:::

## inline: who has the real function? [Core]

In [Inline functions](09-06-inline-functions.md), you have learned the form that is always right: `static inline` in a header. In other people's code, you find other forms, and with them two strange messages of the linker. To understand them, one needs a single question: **in which object file is the real function, the one that can be called from outside?**

| In the file stands | Real function in the object file? |
|---|---|
| `int f(int x) { ... }` | yes, public |
| `static inline int f(int x) { ... }` | at most a private one, only for this file |
| `inline int f(int x) { ... }` | **no**. The text is only a *template* for inserting |
| both in the same file: `inline int f(int x) { ... }` and `extern int f(int x);` | yes, public |

The third line is the surprise. An `inline` alone says to the compiler: "You may insert this text here. If you do not want to, call the real function. It is somewhere else." If it is nowhere, this happens:

```c file=alone.c part
#include <stdio.h>

inline int twice(int x)
{
    return 2 * x;
}

int main(void)
{
    printf("%d\n", twice(21));
    return 0;
}
```

```console
$ gcc -std=c17 -O2 alone.c -o alone && ./alone
42
$ gcc -std=c17 -O0 alone.c -o alone 2>&1 | grep undefined
alone.c:(.text+0xe): undefined reference to `twice'
```

With `-O2`, the function is inserted, and everything works. With `-O0`, GCC does not insert it, and calls the real one, which does not exist. So: **"undefined reference" although the function stands in the same file** nearly always means an `inline` without `static`.

The opposite mistake is a function *without* `inline` in a header that two files include. Then there are two real ones, one in each object file. (An include guard does not help against this. It works only inside of one file.)

```c file=square.h
int square(int x)               /* wrong in a header */
{
    return x * x;
}
```

```console
$ echo '#include "square.h"' > one.c
$ (echo '#include "square.h"'; echo 'int main(void) { return square(2); }') > two.c
$ gcc -std=c17 one.c two.c -o both 2>&1 | grep -o 'multiple definition of .square.'
multiple definition of `square'
```

::: tip Two messages, one table
- `undefined reference to 'f'`: there is *no* real function. Is there an `inline` without `static`?
- `multiple definition of 'f'`: there are *several*. Does a function without `static` stand in a header?

In both cases, `static inline` is the simplest repair.
:::

```flow alt="Is the function small, one to three lines? No: put it into a .c file, without inline. Yes: is it used in only one file? Yes: static in this file, the compiler decides. No: static inline in the header."
Is the function small, about one to three lines? -no-> Into a `.c` file, quite normally [good]
Is the function small, about one to three lines? -yes-> Do several files use it?
Do several files use it? -no-> `static` in this one file. The compiler inserts it by itself. [good]
Do several files use it? -yes-> `static inline` in the header [good]
```

### One real function for all

`static inline` has a small disadvantage: each file in which the function is not inserted gets a private copy of its own. If the function is a bit larger, and nevertheless should be inserted where it is worth it, one uses the last line of the table. The template stands in the header, and *one* `.c` file makes the real function out of it:

```c file=clamp.h
#ifndef CLAMP_H
#define CLAMP_H

/* A template for all files. The real function is in clamp.c. */
inline int clamp(int x, int low, int high)
{
    return x < low ? low : x > high ? high : x;
}

#endif
```

```c file=clamp.c part
#include "clamp.h"

extern int clamp(int x, int low, int high);     /* here is the real one */
```

```c file=use-clamp.c with="clamp.c"
#include <stdio.h>

#include "clamp.h"

int main(void)
{
    int (*function)(int, int, int) = clamp;     /* for this, one needs a real one */

    printf("%d %d\n", clamp(99, 0, 50), function(-5, 0, 50));
    return 0;
}
```

```output for=use-clamp.c
50 0
```

You can look at it in the object files, with `nm`. `T` means "is defined here, public", and `U` means "is needed, but is not here":

```console
$ gcc -std=c17 -c clamp.c use-clamp.c
$ nm clamp.o | grep clamp
0000000000000000 T clamp
$ nm use-clamp.o | grep clamp
                 U clamp
```

::: in-firmware Where the copies cost
In firmware, `static inline` is used very often, for reading and writing registers. These functions consist of one or two instructions. Inserted, they are *smaller* than a call, so copies are no problem.

With longer functions in headers, it is worth looking into the map file of the linker. If the same name appears there twelve times as a private function, then you pay twelve times. The usual repair is to move the function into a `.c` file, quite normally, without any `inline`.
:::

## Mistakes everyone makes [Core]

::: mistake restrict, because it is faster
```c file=smooth.c part
/* Each value becomes the average of itself and the next one. */
void smooth(int *restrict out, const int *restrict in, int n)
{
    for (int i = 0; i + 1 < n; i++) {
        out[i] = (in[i] + in[i + 1]) / 2;
    }
}
```

One year later, somebody writes `smooth(values, values, 100);`, because this is so convenient.

**What you see:** nothing. It works, and also with the next three versions of the compiler. Then one version decides to do the loop in another order, and the results are wrong.

**Why:** the promise stands in the head of the function, and the call stands somewhere else. Nobody who writes the call looks there.

**Fixed:** leave out `restrict`, or say it clearly in the comment, and check it with an `assert`. (You write such a check in exercise 2.)

**How to avoid it:** a promise that others have to keep must be easy to see.
:::

::: mistake inline in the header, and a second one in the .c file
```c part
/* limit.h, included by a.c */         inline int limit(void) { return 100; }
/* main.c, which does not include it */ int limit(void) { return 200; }
```

**What you see:** in `a.c`, `limit()` is sometimes 100, and sometimes 200, depending on the level of optimisation.

**Why:** the template and the real function are allowed to exist side by side. At each call, the compiler may choose. So both must do the same. Nobody checks it.

**How to avoid it:** write the body only once, in the header. One `.c` file includes it, and contains the line `extern int limit(void);`.
:::

Some shorter ones:

- **`restrict` at a pointer to constant data only.** If nobody writes, it changes nothing.
- **A `static` variable in a `static inline` function in a header.** Each file has its *own* copy of the variable. A counter in it counts wrongly. Such a function belongs into a `.c` file.
- **`extern inline` in old code.** Today, `extern inline int f(int x) { ... }` creates a real function. Before C99, GCC understood it as a mere template, and `inline` alone created the real one: just the other way round. With `-std=gnu89`, this is still so.
- **Expecting speed from the word `inline`.** Whether something is inserted, the compiler decides. The word mainly changes the rules for the *linker*.

::: wondering
**Why does `sprintf` have a `restrict`?** The format and the arguments must not overlap with the place where the result is written. `sprintf(line, "%s!", line)` is therefore a real trap: the text is read while it is being overwritten.

**Does C++ have `restrict`?** Not in the standard. Nearly all compilers know `__restrict`, or `__restrict__`.

**Should a whole program get `restrict` at each pointer?** No. In most functions, it brings nothing, and each one is a promise that somebody can break.
:::

## Pointers with restrict inside of blocks and structures [Deeper]

`restrict` can also stand at local pointers. Then the promise holds as long as the block runs in which the pointer lives:

```c part
{
    float *restrict left = buffer;
    float *restrict right = buffer + n;

    for (int i = 0; i < n; i++) {
        left[i] += right[i];
    }
}
```

This says: "in this block, `left` and `right` do not meet". After the block, everything is as before. So one can limit the promise to the one loop in which it is needed, and the function keeps a head without traps.

At a member of a structure, `restrict` is allowed as well. But compilers can do little with it, because they seldom know where the structure came from.

## The exact words [Expert]

- The formal definition of `restrict` stands in 6.7.3.1 of the standard. It speaks of pointers that are *based* on P: they have been calculated from P, so they would be different if P were different. During the execution of the block to which P belongs, each object that is modified at all, and is accessed through P, must be accessed only through pointers that are based on P.
- An assignment between two restricted pointers of the *same* block is undefined. It is allowed to initialise a restricted pointer in an inner block with one from the outer block.
- A compiler may ignore `restrict` completely. A program without the word means the same as before, as long as the promise was kept.
- For `inline`, see 6.7.4: if all declarations of a function in a file contain `inline` without `extern`, its definition is an *inline definition*. It provides no external definition, and does not forbid one in another file. Which of the two a call uses is unspecified.
- A function that is `inline` without `static` must not define a changeable `static` variable, and must not use names that are `static` in its file. GCC warns about it.

## Exercises [Core]

Save your answers in `my-work/13-08/`, and check them from there with
`python3 ../../tools/try.py 13-08 1`.

::: exercise 1 Predict, then make it independent
The total is stored in the last element of the same array. What does this program print?

```c file=ex1-start.c
#include <stdio.h>

static void add_all(int *total, const int *numbers, int n)
{
    for (int i = 0; i < n; i++) {
        *total += numbers[i];
    }
}

int main(void)
{
    int a[3] = {1, 2, 3};

    add_all(&a[2], a, 3);
    printf("%d\n", a[2]);
    return 0;
}
```

```output for=ex1-start.c predict
12
```

Change `add_all` so that it reads all numbers *before* it changes anything. No `restrict`. Then it should print 9, which is 3, and 1 + 2 + 3 more. Save it as `ex1.c`.

::: hint
Go through the loop step by step: which value has `a[2]` in the third round?
:::

::: hint
Collect the sum in a local variable.
:::

::: solution
```c file=ex1.c flags="-Wshadow -Wconversion"
#include <stdio.h>

static void add_all(int *total, const int *numbers, int n)
{
    int sum = 0;

    for (int i = 0; i < n; i++) {
        sum += numbers[i];
    }
    *total += sum;
}

int main(void)
{
    int a[3] = {1, 2, 3};

    add_all(&a[2], a, 3);
    printf("%d\n", a[2]);
    return 0;
}
```

```output for=ex1.c
9
```

In the first version, `a[2]` was already 6 in the third round, and was then added to itself. The new one is not only independent of overlapping, but also faster: the compiler can keep `sum` in the processor all the time.
:::
:::

::: exercise 2 Complete the check
Write the check for the promise. `overlap` says whether two areas of memory have at least one byte in common. An area with 0 bytes never overlaps with anything. Compare the addresses as numbers, with `uintptr_t`. Save the program as `ex2.c`.

```c file=ex2-starter.c starter
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

static bool overlap(const void *a, size_t a_size, const void *b, size_t b_size)
{
    /* your code here */
    return false;
}

int main(void)
{
    int v[10] = {0};
    size_t five = 5 * sizeof v[0];

    printf("%d\n", overlap(v, five, v + 5, five));
    printf("%d\n", overlap(v, five, v + 4, five));
    printf("%d\n", overlap(v + 4, five, v, five));
    printf("%d\n", overlap(v, sizeof v, v + 3, sizeof v[0]));
    printf("%d\n", overlap(v, five, v + 2, 0));
    return 0;
}
```

It should print 0, 1, 1, 1 and 0.

::: hint
Two areas do *not* overlap if one of them ends before the other one begins.
:::

::: solution
```c file=ex2.c flags="-Wshadow -Wconversion"
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

static bool overlap(const void *a, size_t a_size, const void *b, size_t b_size)
{
    uintptr_t a_start = (uintptr_t)a;
    uintptr_t b_start = (uintptr_t)b;

    if (a_size == 0 || b_size == 0) {
        return false;
    }
    return a_start < b_start + b_size && b_start < a_start + a_size;
}

int main(void)
{
    int v[10] = {0};
    size_t five = 5 * sizeof v[0];

    printf("%d\n", overlap(v, five, v + 5, five));
    printf("%d\n", overlap(v, five, v + 4, five));
    printf("%d\n", overlap(v + 4, five, v, five));
    printf("%d\n", overlap(v, sizeof v, v + 3, sizeof v[0]));
    printf("%d\n", overlap(v, five, v + 2, 0));
    return 0;
}
```

```output for=ex2.c
0
1
1
1
0
```

Why `uintptr_t`? With `<`, one may only compare pointers into the *same* array. For two unrelated areas, `a < b` is undefined. As numbers, they can be compared. What the numbers mean is implementation-defined, but on all usual systems, it is the address. With this function, you can write `assert(!overlap(out, size, in, size));` at the beginning of `smooth`.
:::
:::

::: exercise 3 Broken promises
Three functions of the library are called here with areas that overlap. Their prototypes contain `restrict`. Find them, repair them, and save the program as `ex3.c`.

```c file=ex3-starter.c starter quiet
#include <stdio.h>
#include <string.h>

int main(void)
{
    char name[40] = "  Ada Lovelace";
    char greeting[60] = "Hello";
    int queue[6] = {1, 2, 3, 4, 5, 6};

    strcpy(name, name + 2);                         /* remove the spaces */
    sprintf(greeting, "%s, %s!", greeting, name);
    memcpy(queue + 1, queue, 5 * sizeof queue[0]);  /* make room in front */
    queue[0] = 0;

    printf("%s\n", greeting);
    for (int i = 0; i < 6; i++) {
        printf("%d ", queue[i]);
    }
    printf("\n");
    return 0;
}
```

It should print `Hello, Ada Lovelace!`, and then `0 1 2 3 4 5 `.

::: hint
`memmove` is made for areas that overlap. How many bytes does the text have, together with its end mark?
:::

::: hint
"Hello" already stands at the beginning of `greeting`. So one only has to write the rest *behind* it.
:::

::: solution
```c file=ex3.c flags="-Wshadow -Wconversion"
#include <stdio.h>
#include <string.h>

int main(void)
{
    char name[40] = "  Ada Lovelace";
    char greeting[60] = "Hello";
    int queue[6] = {1, 2, 3, 4, 5, 6};
    size_t used = strlen(greeting);

    memmove(name, name + 2, strlen(name + 2) + 1);  /* remove the spaces */
    snprintf(greeting + used, sizeof greeting - used, ", %s!", name);
    memmove(queue + 1, queue, 5 * sizeof queue[0]); /* make room in front */
    queue[0] = 0;

    printf("%s\n", greeting);
    for (int i = 0; i < 6; i++) {
        printf("%d ", queue[i]);
    }
    printf("\n");
    return 0;
}
```

```output for=ex3.c
Hello, Ada Lovelace!
0 1 2 3 4 5
```

`strcpy` within the same array "usually works" if one copies towards the front, and `sprintf` with its own target nearly never does.
:::
:::

::: exercise 4 From an empty file
Write a filter for measured values. `ex4.c` reads whole numbers from the standard input until the end (at most 1000). For each one, it calculates the average of itself and its two neighbours, and prints it with one digit behind the point. At the two ends, there is only one neighbour.

```
10 40 10 10
```

gives

```
25.0 20.0 20.0 10.0
```

- For practice, use `restrict`: the function has the head `static void smooth(double *restrict out, const int *restrict in, int n)`.
- Write a comment in front of it that names the promise.
- If there are no numbers, print `nothing to do`.

::: hint
For each position, add up what is there, and count how many there are: `i - 1` only if `i > 0`, and `i + 1` only if `i + 1 < n`.
:::

::: hint
Where must the space be printed so that there is none at the end of the line?
:::

::: solution
```c file=ex4.c flags="-Wshadow -Wconversion" input="10 40 10 10\n"
#include <stdio.h>

enum { MAX = 1000 };

/* Average of each number and its neighbours.
   out and in must not overlap. */
static void smooth(double *restrict out, const int *restrict in, int n)
{
    for (int i = 0; i < n; i++) {
        double sum = in[i];
        int count = 1;

        if (i > 0) {
            sum += in[i - 1];
            count++;
        }
        if (i + 1 < n) {
            sum += in[i + 1];
            count++;
        }
        out[i] = sum / count;
    }
}

int main(void)
{
    static int numbers[MAX];
    static double result[MAX];
    int n = 0;

    while (n < MAX && scanf("%d", &numbers[n]) == 1) {
        n++;
    }
    if (n == 0) {
        printf("nothing to do\n");
        return 0;
    }
    smooth(result, numbers, n);
    for (int i = 0; i < n; i++) {
        printf("%s%.1f", i == 0 ? "" : " ", result[i]);
    }
    printf("\n");
    return 0;
}
```

```output for=ex4.c
10 40 10 10
25.0 20.0 20.0 10.0
```

```output for=ex4.c input="7\n"
7
7.0
```

Here, the two pointers have different types, so the compiler already knows from strict aliasing that they do not meet. For the *reader*, the `restrict` and the comment are useful all the same: this filter must not work in place. The left neighbour would already be changed when it is needed.
:::
:::

::: challenge 5 The judge of the linker
Write `ex5.c`. It gets a description of a program with several files, and says what the linker will find. The input consists of these lines:

| Line | Means |
|---|---|
| `file` | a new file begins |
| `normal f` | there, `int f(void) { ... }` is defined |
| `static f` | `static` or `static inline`, with a body |
| `inline f` | only `inline`, with a body |
| `extern f` | a declaration `extern int f(void);` |
| `call f` | `f` is called, and *not* inserted |

Names have one small letter. For each name for which there is at least one `call`, in the order of the alphabet, print:

- `f: ok`
- `f: undefined`, if a call needs a public function, and there is none
- `f: N definitions`, if there are N public ones, and N is more than 1

A call in a file with `static f` uses this private function. All others need the public one. Names without any `call` are not printed at all. If there are several public functions with the name, this is an error, even if all calls are private.

```
file
inline f
call f
file
normal g
call g
call f
file
static g
call g
inline h
extern h
call h
```

gives

```
f: undefined
g: ok
h: ok
```

There are at most 50 files.

::: hint
When does a file contain a public function `f`? Either `normal f`, or `inline f` *and* `extern f` in the same file. The order of the two does not matter. So one can only decide at the end of the file.
:::

::: hint
For each letter, collect four marks while you are reading a file: normal, static, inline, extern, and also whether it was called. At the end of each file, evaluate them, and delete them.
:::

::: solution
```c file=ex5.c flags="-Wshadow -Wconversion" input="file\ninline f\ncall f\nfile\nnormal g\ncall g\ncall f\nfile\nstatic g\ncall g\ninline h\nextern h\ncall h\n"
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

enum { LETTERS = 26, WORD = 10 };

/* What one file says about one name. */
struct marks {
    bool is_normal;
    bool is_static;
    bool is_inline;
    bool is_extern;
    bool is_called;
};

/* What is known about one name in the whole program. */
struct result {
    bool called;
    bool public_needed;
    int public_count;
};

static void end_of_file(struct marks *marks, struct result *results)
{
    for (int i = 0; i < LETTERS; i++) {
        const struct marks *m = &marks[i];
        struct result *r = &results[i];

        if (m->is_normal || (m->is_inline && m->is_extern)) {
            r->public_count++;
        }
        if (m->is_called) {
            r->called = true;
            r->public_needed = r->public_needed || !m->is_static;
        }
        marks[i] = (struct marks){false};
    }
}

int main(void)
{
    struct marks marks[LETTERS] = {{false}};
    struct result results[LETTERS] = {{false}};
    char what[WORD] = "";

    while (scanf("%9s", what) == 1) {
        char name = 'a';

        if (strcmp(what, "file") == 0) {
            end_of_file(marks, results);
            continue;
        }
        if (scanf(" %c", &name) != 1 || name < 'a' || name > 'z') {
            break;
        }

        struct marks *m = &marks[name - 'a'];

        m->is_normal = m->is_normal || strcmp(what, "normal") == 0;
        m->is_static = m->is_static || strcmp(what, "static") == 0;
        m->is_inline = m->is_inline || strcmp(what, "inline") == 0;
        m->is_extern = m->is_extern || strcmp(what, "extern") == 0;
        m->is_called = m->is_called || strcmp(what, "call") == 0;
    }
    end_of_file(marks, results);
    for (int i = 0; i < LETTERS; i++) {
        const struct result *r = &results[i];

        if (!r->called) {
            continue;
        }
        if (r->public_count > 1) {
            printf("%c: %d definitions\n", 'a' + i, r->public_count);
        } else if (r->public_needed && r->public_count == 0) {
            printf("%c: undefined\n", 'a' + i);
        } else {
            printf("%c: ok\n", 'a' + i);
        }
    }
    return 0;
}
```

```output for=ex5.c
file
inline f
call f
file
normal g
call g
call f
file
static g
call g
inline h
extern h
call h
f: undefined
g: ok
h: ok
```

```output for=ex5.c input="file\nnormal a\ncall a\nfile\nnormal a\nfile\nextern a\ninline a\nstatic b\ncall b\n"
file
normal a
call a
file
normal a
file
extern a
inline a
static b
call b
a: 3 definitions
b: ok
```

This is what a linker does with functions: it collects who defines a name, and who needs it.
:::
:::

## Quiz [Core]

```quiz
Q: Why must the compiler load `*factor` again in each round, if there is no `restrict`?
- [ ] Because `float` is not exact :: This has nothing to do with it.
- [x] Because a write to `values[i]` could have changed it :: Yes. Both have the same type, so they may be the same place.
- [ ] Because `const` forbids keeping it :: `const` only says that nobody writes *through this pointer*.
why: `const` is no promise that the value stays the same.

Q: `void f(const int *restrict a, const int *restrict b)` only reads. May one call `f(x, x)`?
- [x] Yes :: Nothing is changed, so nothing can go wrong.
- [ ] No, both have `restrict` :: The promise only concerns what is changed.
- [ ] Only with `-O0` :: The level of optimisation does not change the rules.
why: Two may read from the same place at any time.

Q: `inline int f(void) { return 1; }` stands in `main.c`, and is called there. The linker says "undefined reference to `f`". Why?
- [ ] `inline` functions must stand in a header :: They may stand anywhere.
- [x] The compiler has not inserted it, and calls a real function that does not exist :: Yes. `static inline` helps.
- [ ] The function has no parameters :: This does not matter.
why: `inline` alone provides only a template.

Q: What does `restrict` do to a program in which the promise is always kept?
- [ ] It changes the results :: Then the promise would not have been kept.
- [x] Nothing, except that it may become faster :: Yes. A compiler may even ignore the word.
- [ ] It makes it safer :: Nobody checks the promise. There is one more thing that can go wrong.
why: It is information for the compiler, and nothing else.

Q: A header contains `static inline int next_number(void) { static int n; return ++n; }`. Two files use it. What happens?
- [ ] Both count together :: For this, there would have to be only one variable.
- [x] Each file has its own `n`, so both begin with 1 :: Yes. `static` makes everything private, also the variable in it.
- [ ] The linker reports two definitions :: Private functions do not disturb each other.
why: Functions with a memory belong into a `.c` file.
```

## Summary [Core]

::: summary
- Without `restrict`, the compiler must reckon with each write changing what other pointers of the same type lead to.
- `restrict` is a promise of the caller: what is changed is reached only through this pointer. Nobody checks it.
- What is only read may be reached in several ways.
- Often, a local copy is just as fast, and safe.
- `inline` alone creates no real function. `static inline` creates private ones, and a declaration with `extern` a public one.
- "undefined reference" means none, and "multiple definition" means several.

| To do this | Write this |
|---|---|
| promise that areas do not overlap | `void f(int *restrict out, const int *restrict in, int n)` |
| do without the promise | `const float f = *factor;` in front of the loop |
| areas that may overlap | `memmove`, and not `memcpy` |
| a small function in a header | `static inline int f(int x) { ... }` |
| one real function for all | header: `inline` with a body, one `.c` file: `extern int f(int x);` |
| who defines what? | `nm file.o`: `T` defined and public, `t` defined and private (`static`), `U` needed |
:::

Up to now, your program has decided for itself what it does next. But the operating system can interrupt it at any time: somebody has pressed Ctrl+C, or a timer has run out. The next chapter is about these messages, the signals, and about how little one may do when one arrives.
