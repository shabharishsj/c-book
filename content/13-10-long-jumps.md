# Long jumps

This program examines a text. If it begins with `!`, something is wrong with it, and `parse` jumps back into `load` with a function that you do not know yet. There, the buffer is freed. Or is it?

```c file=load.c part
#include <setjmp.h>
#include <stdio.h>
#include <stdlib.h>

static jmp_buf place;

static void parse(const char *text)
{
    if (text[0] == '!') {
        longjmp(place, 1);              /* back to setjmp */
    }
}

static int load(const char *text)
{
    char *buffer = NULL;

    if (setjmp(place) != 0) {           /* we land here after the jump */
        printf("error, buffer: %s\n", buffer == NULL ? "none" : "is there");
        free(buffer);
        return 1;
    }
    buffer = malloc(100);
    if (buffer == NULL) {
        return 2;
    }
    parse(text);
    free(buffer);
    return 0;
}

int main(void)
{
    return load("!");
}
```

```console
$ gcc -std=c17 -Wall -Wextra -O0 load.c -o load; ./load
error, buffer: is there
$ gcc -std=c17 -Wall -Wextra -O2 load.c -o load; ./load
error, buffer: none
```

With the optimiser, `buffer` is `NULL` again after the jump, although a piece of memory was stored in it. So `free` has nothing to free, and 100 bytes are lost with each error. `-Wall -Wextra` has said nothing about it. What is missing is one single word at the declaration of `buffer`. You will know it in a few minutes.

`setjmp` and `longjmp` are the sharpest tool of the C library. You will seldom need them. But they are inside of programs that you use every day, and whoever does not know their rules cannot use such libraries safely.

::: goals
- Say what `setjmp` stores, and what `longjmp` does
- Know which variables survive the jump
- Name what is *not* tidied up on the way
- Decide when such a jump is justified, and when a return value is better
:::

## Marking a place, and jumping there [Core]

With `goto`, you can only jump inside of *one* function. `longjmp` leaves several functions at once:

```c file=first.c
#include <setjmp.h>
#include <stdio.h>

static jmp_buf place;

static void inner(void)
{
    printf("inner\n");
    longjmp(place, 42);
}

static void middle(void)
{
    printf("middle\n");
    inner();
    printf("back in middle\n");         /* never printed */
}

static void outer(void)
{
    printf("outer\n");
    middle();
    printf("back in outer\n");          /* never printed */
}

int main(void)
{
    switch (setjmp(place)) {
    case 0:
        printf("place marked\n");
        outer();
        break;
    case 42:
        printf("jumped here\n");
        break;
    default:
        break;
    }
    return 0;
}
```

```output for=first.c
place marked
outer
middle
inner
jumped here
```

Three functions were open. None of them has come to its end. `longjmp` has skipped them.

- **`setjmp(place)`** marks the place. It writes into the variable `place` where the program is at this moment. When the program reaches it in the normal way, it returns 0.
- **`longjmp(place, 42)`** never returns. In its place, `setjmp` returns **a second time**, now with 42.

This is the strangest thing about it: one call, two returns. So a `setjmp` always stands in an `if` or a `switch`, which distinguishes the two cases. The number may not be 0, because 0 already means "just marked". If somebody calls `longjmp(place, 0)`, `setjmp` returns 1.

::: mental-model The bookmark
You put a bookmark into a book at page 20, and read on. On page 87, you notice that you do not understand anything any more. You do not turn back page by page. You open the book at the bookmark.

The bookmark remembers *where* you were. It does not remember what you have written into your notebook in the meantime. That remains as it is: you do not travel back in time.

**Where this breaks down:** if the page with the bookmark has been torn out, a real reader notices. If the function that has called `setjmp` has already ended, `longjmp` jumps all the same, into a stack frame that does not exist any more.
:::

What does a `jmp_buf` contain? The place in the program, the stack pointer, and some registers of the processor. On your PC, this is 200 bytes, but more than half of them are only for a special case with signals. The *content* of the stack is not stored. That is the reason for all rules that follow.

## Which variables survive? [Core]

After the jump, nearly all variables have the value that they had at the moment of `longjmp`. There is one exception, and it was the mistake in our first program:

> A **local** variable of the function that has called `setjmp`, which is **not `volatile`**, and which was **changed** between `setjmp` and `longjmp`, has an indeterminate value afterwards: nobody promises which one.

| Variable | After the jump |
|---|---|
| global or `static` | the present value |
| in memory from `malloc` | the present value |
| local, but not changed since `setjmp` | the present value |
| local, `volatile` | the present value |
| **local, changed, not `volatile`** | **indeterminate** |

Why? The optimiser likes to keep local variables in registers of the processor. `setjmp` has stored some of these registers. `longjmp` brings back the *old* content. So a variable that was living in a register gets its old value back, and one that was living in memory keeps the new one. You cannot see which case it is, and it can change with each version of the compiler. With `volatile`, the variable always lives in memory.

```c file=survive.c part
#include <setjmp.h>
#include <stdio.h>

static jmp_buf place;

int attempt(void (*work)(void))
{
    int plain = 1;
    volatile int safe = 1;

    if (setjmp(place) == 0) {
        plain = 2;
        safe = 2;
        work();
    }
    printf("plain %d, safe %d\n", plain, safe);
    return 0;
}

static void jump(void)
{
    longjmp(place, 1);
}

int main(void)
{
    return attempt(jump);
}
```

```console
$ gcc -std=c17 -O0 survive.c -o survive; ./survive
plain 2, safe 2
$ gcc -std=c17 -O2 survive.c -o survive; ./survive
plain 1, safe 2
```

So in `load.c`, the declaration must be `char *volatile buffer = NULL;`. With a pointer, the `volatile` must stand in the right place, after the `*`. The *pointer* is to survive, and not the characters. (See [Volatile](13-07-volatile.md).)

```quiz
Q: `static int errors;` is counted up between `setjmp` and `longjmp`. Which value does it have after the jump?
- [ ] the one from `setjmp` :: The jump does not turn back time.
- [x] the present one :: Yes. The rule concerns only local variables without `volatile`.
- [ ] indeterminate :: This would be so if `errors` were a local variable that is not `static`.
why: Global and static variables lie in memory, and nobody resets them.
```

::: bug-story A comment against the clever ones
PostgreSQL is one of the most widely used databases in the world, and is written in C. If something goes wrong deep inside, for example a division by 0 in a query, it jumps with `longjmp` to a place where the query can be given up in an orderly way. For this, there are macros with the names `PG_TRY` and `PG_CATCH`.

Above these macros stands a long comment. It says: if a local variable is changed in the part behind `PG_TRY`, and is used in the part behind `PG_CATCH`, it must be declared `volatile`. And as if the author had known what readers think at this point, the comment goes on: this is no mere pedantry. There have been mistakes because compilers have optimised such code away.

It also contains a warning about the warning: the option `-Wclobbered` of GCC, which is meant to find such variables, is "just about entirely useless" for it. You have seen that at the beginning: this option belongs to `-Wextra`, and there was no warning.
:::

## What remains lying around [Core]

`longjmp` skips the ends of all functions in between. Whatever should have happened there does not happen:

- `free` for memory that they have requested
- `fclose` for files that they have opened
- putting back a global state, such as `busy = true;`

```flow alt="main marks the place, and calls read_file. This opens a file and calls parse. parse finds a mistake and jumps to main. The fclose at the end of read_file is never reached: the file stays open."
`main` marks the place, and calls `read_file` -> `read_file` opens a file, and calls `parse` -> `parse` finds a mistake, and jumps to `main` -> The `fclose` at the end of `read_file` is never reached: the file stays open [bad]
```

So with long jumps, the question "who is the owner?" from [Ownership and memory bugs](07-04-ownership-and-memory-bugs.md) becomes even more important. There are two ways that work well:

1. **Everything belongs to the one who has set the mark.** The functions in between do not own anything. Whenever one of them calls `malloc`, it enters the new piece in a common list. The function with `setjmp` frees everything in the list, after success as well as after a jump. (This is how the memory of a query is managed in PostgreSQL and in many interpreters.)
2. **The functions in between own nothing at all.** They open no file and request no memory. They only calculate.

## When is it right? [Core]

Compare the two ways of reporting an error:

| Return value | `longjmp` |
|---|---|
| each caller sees that something can go wrong | the call looks harmless |
| each level can tidy up | nobody in between can tidy up |
| much `if (!...) return false;` | the code in between stays short |
| works everywhere, also with other libraries | dangerous if foreign functions lie in between |

In nearly all programs, return values are the better choice. `longjmp` is justified in a few places:

- **In programs with deep recursion that take a text apart**, for example for a programming language. An error may occur in each of a hundred functions, and all of them simply want to give up. The language Lua works like this on the inside.
- **When a library demands it.** The usual libraries for PNG and JPEG pictures report errors in this way, unless one tells them to do it differently.
- **In test programs**, to end a failed test, and to go on with the next one.

::: tip Put it into one place
If you use it, then hide it in one file: *one* function that marks, and *one* that jumps, for example `fail("message")`. To the outside, this module returns an ordinary error value. You build that in exercise 2.
:::

::: in-firmware Hardly ever, and yet the principle is everywhere
In firmware, `longjmp` is usually forbidden, also by the rules of MISRA C, because one can no longer follow the way through the program.

And yet, each operating system for chips does something quite similar thousands of times per second. If it changes from one task to another, it stores the registers and the stack pointer of the one, and loads those of the other. Each task has its own stack, so nothing is lost. If you have understood what is in a `jmp_buf`, you already know half of a task switch. In Part 18, you write one.
:::

## Mistakes everyone makes [Core]

::: mistake Jumping into a function that is finished
```c file=dead.c part
#include <setjmp.h>
#include <stdio.h>

static jmp_buf place;

static int prepare(void)
{
    return setjmp(place);               /* the mark is in here ... */
}

int main(void)
{
    if (prepare() == 0) {               /* ... but prepare has already ended */
        printf("prepared\n");
        longjmp(place, 1);
    }
    printf("landed\n");
    return 0;
}
```

**What you see:** perhaps "landed", perhaps a crash, perhaps something else each time.

**Why:** the stack frame of `prepare` does not exist any more. In the meantime, others have used its place.

**Fixed:** `if (setjmp(place) == 0)` directly in `main`.

**How to avoid it:** the function with `setjmp` must still be running when the jump comes. So one cannot pack `setjmp` into a helper function. (A macro is possible, because it creates no function of its own: its text is put directly into `main`.)
:::

::: mistake int result = setjmp(place);
**What you see:** it works with GCC. But strictly speaking, it is undefined.

**Why:** `setjmp` is a special case for the compiler. The standard allows it only in a few forms:

- as the whole condition of an `if`, `switch` or loop: `if (setjmp(place))`
- compared with a constant whole number: `if (setjmp(place) == 0)`
- the same with a `!`: `if (!setjmp(place))`
- as a statement of its own: `setjmp(place);`

**How to avoid it:** use `switch (setjmp(place))` if you need several numbers. Or put the details of the error into a `static` variable before you jump.
:::

Some shorter ones:

- **Calling `longjmp` in a signal handler.** The program was perhaps interrupted in the middle of `malloc`. After the jump, `malloc` never finishes its work, and its notes about the heap stay half-finished.
- **Two marks in one variable.** If `setjmp` is called a second time with the same variable, the first mark is gone.
- **Jumping over functions of other libraries.** `qsort` calls your comparison function, and this one jumps out. Whether `qsort` had requested memory, nobody knows.
- **`volatile char *buffer`** in place of `char *volatile buffer`: the wrong thing is protected.

::: wondering
**Is this the same as exceptions in Java, Python or C++?** The idea is the same: an error leaves many levels at once. But in those languages, the levels in between get a chance to tidy up, with `finally` or destructors. C does not have this.

**Is `longjmp` slow?** No. It loads a few registers and jumps. `setjmp` costs about as much as a function call.

**Can one jump back into `inner` as well, and go on there?** No. Its frame is gone after the jump. Jumps lead only *outwards*, to functions that are still open.
:::

## A chain of marks [Deeper]

The part of a program that stands behind `setjmp(place) == 0` is *protected*: an error in it leads back to the mark. If a protected part calls a function that has a protected part as well, two marks are active at the same time. The jump should always lead to the *innermost* one. For this, the marks are put into a chain, from the inside to the outside:

```c file=chain.c flags="-Wshadow"
#include <setjmp.h>
#include <stdio.h>
#include <stdlib.h>

struct mark {
    jmp_buf place;
    struct mark *outer;
};

static struct mark *innermost = NULL;

_Noreturn static void fail(const char *message)
{
    struct mark *m = innermost;

    printf("error: %s\n", message);
    if (m == NULL) {
        exit(EXIT_FAILURE);             /* there is no mark */
    }
    innermost = m->outer;               /* this mark is used up */
    longjmp(m->place, 1);
}

static void inner_part(void)
{
    struct mark m = {.outer = innermost};

    innermost = &m;
    if (setjmp(m.place) == 0) {
        fail("in the inner part");
    } else {
        printf("inner part gave up, and passes it on\n");
        fail("once more");
    }
}

int main(void)
{
    struct mark m = {.outer = NULL};

    innermost = &m;
    if (setjmp(m.place) == 0) {
        inner_part();
        innermost = m.outer;
    } else {
        printf("main goes on\n");
    }
    return 0;
}
```

```output for=chain.c
error: in the inner part
inner part gave up, and passes it on
error: once more
main goes on
```

After a protected part without an error, the function must take its mark out of the chain, as `main` does with `innermost = m.outer;`. (`inner_part` always fails here, and `fail` does it.) The marks lie on the stack, in the frames of their functions, and are joined with pointers. So the chain grows and shrinks together with the calls. The macros of PostgreSQL work with the same idea. In the challenge, you use it for a small language.

## The exact rules [Expert]

- Whether `setjmp` is a macro or a function, the standard leaves open. So one must not take its address, and must not write a declaration of one's own.
- The places at which `setjmp` may stand are listed in 7.13.1.1. In any other place, the behaviour is undefined.
- 7.13.2.1: if the function with `setjmp` has ended, or if the jump leads back into the scope of an array with variable length, the behaviour is undefined. If the jump leaves a function that contains such an array, its memory may be lost.
- Whether `setjmp` also stores the set of blocked signals is left open. On Linux, it does not. For this, there are `sigsetjmp` and `siglongjmp`.
- GCC treats each function with a `setjmp` more carefully, and optimises less there. This does not make `volatile` unnecessary, as you have seen.

## Exercises [Core]

Save your answers in `my-work/13-10/`, and check them from there with
`python3 ../../tools/try.py 13-10 1`.

::: exercise 1 Predict, then count
What does this program print?

```c file=ex1-start.c
#include <setjmp.h>
#include <stdio.h>

static jmp_buf place;
static int jumps = 0;

int main(void)
{
    if (setjmp(place) == 0) {
        printf("first\n");
    } else {
        printf("again\n");
    }
    if (jumps < 2) {
        jumps++;
        longjmp(place, jumps);
    }
    printf("%d jumps\n", jumps);
    return 0;
}
```

```output for=ex1-start.c predict
first
again
again
2 jumps
```

Save it as `ex1.c`, and change it so that in place of `again`, it prints which value `setjmp` has returned: `value 1` and `value 2`. You must not write `int v = setjmp(place);`.

::: hint
One of the permitted forms can distinguish several numbers.
:::

::: solution
```c file=ex1.c flags="-Wshadow -Wconversion"
#include <setjmp.h>
#include <stdio.h>

static jmp_buf place;
static int jumps = 0;

int main(void)
{
    switch (setjmp(place)) {
    case 0:
        printf("first\n");
        break;
    case 1:
        printf("value 1\n");
        break;
    default:
        printf("value 2\n");
        break;
    }
    if (jumps < 2) {
        jumps++;
        longjmp(place, jumps);
    }
    printf("%d jumps\n", jumps);
    return 0;
}
```

```output for=ex1.c
first
value 1
value 2
2 jumps
```

Why does it end at all? `jumps` is `static`, so it keeps its value. If it were a local variable without `volatile`, the program could jump for ever.
:::
:::

::: exercise 2 Complete the calculator
This program calculates expressions with `+`, `*` and brackets, with recursion. If something is wrong, `fail` jumps out of all levels. Complete `fail` and `calculate`. (The endless loop in `fail` is only there so that the program can be translated. Remove it.) `calculate` returns `true`, and stores the result, or it returns `false`, and the message is in `message`. If something still stands behind a complete expression, this is an error as well. Nobody outside of these functions notices that there is a jump. Save the program as `ex2.c`.

```c file=ex2-starter.c starter quiet
#include <ctype.h>
#include <setjmp.h>
#include <stdbool.h>
#include <stdio.h>

static jmp_buf place;
static const char *message;
static const char *next;                /* the next character of the text */

/* Never returns. */
_Noreturn static void fail(const char *text)
{
    /* your code here */
    message = text;
    while (true) {
    }
}

static int sum(void);

static int factor(void)
{
    if (*next == '(') {
        next++;

        int value = sum();

        if (*next != ')') {
            fail("bracket missing");
        }
        next++;
        return value;
    }
    if (!isdigit((unsigned char)*next)) {
        fail("number expected");
    }
    return *next++ - '0';               /* only one digit */
}

static int product(void)
{
    int value = factor();

    while (*next == '*') {
        next++;
        value *= factor();
    }
    return value;
}

static int sum(void)
{
    int value = product();

    while (*next == '+') {
        next++;
        value += product();
    }
    return value;
}

static bool calculate(const char *text, int *result)
{
    /* your code here */
    next = text;
    *result = 0;
    message = "not finished";
    return false;
}

int main(void)
{
    const char *const texts[] = {"2+3*4", "(2+3)*4", "2+", "((1+2)*3", "2*x", "5 5"};

    for (int i = 0; i < 6; i++) {
        int result = 0;

        if (calculate(texts[i], &result)) {
            printf("%s = %d\n", texts[i], result);
        } else {
            printf("%s: %s\n", texts[i], message);
        }
    }
    return 0;
}
```

It should print:

```
2+3*4 = 14
(2+3)*4 = 20
2+: number expected
((1+2)*3: bracket missing
2*x: number expected
5 5: something is left over
```

::: hint
In `calculate`: `if (setjmp(place) != 0) { return false; }`, and only then begin to calculate.
:::

::: hint
"something is left over" can be reported by `calculate` itself, if `*next` is not the end of the text after `sum()`.
:::

::: solution
```c file=ex2.c flags="-Wshadow -Wconversion"
#include <ctype.h>
#include <setjmp.h>
#include <stdbool.h>
#include <stdio.h>

static jmp_buf place;
static const char *message;
static const char *next;                /* the next character of the text */

/* Never returns. */
_Noreturn static void fail(const char *text)
{
    message = text;
    longjmp(place, 1);
}

static int sum(void);

static int factor(void)
{
    if (*next == '(') {
        next++;

        int value = sum();

        if (*next != ')') {
            fail("bracket missing");
        }
        next++;
        return value;
    }
    if (!isdigit((unsigned char)*next)) {
        fail("number expected");
    }
    return *next++ - '0';               /* only one digit */
}

static int product(void)
{
    int value = factor();

    while (*next == '*') {
        next++;
        value *= factor();
    }
    return value;
}

static int sum(void)
{
    int value = product();

    while (*next == '+') {
        next++;
        value += product();
    }
    return value;
}

static bool calculate(const char *text, int *result)
{
    if (setjmp(place) != 0) {
        return false;
    }
    next = text;

    int value = sum();

    if (*next != '\0') {
        fail("something is left over");
    }
    *result = value;
    return true;
}

int main(void)
{
    const char *const texts[] = {"2+3*4", "(2+3)*4", "2+", "((1+2)*3", "2*x", "5 5"};

    for (int i = 0; i < 6; i++) {
        int result = 0;

        if (calculate(texts[i], &result)) {
            printf("%s = %d\n", texts[i], result);
        } else {
            printf("%s: %s\n", texts[i], message);
        }
    }
    return 0;
}
```

```output for=ex2.c
2+3*4 = 14
(2+3)*4 = 20
2+: number expected
((1+2)*3: bracket missing
2*x: number expected
5 5: something is left over
```

Without the jump, each of the three functions would need a way to report errors, and each call a check. Here, there is nothing to tidy up on the way, so the jump is harmless. `value` is changed after `setjmp`, but it is not used after the jump.
:::
:::

::: exercise 3 The lost buffer
Here is the program from the beginning, a little extended. It loses memory with each error, and it counts wrongly. Repair it without changing `parse`, and save it as `ex3.c`. ASan must not report a leak.

```c file=ex3-starter.c starter quiet
#include <setjmp.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static jmp_buf place;

/* Jumps if there is a '!' in the text. */
static void parse(const char *text)
{
    if (strchr(text, '!') != NULL) {
        longjmp(place, 1);
    }
}

/* Returns how many texts were parsed before the first mistake. */
static int load(const char *const texts[], int count)
{
    char *buffer = NULL;
    int good = 0;

    if (setjmp(place) != 0) {
        return good;
    }
    for (int i = 0; i < count; i++) {
        buffer = malloc(strlen(texts[i]) + 1);
        if (buffer == NULL) {
            return good;
        }
        strcpy(buffer, texts[i]);
        parse(buffer);
        free(buffer);
        good++;
    }
    return good;
}

int main(void)
{
    const char *const all_good[] = {"one", "two", "three"};
    const char *const one_bad[] = {"one", "two", "th!ree"};

    printf("%d\n", load(all_good, 3));
    printf("%d\n", load(one_bad, 3));
    return 0;
}
```

It should print 3 and 2.

::: hint
Which two local variables are changed between `setjmp` and `longjmp`, and needed after it?
:::

::: hint
After `free(buffer)`, the pointer is out of date. It is good practice to set it to `NULL` at once. Then no later change of the loop can lead to freeing it twice.
:::

::: solution
```c file=ex3.c flags="-Wshadow -Wconversion"
#include <setjmp.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static jmp_buf place;

/* Jumps if there is a '!' in the text. */
static void parse(const char *text)
{
    if (strchr(text, '!') != NULL) {
        longjmp(place, 1);
    }
}

/* Returns how many texts were parsed before the first mistake. */
static int load(const char *const texts[], int count)
{
    char *volatile buffer = NULL;       /* both are needed after the jump */
    volatile int good = 0;

    if (setjmp(place) != 0) {
        free(buffer);
        return good;
    }
    for (int i = 0; i < count; i++) {
        buffer = malloc(strlen(texts[i]) + 1);
        if (buffer == NULL) {
            return good;
        }
        strcpy(buffer, texts[i]);
        parse(buffer);
        free(buffer);
        buffer = NULL;
        good++;
    }
    return good;
}

int main(void)
{
    const char *const all_good[] = {"one", "two", "three"};
    const char *const one_bad[] = {"one", "two", "th!ree"};

    printf("%d\n", load(all_good, 3));
    printf("%d\n", load(one_bad, 3));
    return 0;
}
```

```output for=ex3.c
3
2
```

`i` is changed as well, but after the jump, nobody uses it. So it needs no `volatile`.
:::
:::

::: exercise 4 From an empty file
Write `ex4.c`, a small test program in which one failed check ends only *this* test, and not the whole program.

- A macro `REQUIRE(condition)` does nothing if the condition is true. Otherwise, it prints `  line N: CONDITION` (with two spaces in front, the number of the line, and the text of the condition), and jumps back to the test runner.
- `static void run(const char *name, void (*test)(void))` calls a test, and prints `NAME: passed` or `NAME: failed`.
- At the end, the program prints `P passed, F failed`, and hands back 1 if a test has failed.

These are the tests. In front of the functions, there is the line `#line 100`, so that everybody gets the same numbers:

```c part
#line 100
static void test_add(void)
{
    REQUIRE(1 + 1 == 2);
    REQUIRE(2 + 2 == 4);
}

static void test_divide(void)
{
    REQUIRE(6 / 2 == 3);
    REQUIRE(7 / 2 == 4);
    printf("  this line must not appear\n");
}

static void test_length(void)
{
    REQUIRE(strlen("rain") == 4);
}
```

With `run("add", test_add)` and so on, the output is:

```
add: passed
  line 109: 7 / 2 == 4
divide: failed
length: passed
2 passed, 1 failed
```

::: hint
`#condition` makes a text out of the condition, and `__LINE__` is the number of the line. You know both from `check.h`.
:::

::: hint
The two counters are global, or `static`. Then the rule about local variables does not concern them.
:::

::: solution
```c file=ex4.c flags="-Wshadow -Wconversion" exit=1
#include <setjmp.h>
#include <stdio.h>
#include <string.h>

static jmp_buf runner;
static int passed = 0;
static int failed = 0;

#define REQUIRE(condition) \
    do { \
        if (!(condition)) { \
            printf("  line %d: %s\n", __LINE__, #condition); \
            longjmp(runner, 1); \
        } \
    } while (0)

static void run(const char *name, void (*test)(void))
{
    if (setjmp(runner) == 0) {
        test();
        passed++;
        printf("%s: passed\n", name);
    } else {
        failed++;
        printf("%s: failed\n", name);
    }
}

#line 100
static void test_add(void)
{
    REQUIRE(1 + 1 == 2);
    REQUIRE(2 + 2 == 4);
}

static void test_divide(void)
{
    REQUIRE(6 / 2 == 3);
    REQUIRE(7 / 2 == 4);
    printf("  this line must not appear\n");
}

static void test_length(void)
{
    REQUIRE(strlen("rain") == 4);
}

int main(void)
{
    run("add", test_add);
    run("divide", test_divide);
    run("length", test_length);
    printf("%d passed, %d failed\n", passed, failed);
    return failed > 0;
}
```

```output for=ex4.c
add: passed
  line 109: 7 / 2 == 4
divide: failed
length: passed
2 passed, 1 failed
```

`name` is a parameter, so it is a local variable of `run`. But it is not changed after `setjmp`, and therefore it survives. If a test requests memory and then fails, this memory is lost. For a test program, one can live with that.
:::
:::

::: challenge 5 A language with try
Write `ex5.c`. It carries out a small script from the standard input. Each line is one of these:

| Line | Does |
|---|---|
| `say WORD` | prints the word |
| `fail WORD` | raises an error with this name |
| `try` | begins a protected part |
| `catch` | from here to `end`: what is done if an error came up in the protected part |
| `end` | the end of `try` |

If an error occurs, the rest of the protected part is skipped. The innermost `try` whose protected part is running just then takes over: it prints `caught WORD`, and carries out its `catch` part. After that, the script goes on behind its `end`. If no error occurs, the `catch` part is skipped. An error in a `catch` part goes to the next outer `try`. If nobody catches an error, print `uncaught WORD`, and hand back 1.

```
try
say one
try
say two
fail rain
say never
catch
say inner
fail storm
end
say never
catch
say outer
end
say done
```

gives

```
one
two
caught rain
inner
caught storm
outer
done
```

Read all lines into an array first. There are at most 100. Each `try` has exactly one `catch` and one `end`. All words have at most 19 letters. Use a chain of marks as in the section "A chain of marks".

::: hint
A function `int run(int line)` carries out lines until it meets a `catch` or `end` that belongs to its own block, and returns the number of this line. For `try`, it calls `int run_try(int line)`, which returns the number of the line behind the `end`.
:::

::: hint
For finding the `catch` or the `end` that belongs to a `try`, count: each `try` on the way makes the depth larger by 1, and each `end` smaller.
:::

::: hint
In `run_try`, the parameter must not be changed after `setjmp`. Then one can still use it after the jump.
:::

::: solution
```c file=ex5.c flags="-Wshadow -Wconversion" input="try\nsay one\ntry\nsay two\nfail rain\nsay never\ncatch\nsay inner\nfail storm\nend\nsay never\ncatch\nsay outer\nend\nsay done\n"
#include <setjmp.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { MAX_LINES = 100, WORD = 20 };

struct line {
    char what[WORD];
    char word[WORD];
};

struct mark {
    jmp_buf place;
    struct mark *outer;
};

static struct line script[MAX_LINES];
static int line_count = 0;
static struct mark *innermost = NULL;
static const char *error = "";

static bool is(int line, const char *what)
{
    return strcmp(script[line].what, what) == 0;
}

/* The catch or end that belongs to the block around the line start. */
static int find(int start, const char *what)
{
    int depth = 0;

    for (int i = start; i < line_count; i++) {
        if (depth == 0 && is(i, what)) {
            return i;
        }
        if (is(i, "try")) {
            depth++;
        } else if (is(i, "end")) {
            depth--;
        }
    }
    return line_count;
}

_Noreturn static void fail(const char *word)
{
    struct mark *m = innermost;

    if (m == NULL) {
        printf("uncaught %s\n", word);
        exit(EXIT_FAILURE);
    }
    error = word;
    innermost = m->outer;
    longjmp(m->place, 1);
}

static int run(int line);

/* line is the one with try. Returns the one behind its end. */
static int run_try(const int line)
{
    struct mark m = {.outer = innermost};

    innermost = &m;
    if (setjmp(m.place) == 0) {
        run(line + 1);
        innermost = m.outer;            /* no error: skip the catch part */
    } else {
        printf("caught %s\n", error);
        run(find(line + 1, "catch") + 1);
    }
    return find(line + 1, "end") + 1;
}

/* Runs up to the catch or end of this block, and returns its line. */
static int run(int line)
{
    while (line < line_count && !is(line, "catch") && !is(line, "end")) {
        if (is(line, "try")) {
            line = run_try(line);
            continue;
        }
        if (is(line, "say")) {
            printf("%s\n", script[line].word);
        } else if (is(line, "fail")) {
            fail(script[line].word);
        }
        line++;
    }
    return line;
}

int main(void)
{
    char text[60] = "";

    while (line_count < MAX_LINES && fgets(text, sizeof text, stdin) != NULL) {
        if (sscanf(text, "%19s %19s", script[line_count].what,
                   script[line_count].word) >= 1) {
            line_count++;
        }
    }
    run(0);
    return 0;
}
```

```output for=ex5.c
try
say one
try
say two
fail rain
say never
catch
say inner
fail storm
end
say never
catch
say outer
end
say done
one
two
caught rain
inner
caught storm
outer
done
```

```output for=ex5.c input="say a\ntry\nsay b\ncatch\nsay never\nend\nfail wind\nsay never\n" exit=1
say a
try
say b
catch
say never
end
fail wind
say never
a
b
uncaught wind
```

Scripting languages with exceptions, written in C, have a core that looks much like this. Notice how `run` and `run_try` call each other: the nesting of the script becomes the nesting of the calls, and the chain of marks goes with it.
:::
:::

## Quiz [Core]

```quiz
Q: What does `setjmp` return when it is reached through `longjmp(place, 0)`?
- [ ] 0 :: Then nobody could tell the jump from the first call.
- [x] 1 :: Yes. The library makes a 1 out of it.
- [ ] It never returns :: This is so for `longjmp`.
why: 0 is reserved for "just marked".

Q: Which local variable needs `volatile`?
- [ ] each one in the function with `setjmp` :: This would do no harm, but it is not necessary.
- [x] one that is changed after `setjmp`, and read after the jump :: Yes. Both conditions must be true.
- [ ] each one in the function with `longjmp` :: These do not exist any more after the jump.
why: What does not change cannot be out of date.

Q: Between `setjmp` and `longjmp`, another function has opened a file, and wanted to close it at its end. What happens to the file?
- [ ] `longjmp` closes it :: `longjmp` knows nothing about files.
- [x] It stays open, and the pointer to it may be lost :: Yes. The end of the function was skipped.
- [ ] The compiler reports it :: It cannot see it.
why: Nothing is tidied up on the way.

Q: Why does this not work: a helper function `mark()` that calls `setjmp`, and returns the result?
- [ ] `setjmp` works only in `main` :: It may stand in each function.
- [x] When the jump comes, the frame of `mark` does not exist any more :: Yes. This is undefined behaviour.
- [ ] The result would be too large :: It is an `int`.
why: The function with the mark must still be open.

Q: A library of yours reports errors to its users. What is usually better?
- [x] return values :: Yes. Each caller sees them, and can tidy up.
- [ ] `longjmp` to a place that the user has marked :: The user then has to know all rules of this chapter.
- [ ] `exit` with a message :: A library must never end the program of its user.
why: A jump may be hidden *inside* of a module, but should not come out of it.
```

## Summary [Core]

::: summary
- `setjmp` marks a place, and `longjmp` returns there, over all functions in between.
- `setjmp` returns twice: first 0, and then the number from `longjmp`.
- Local variables that were changed after `setjmp`, and are needed after the jump, must be `volatile`. No option warns reliably.
- Nothing is tidied up on the way: no `free`, no `fclose`.
- The function with `setjmp` must still be running.
- Mostly, a return value is better. If it has to be a jump, hide it in one module.

| To do this | Write this |
|---|---|
| mark, and distinguish | `if (setjmp(place) == 0) { work } else { after the jump }` |
| several reasons | `switch (setjmp(place)) { case 0: ... }` |
| jump | `longjmp(place, 1);` |
| a pointer that survives | `char *volatile buffer = NULL;` |
| a function that never returns | `_Noreturn static void fail(const char *text)` |
:::

Up to now, only one thing has been happening in your programs at each moment. A signal could interrupt it, but then the rest stood still. In the next chapter, two parts of a program really run at the same time.
