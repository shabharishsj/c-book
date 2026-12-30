# Undefined behaviour in depth

A door opens only for people whose number is in a table. The function `known` looks for it:

```c file=door.c broken drop="-Wall -Wextra"
#include <stdio.h>

static const int table[4] = {10, 20, 30, 40};

int known(int number)
{
    for (int i = 0; i <= 4; i++) {
        if (table[i] == number) {
            return 1;
        }
    }
    return 0;
}

int main(void)
{
    printf("30: %s\n", known(30) ? "open" : "closed");
    printf("77: %s\n", known(77) ? "open" : "closed");
    return 0;
}
```

```output for=door.c
30: open
77: closed
```

You have probably seen the mistake at once: `<=` in place of `<`. The loop reads one element too many. "Well," one could say, "then it reads some foreign number once, and this is hardly ever 77. Ugly, but harmless."

Now the same program with the optimiser, as it would be delivered:

```console
$ gcc -std=c17 -Wall -Wextra -O2 door.c -o door
$ ./door
30: open
77: open
```

The door opens for everybody. There is no warning, no crash, and no random number that happened to fit. The compiler has *proved* that `known` always returns 1. In this chapter, you learn how it does that, and which cases you should know by heart.

::: goals
- Follow the reasoning of the optimiser, step by step
- Know the usual cases of undefined behaviour, and the correct form for each
- Check *before* an operation, and not afterwards
- Say why "it only reads one element too many" is no excuse
:::

## What the compiler knows [Core]

In [When C makes no promise](02-08-when-c-makes-no-promise.md), you have learned that nobody promises anything after undefined behaviour. And in [What the optimiser may do](09-02-what-the-optimiser-may-do.md), you have seen the consequence: the compiler assumes that it does not occur. Now let us think through the door in the same way:

```flow alt="The program is correct, says the contract. So table[4] is never read. So i never becomes 4 at the comparison. So the loop has always ended before, by return 1. So the function always returns 1."
The contract says: this program does nothing undefined -> So `table[4]` is never read -> So the loop never gets as far as `i == 4` -> So it has always been left before that -> There is only one way out before: `return 1` -> So the function always returns 1 [bad]
```

Each single step is correct logic. Only the first sentence is wrong. It is a promise, and whoever writes a C program gives it.

You can see the result in the machine code. Nothing is left of the loop:

```console
$ gcc -std=c17 -O2 -S -masm=intel -fno-asynchronous-unwind-tables -o - door.c | grep -A3 '^known:'
known:
	endbr64
	mov	eax, 1
	ret
```

"Put 1 into `eax`, the register for the result, and return." (`endbr64` at the beginning only protects against certain attacks. Pass over it.) The table is not even looked at.

So here is the sentence that you should remember: **undefined behaviour is not something that happens at one place. It is information that the compiler uses everywhere.** From `table[i]`, it learns that `i` is from 0 to 3. From `x / y`, it learns that `y` is not 0. From `*p`, it learns that `p` is not `NULL`. From `1 << n`, that `n` is from 0 to 31. And it uses this knowledge before *and* after this line.

::: mental-model A detective who believes every word
The optimiser is a detective who never doubts the statement of a witness. You are the witness. You say: "I read `table[i]`."

"Then `i` was at most 3," the detective notes. "So this person cannot have been at the end of the loop. So they left it earlier. So the number was in the table. The case is closed."

No step is wrong, and still, the result is: 77 is in the table. It was the statement that was false.

**Where this breaks down:** a detective would ask if something seems strange. The compiler sometimes gives a warning, but it does not have to. With `door.c`, it says nothing at all.
:::

### Why nobody "repairs" that

Couldn't GCC notice it and give an error? It does not know that it is a mistake. For the compiler, this conclusion looks exactly like thousands of useful ones. Here is a useful one:

```c file=half.c part
int half_of_double(int x)
{
    return x * 2 / 2;
}

unsigned int half_of_double_u(unsigned int x)
{
    return x * 2 / 2;
}
```

```console
$ gcc -std=c17 -O2 -S -masm=intel -fno-asynchronous-unwind-tables -o - half.c | grep -E '^half|mov|and|ret'
half_of_double:
	mov	eax, edi
	ret
half_of_double_u:
	mov	eax, edi
	and	eax, 2147483647
	ret
```

For `int`, GCC returns `x` directly: without an overflow, doubling and halving cancel each other. For `unsigned int`, it must not do that. There, the number may wrap around to 0 after the largest value, and with a large `x`, the result really is another number. (`edi` contains `x` at the beginning. The `and` with 2147483647, which is `7fffffff` in hexadecimal, deletes the highest bit: it is lost when `x` is doubled.) So the version with `int` is *faster because* overflow is undefined. In loops over large arrays, such conclusions save much time.

::: bug-story The test that never ended
In April 2012, the developers of GCC were working on version 4.8. The compiler had just learned to conclude from the size of an array how often a loop can run at most. Then one of the usual test programs no longer came to an end.

It was `h264ref`, a program that compresses video. It belongs to SPEC CPU 2006, a collection of programs with which makers of computers all over the world compare the speed of their machines. It was already six years old, and had been translated with all kinds of compilers. One loop in it went through an array of 16 elements. In a simplified form, it looked like this:

```c part
for (value = d[k = 0]; k < 16; value = d[++k]) {
    sum += value;
}
```

In the last round, `k` is 15. Then `++k` makes it 16, and `d[16]` is read, *before* the condition ends the loop. The value is not even used any more.

GCC now concluded: `d[k]` is read, so `k` is always less than 16. So the condition `k < 16` is always true, and need not be checked. The loop ran for ever.

The mistake was in the program, and not in the compiler. All the same, the developers wanted to help the users who had such programs. Version 4.8 got a warning for some such cases, and an option that switches off this kind of conclusion: `-fno-aggressive-loop-optimizations`. In the release notes, `h264ref` is mentioned by name.
:::

With this option, our door closes again:

```console
$ gcc -std=c17 -O2 -fno-aggressive-loop-optimizations door.c -o door
$ ./door
30: open
77: closed
```

Is this a solution? No. The program still reads beyond the array. It is only wrong in another way now.

```quiz
Q: A function begins with `int first = list[0];` and then comes `if (list == NULL) return -1;`. What may the compiler do with the `if`?
- [x] Remove it :: Yes. `list[0]` was read, so in the eyes of the compiler, `list` is not `NULL`.
- [ ] Move it to the front, because it makes more sense there :: It must not "repair" your program.
- [ ] Nothing, a check always remains :: Only if its result is not already known.
why: The statement `list[0]` contains the information "list is valid".
```

## The catalogue [Core]

A list at the end of the standard (Annex J.2) names roughly two hundred cases of undefined behaviour. Most of them you will never meet. These are the ones that occur in real programs. Read the table slowly, once, and come back to it when something behaves strangely.

### Numbers

| Undefined | Correct instead |
|---|---|
| `x + 1`, `x * y` if the result does not fit into a signed type, and `-x` for `INT_MIN` | check before, or calculate in a larger type, or `unsigned` |
| `x / 0` and `x % 0` with integers | check `y != 0` |
| `INT_MIN / -1` and `INT_MIN % -1` | the quotient would be `INT_MAX + 1`. The remainder would be 0, but it is calculated by the same division. Check both. |
| `1 << n` with `n < 0` or `n >= 32` | check `n` |
| `1 << 31`: a 1 is moved into the sign | `1U << 31` |
| `(int)d` if the `double` is too large, or NaN | check the range before |

### Memory

| Undefined | Correct instead |
|---|---|
| reading or writing beyond an array | `i < n`, and never `<=` |
| even *calculating* an address beyond the end (directly behind the last element is allowed, but no further) | calculate with indexes |
| a pointer to a local variable after the function has ended | hand back a value, or `malloc` |
| using the old value of a pointer after `free`, even for comparing | give it a new value at once: `p = NULL;` |
| changing a string literal | `char text[] = "..."` |
| using a local variable before it has a value | always initialise |
| `memcpy` if the two areas overlap | `memmove` |
| `*p` with a wrong alignment, or a wrong type | `memcpy`, and see [Strict aliasing](13-04-strict-aliasing.md) |

### Functions and the library

| Undefined | Correct instead |
|---|---|
| using the result of a function that ended without `return` | `-Wall` reports it: take it seriously |
| calling a function through a pointer of the wrong type | no cast, but the right type |
| `printf` with a type that does not fit the format | `-Wall` reports it |
| `isalpha(c)` with a negative `char` | `isalpha((unsigned char)c)` |
| `i = i++`, `a[i] = i++`: two changes, or a change and a use, without a fixed order | two statements |
| two threads change the same variable at the same time | see [Threads](13-11-threads.md) |

Two of these cases surprise even experienced people, so let us try them.

**Dividing can overflow.** There is exactly one case. -2147483648 divided by -1 is 2147483648, and the largest `int` is only 2147483647:

```c file=divide.c part
#include <stdio.h>
#include <stdlib.h>

int main(int argc, char *argv[])
{
    if (argc == 3 && atoi(argv[2]) != 0) {
        printf("%d\n", atoi(argv[1]) / atoi(argv[2]));
    }
    return 0;
}
```

```console match="-3[\s\S]*exit status 136"
$ gcc -std=c17 divide.c -o divide
$ ./divide 7 -2
-3
$ ./divide -2147483648 -1; echo "exit status $?"
bash: line 5:   685 Floating point exception   ./divide -2147483648 -1
exit status 136
```

The program does check for 0, and crashes all the same. (136 is 128 + 8, and signal 8 is SIGFPE. The name "floating point exception" is misleading: today, it nearly always means a division of *whole* numbers that went wrong.) If a server calculates with numbers from outside, somebody can bring it down with these two.

**Shifting too far.** On paper, `1 << 32` should be 0: the 1 has fallen out on the left.

```c file=shift.c broken drop="-Wall -Wextra"
#include <stdio.h>

int main(void)
{
    volatile int n = 32;

    printf("%d\n", 1 << n);
    return 0;
}
```

```output for=shift.c
1
```

The processor in your PC looks only at the lowest five bits of the number of places, and 32 has only zeros there. So it shifts by 0. A Cortex-M looks at eight bits, and gives 0. That is why the standard promises nothing: it would make one of the two slower.

## Check before, not afterwards [Core]

The most frequent wrong repair is to carry out the operation first, and then look at whether it went well. After an overflow, it is too late: the compiler may remove the check, as you have seen in 09-02. So turn the question around. Do not ask "is the sum too large?", but "is there still *room* for it?"

```c file=checked.c flags="-Wshadow -Wconversion"
#include <limits.h>
#include <stdbool.h>
#include <stdio.h>

/* All three return true if it fits. If not, they return false, and
   leave *result as it is. */

static bool add(int a, int b, int *result)
{
    if ((b > 0 && a > INT_MAX - b) || (b < 0 && a < INT_MIN - b)) {
        return false;
    }
    *result = a + b;
    return true;
}

static bool divide(int a, int b, int *result)
{
    if (b == 0 || (a == INT_MIN && b == -1)) {
        return false;
    }
    *result = a / b;
    return true;
}

static bool multiply(int a, int b, int *result)
{
    long long wide = (long long)a * b;          /* always has room */

    _Static_assert(sizeof(long long) >= 2 * sizeof(int), "wide is not wide enough");
    if (wide < INT_MIN || wide > INT_MAX) {
        return false;
    }
    *result = (int)wide;
    return true;
}

int main(void)
{
    int r = 0;

    printf("%d\n", add(INT_MAX, 1, &r));
    printf("%d\n", add(INT_MAX, -1, &r));
    printf("%d\n", divide(INT_MIN, -1, &r));
    printf("%d\n", multiply(100000, 100000, &r));
    return 0;
}
```

```output for=checked.c
0
1
0
0
```

`add` checks with a subtraction that cannot overflow itself: if `b` is positive, `INT_MAX - b` always fits. `multiply` avoids the question by calculating in a type that is large enough.

GCC and Clang have ready-made functions for this. Take care: they answer the *opposite* question. `true` means that there was an overflow. Then, `sum` contains only the lowest 32 bits of the right result:

```c file=builtin.c
#include <limits.h>
#include <stdio.h>

int main(void)
{
    int sum = 0;

    if (__builtin_add_overflow(INT_MAX, 1, &sum)) {
        printf("does not fit\n");
    }
    return 0;
}
```

```output for=builtin.c
does not fit
```

This is an extension. In C23, the same thing belongs to the standard, also with `true` for an overflow: `ckd_add`, `ckd_sub` and `ckd_mul` in the header `<stdckdint.h>`. More about them comes in [C23 library](13-21-c23-library.md).

::: tip When you find yourself writing "that cannot happen"
Then write it as code: `assert(n >= 0 && n < 32);`. It tells the reader, and in tests, it tells you at once when it does happen after all. Undefined behaviour is nearly always an assumption that nobody wrote down.
:::

::: in-firmware Checks that vanish from safety code
Firmware often contains checks "for safety's sake", for things that should never happen: a counter that is too large, a pointer that has been damaged by a disturbance. The optimiser can prove that a *correct* program never gets there, and removes exactly these checks.

If the value can be changed by the outside world, by hardware or by a disturbance, then the compiler has to know it: the variable must be `volatile`. For safety functions, people also read the machine code afterwards, to see whether the check is still in there. You learn this in [Reading assembly](13-15-reading-assembly.md).
:::

## Mistakes everyone makes [Core]

::: mistake Looking for the mistake with -O0
```c file=level.c part
#include <limits.h>
#include <stdio.h>

static int is_last(int number)
{
    int next = number + 1;

    return next < number;
}

int main(void)
{
    volatile int number = INT_MAX;

    printf("%d\n", is_last(number));
    return 0;
}
```

```console
$ gcc -std=c17 -O0 level.c -o level && ./level
1
$ gcc -std=c17 -O2 level.c -o level && ./level
0
$ gcc -std=c17 -g -fsanitize=undefined level.c -o level && ./level
level.c:6:9: runtime error: signed integer overflow: 2147483647 + 1 cannot be represented in type 'int'
1
```

**What you see:** two different answers. Somebody says: "`-O2` has a bug, so we deliver with `-O0`."

**Why:** the program is wrong in both cases. With `-O0`, it only happens to do what somebody expected. And you cannot rely on that either: if you write it in one line, `return number + 1 < number;`, GCC returns 0 even with `-O0`.

**Fixed:** `return number == INT_MAX;`

**How to avoid it:** if a program behaves differently with `-O2`, use the sanitizers before you suspect the compiler.
:::

::: mistake "I only read, I do not write"
People often believe that reading one element too many is harmless, because nothing is destroyed.

**What you see:** `door.c`, and the video program that never ended. Both only read.

**Why:** the danger is not the foreign value. It is the wrong conclusion of the compiler about everything around it.

**How to avoid it:** there is no small undefined behaviour. Each report of a sanitizer gets repaired, also "only a read".
:::

Some shorter ones:

- **"The sanitizer reports nothing, so there is none."** It sees only what happens in this run, and only a part of the cases.
- **`if (p + n < p)` as a check whether `n` more bytes behind the pointer `p` are too many.** The calculation `p + n` is already undefined. Compare numbers. If a buffer has `size` bytes, and `used` of them are full, then `n > size - used` says that there is not enough room.
- **`-fwrapv` as a repair.** It makes the overflow of `int` defined, but only with this option, and only with this compiler. That is a decision for a whole project, and not a repair for one line.
- **A cast to silence it.** `(unsigned)(a + b)` comes too late: the addition has already been done with `int`. Write `(unsigned)a + (unsigned)b`.

::: wondering
**Why does the standard not simply define everything?** Then each access to an array would have to be checked, and each addition, and C would lose the reason why people use it. Languages such as Java and Rust have chosen differently at many places, and pay with checks while running, or with stricter rules for the programmer.

**May the compiler really do *anything*? Delete my files?** The standard does not forbid it. In reality, a compiler has no code for such things. What it does is what you have seen: it thinks consistently, starting from something false. But if an attacker uses the mistake, "delete my files" may well be the result.

**Can undefined behaviour have an effect on lines *above*?** Yes, on their calculations. If the compiler knows from line 20 that `y` is not 0, then it also knows it in line 10, provided that the program always gets from 10 to 20.
:::

## Telling the compiler something on purpose [Deeper]

One can also use this kind of reasoning deliberately. `__builtin_unreachable()` (in C23: `unreachable()` from `<stddef.h>`) means: "the program never gets here". If it does, that is undefined behaviour:

```c file=unreachable.c part
int days(int quarter)
{
    switch (quarter) {
    case 1:
        return 90;
    case 2:
        return 91;
    case 3:
    case 4:
        return 92;
    default:
        __builtin_unreachable();
    }
}
```

The compiler now leaves out everything for other values. That can make the code a bit smaller and faster. But it is dangerous: if somebody calls `days(5)`, the program does something senseless, without a word. For most programs, `assert(false)` at this place is the better choice.

How can a compiler reason with such facts at all? It keeps a *range* for each value: `i` is from 0 to 3, `n` is from 0 to 31. Each condition and each operation makes some range smaller. If a comparison is always true for the whole range, it is replaced by 1. In the challenge at the end, you build this yourself.

## The exact words [Expert]

- The definition stands in section 3 of the standard: behaviour, upon use of a nonportable or erroneous program construct or of erroneous data, for which it imposes no requirements. A note names possible results, from ignoring it to ending the program with a message.
- Some rules are *constraints*: the compiler must report a violation. If the standard says "shall" anywhere else, and a program violates it, the behaviour is undefined, and nobody has to report anything. The same holds if the standard says nothing about something.
- Annex L knows a milder form, *bounded* undefined behaviour, which does not write outside of its own memory. Hardly any compiler promises it.
- Reading an uninitialised local variable is undefined if its address is never taken. If its address was taken somewhere, the wording is more complicated, because its value is then "indeterminate". For your programs, there is no difference: do not read it.
- C23 has turned some cases into defined ones. For example, negative numbers are always two's complement, and an empty initialiser `{}` is allowed. But the overflow of signed types is still undefined.

## Exercises [Core]

Save your answers in `my-work/13-02/`, and check them from there with
`python3 ../../tools/try.py 13-02 1`.

::: exercise 1 Predict, then change
Everything in this program is *defined*. What does it print?

```c file=ex1-start.c
#include <limits.h>
#include <stdio.h>

int main(void)
{
    unsigned int zero = 0;
    unsigned char small = 250;

    small += 10;
    printf("%d\n", small);
    printf("%d\n", zero - 1 == UINT_MAX);
    printf("%d\n", -7 / 2);
    printf("%u\n", 1U << 31);
    return 0;
}
```

```output for=ex1-start.c predict
4
1
-3
2147483648
```

Now write `ex1.c` with a function `static int middle(int a, int b)` that returns the middle between two numbers of which `a` is not larger than `b`, and neither is negative. If it lies between two numbers, take the smaller one. `(a + b) / 2` overflows with large numbers. Yours must not. For `middle(2, 8)`, `middle(7, 8)` and `middle(INT_MAX - 2, INT_MAX)`, print one number per line: 5, 7 and 2147483646.

::: hint
Begin at `a`. How far is it from there to `b`, and how much of it do you need?
:::

::: solution
```c file=ex1.c flags="-Wshadow -Wconversion"
#include <limits.h>
#include <stdio.h>

static int middle(int a, int b)
{
    return a + (b - a) / 2;
}

int main(void)
{
    printf("%d\n", middle(2, 8));
    printf("%d\n", middle(7, 8));
    printf("%d\n", middle(INT_MAX - 2, INT_MAX));
    return 0;
}
```

```output for=ex1.c
5
7
2147483646
```

This is the famous mistake in the binary search: for years, `(low + high) / 2` stood in many textbooks and libraries, and it only failed with more than a thousand million elements.
:::
:::

::: exercise 2 Complete the safe shift
Shifting to the left has more traps than any other operation. Complete `shift_left`. It returns `false` if `places` is negative or larger than 31, if `value` is negative, or if a 1 would be lost or land in the sign. Otherwise, it stores the result, and returns `true`. Save the program as `ex2.c`.

```c file=ex2-starter.c starter
#include <limits.h>
#include <stdbool.h>
#include <stdio.h>

static bool shift_left(int value, int places, int *result)
{
    /* your code here */
    return false;
}

static void show(int value, int places)
{
    int result = 0;

    if (shift_left(value, places, &result)) {
        printf("%d << %d = %d\n", value, places, result);
    } else {
        printf("%d << %d is not possible\n", value, places);
    }
}

int main(void)
{
    show(1, 4);
    show(1, 30);
    show(1, 31);
    show(3, 30);
    show(5, 32);
    show(5, -1);
    show(-1, 2);
    show(0, 31);
    return 0;
}
```

The first two are possible, and so is the last one. All others are not.

::: hint
`value << places` is the same as `value` times a power of two. When does it still fit under `INT_MAX`?
:::

::: hint
Turn it around: `INT_MAX >> places` is the largest value that may be shifted by so many places.
:::

::: solution
```c file=ex2.c flags="-Wshadow -Wconversion"
#include <limits.h>
#include <stdbool.h>
#include <stdio.h>

static bool shift_left(int value, int places, int *result)
{
    if (places < 0 || places > 31 || value < 0) {
        return false;
    }
    if (value > INT_MAX >> places) {
        return false;
    }
    *result = value << places;
    return true;
}

static void show(int value, int places)
{
    int result = 0;

    if (shift_left(value, places, &result)) {
        printf("%d << %d = %d\n", value, places, result);
    } else {
        printf("%d << %d is not possible\n", value, places);
    }
}

int main(void)
{
    show(1, 4);
    show(1, 30);
    show(1, 31);
    show(3, 30);
    show(5, 32);
    show(5, -1);
    show(-1, 2);
    show(0, 31);
    return 0;
}
```

```output for=ex2.c
1 << 4 = 16
1 << 30 = 1073741824
1 << 31 is not possible
3 << 30 is not possible
5 << 32 is not possible
5 << -1 is not possible
-1 << 2 is not possible
0 << 31 = 0
```

The order of the two `if`s matters: `INT_MAX >> places` is itself undefined if `places` is 32. So each check must be allowed at the moment when it is carried out.
:::
:::

::: exercise 3 Five promises broken
This program manages the points of a game. It contains five cases of undefined behaviour. With `-O0`, it looks almost right. (In `add_points`, `more` is never negative.) Find them with the catalogue and the tools, and save the repaired program as `ex3.c`. It should print the lines below.

```c file=ex3-starter.c starter quiet
#include <limits.h>
#include <stdio.h>
#include <string.h>

enum { PLAYERS = 4 };

static int best(const int points[])
{
    int top;

    for (int i = 0; i <= PLAYERS; i++) {
        if (points[i] > top) {
            top = points[i];
        }
    }
    return top;
}

/* Adds, but never more than INT_MAX. */
static int add_points(int old, int more)
{
    if (old + more < old) {
        return INT_MAX;
    }
    return old + more;
}

int main(void)
{
    int points[PLAYERS] = {120, 75, 300, 90};
    char ranking[] = "ADA BEN CLEO";

    printf("best: %d\n", best(points));
    printf("full: %d\n", add_points(INT_MAX - 10, 50));
    printf("flag: %u\n", (unsigned int)(1 << 31));
    memcpy(ranking, ranking + 4, strlen(ranking + 4) + 1);  /* Ada leaves */
    printf("ranking: %s\n", ranking);
    return 0;
}
```

```
best: 300
full: 2147483647
flag: 2147483648
ranking: BEN CLEO
```

::: hint
Two are in `best`, one is in `add_points`, and two are in `main`.
:::

::: hint
In `(unsigned int)(1 << 31)`, the shift is done before the cast. And how do the two areas of the `memcpy` lie?
:::

::: solution
```c file=ex3.c flags="-Wshadow -Wconversion"
#include <limits.h>
#include <stdio.h>
#include <string.h>

enum { PLAYERS = 4 };

static int best(const int points[])
{
    int top = points[0];

    for (int i = 1; i < PLAYERS; i++) {
        if (points[i] > top) {
            top = points[i];
        }
    }
    return top;
}

/* Adds, but never more than INT_MAX. more must not be negative. */
static int add_points(int old, int more)
{
    if (old > INT_MAX - more) {
        return INT_MAX;
    }
    return old + more;
}

int main(void)
{
    int points[PLAYERS] = {120, 75, 300, 90};
    char ranking[] = "ADA BEN CLEO";

    printf("best: %d\n", best(points));
    printf("full: %d\n", add_points(INT_MAX - 10, 50));
    printf("flag: %u\n", 1U << 31);
    memmove(ranking, ranking + 4, strlen(ranking + 4) + 1); /* Ada leaves */
    printf("ranking: %s\n", ranking);
    return 0;
}
```

```output for=ex3.c
best: 300
full: 2147483647
flag: 2147483648
ranking: BEN CLEO
```

The five: `top` without a first value, `<=` in the loop, a check after the overflow, a shift into the sign, and `memcpy` with areas that overlap. UBSan finds the shift and the overflow, ASan finds the loop and the `memcpy`, and Valgrind or `-Wall` finds `top`.
:::
:::

::: exercise 4 From an empty file
Write a function `static enum outcome read_int(const char *text, int *result)` that turns a text into an `int`, without `strtol`, `atoi` or `sscanf`, and without a larger type than `int`. `enum outcome` is a type of your own, with one name for each of the four outcomes: good, not a number, too large, too small. At no moment may there be an overflow.

The program `ex4.c` reads words (at most 30 characters) from the standard input until the end, and prints one line for each: the number, or `not a number`, `too large` or `too small`.

| Word | Line |
|---|---|
| `42`, `-7`, `+5`, `007` | `42`, `-7`, `5`, `7` |
| `2147483647` | `2147483647` |
| `2147483648` | `too large` |
| `-2147483648` | `-2147483648` |
| `-99999999999` | `too small` |
| `12x`, `-`, `--5` | `not a number` |

A word such as `99999999999x` is `not a number`, although it is too large as well.

::: hint
`-2147483648` has no positive counterpart. So collect the number on the *negative* side: 0, -2, -21, -214 ...
:::

::: hint
The next step is `number * 10 - digit`. It fits if `number >= (INT_MIN + digit) / 10`. Dividing cuts off towards 0, and that is just right here.
:::

::: solution
```c file=ex4.c flags="-Wshadow -Wconversion" input="42 -7 +5 007\n2147483647 2147483648\n-2147483648 -2147483649\n-99999999999 12x - --5 99999999999x\n"
#include <ctype.h>
#include <limits.h>
#include <stdbool.h>
#include <stdio.h>

enum outcome { GOOD, NOT_A_NUMBER, TOO_LARGE, TOO_SMALL };

static enum outcome read_int(const char *text, int *result)
{
    bool negative = *text == '-';
    bool fits = true;
    int number = 0;                     /* always 0 or negative */

    if (*text == '-' || *text == '+') {
        text++;
    }
    if (*text == '\0') {
        return NOT_A_NUMBER;
    }
    for (; *text != '\0'; text++) {
        if (!isdigit((unsigned char)*text)) {
            return NOT_A_NUMBER;
        }

        int digit = *text - '0';

        if (number < (INT_MIN + digit) / 10) {
            fits = false;               /* go on: there could be a letter */
        } else {
            number = number * 10 - digit;
        }
    }
    if (!fits || (!negative && number == INT_MIN)) {
        return negative ? TOO_SMALL : TOO_LARGE;
    }
    *result = negative ? number : -number;
    return GOOD;
}

int main(void)
{
    char word[31] = "";

    while (scanf("%30s", word) == 1) {
        int number = 0;

        switch (read_int(word, &number)) {
        case GOOD:
            printf("%d\n", number);
            break;
        case NOT_A_NUMBER:
            printf("not a number\n");
            break;
        case TOO_LARGE:
            printf("too large\n");
            break;
        case TOO_SMALL:
            printf("too small\n");
            break;
        }
    }
    return 0;
}
```

```output for=ex4.c
42 -7 +5 007
42
-7
5
7
2147483647 2147483648
2147483647
too large
-2147483648 -2147483649
-2147483648
too small
-99999999999 12x - --5 99999999999x
too small
not a number
not a number
not a number
not a number
```

`-number` would be the next trap: for `INT_MIN`, it overflows. That is why this case is caught before.
:::
:::

::: challenge 5 Build the detective
Write `ex5.c`, a small model of the optimiser. It knows the variables `a` to `z`. At the beginning, each one can have any value of an `int`. Each line of the input is one of these:

| Line | What the detective learns or answers |
|---|---|
| `index i 4` | `i` was used as an index of an array with 4 elements: 0 to 3 |
| `shift n` | `n` was a number of places for an `int`: 0 to 31 |
| `less x 10` | the program is at a place where `x < 10` is true |
| `atleast x 5` | ... where `x >= 5` is true |
| `ask x 10` | is `x < 10`? Print `always`, `never` or `open` |

If something becomes impossible, because no value is left for a variable, print `never reached`, and end the program: this place in the program cannot be reached. For

```
ask i 4
index i 4
ask i 4
ask i 2
atleast i 3
ask i 3
less i 3
```

it prints

```
open
always
open
never
never reached
```

Print each answer as one line. The input is always well formed, and all numbers fit into an `int`. The array of `index` has at least one element.

::: hint
Two numbers are enough for each variable: the smallest and the largest possible value.
:::

::: hint
`x < limit` is always true if the *largest* value is less than `limit`, and never if the *smallest* one is not.
:::

::: hint
`less x N` makes the largest value at most `N - 1`. What happens for `N == INT_MIN`? A `long long` for the borders avoids the question.
:::

::: solution
```c file=ex5.c flags="-Wshadow -Wconversion" input="ask i 4\nindex i 4\nask i 4\nask i 2\natleast i 3\nask i 3\nless i 3\n"
#include <limits.h>
#include <stdio.h>
#include <string.h>

enum { LETTERS = 26 };

struct range {
    long long low;
    long long high;
};

/* Only values from low to high are still possible. */
static void narrow(struct range *r, long long low, long long high)
{
    r->low = low > r->low ? low : r->low;
    r->high = high < r->high ? high : r->high;
}

static const char *is_less(const struct range *r, long long limit)
{
    if (r->high < limit) {
        return "always";
    }
    if (r->low >= limit) {
        return "never";
    }
    return "open";
}

int main(void)
{
    struct range ranges[LETTERS];
    char what[10] = "";
    char name = 'a';

    for (int i = 0; i < LETTERS; i++) {
        ranges[i] = (struct range){INT_MIN, INT_MAX};
    }
    while (scanf("%9s %c", what, &name) == 2 && name >= 'a' && name <= 'z') {
        struct range *r = &ranges[name - 'a'];
        long long number = 0;

        if (strcmp(what, "shift") == 0) {
            narrow(r, 0, 31);
        } else if (scanf("%lld", &number) != 1) {
            break;
        } else if (strcmp(what, "index") == 0) {
            narrow(r, 0, number - 1);
        } else if (strcmp(what, "less") == 0) {
            narrow(r, INT_MIN, number - 1);
        } else if (strcmp(what, "atleast") == 0) {
            narrow(r, number, INT_MAX);
        } else if (strcmp(what, "ask") == 0) {
            printf("%s\n", is_less(r, number));
        }
        if (r->low > r->high) {
            printf("never reached\n");
            break;
        }
    }
    return 0;
}
```

```output for=ex5.c
ask i 4
open
index i 4
ask i 4
always
ask i 2
open
atleast i 3
ask i 3
never
less i 3
never reached
```

```output for=ex5.c input="shift n\nask n 32\nask n 0\nask m 0\n"
shift n
ask n 32
always
ask n 0
never
ask m 0
open
```

Try the door with it: `index i 4`, and then `ask i 5`. The answer is `always`: the condition `i <= 4` of the loop is always true, so the loop never ends by itself. This is how `return 0` disappeared. The real optimiser of GCC contains a part that does just this, *value range propagation*.
:::
:::

## Quiz [Core]

```quiz
Q: Why does `known(77)` return 1 with `-O2`?
- [ ] There happens to be a 77 behind the table :: Then it would also return 1 with `-O0`.
- [x] GCC concludes that the loop is always left before `i` becomes 4 :: Yes. The only way out before that is `return 1`.
- [ ] The optimiser has a mistake :: It has drawn the right conclusion from a wrong program.
why: `table[i]` tells the compiler that `i` is at most 3.

Q: Which line is *defined*, whatever `x` contains?
- [ ] `int y = x + 1;` with `int x` :: Not for `INT_MAX`.
- [x] `unsigned int y = x + 1;` with `unsigned int x` :: Yes. After the largest value comes 0.
- [ ] `int y = 100 / x;` with `int x` :: Not for 0.
why: Unsigned types go round, signed ones must not overflow.

Q: How do you check whether `a + b` fits into an `int`, if both are positive?
- [ ] `if (a + b > INT_MAX)` :: No `int` is ever larger than `INT_MAX`. This is always false.
- [ ] `if (a + b < a)` :: It comes too late, and the compiler may remove it.
- [x] `if (a > INT_MAX - b)` :: Yes. This subtraction cannot overflow.
why: Check whether there is room before you calculate.

Q: `p` points to an array of 10 elements. Which expression is already undefined, even without any access?
- [ ] `p + 10` :: The address one behind the end is allowed. Only reading there is not.
- [x] `p + 11` :: Yes. Even calculating this address is undefined.
- [ ] `p + 9` :: This is the last element.
why: Pointers may go up to one behind the end, and no further.

Q: A program shows the right result with `-O0`, and a wrong one with `-O2`. What do you do first?
- [ ] Deliver it with `-O0` :: Then the mistake is delivered with it.
- [ ] Report a bug in GCC :: This is very rarely the reason.
- [x] Build it with `-fsanitize=address,undefined` and run it, and then the normal program with Valgrind :: Yes. A difference between the levels nearly always means undefined behaviour.
why: The optimiser is only the one who makes the mistake visible.
```

## Summary [Core]

::: summary
- The compiler draws conclusions from the assumption that nothing undefined happens. They have an effect on the whole function.
- So reading one element too many can turn a check into "always true".
- Learn the usual cases: overflow, division, shifts, borders, lifetime, first values, overlapping areas.
- Check before the operation, with an expression that is itself always defined.
- If `-O0` and `-O2` give different results, search for undefined behaviour with the sanitizers.
- There is no harmless undefined behaviour, only some that has not been noticed yet.

| Question | Defined check |
|---|---|
| does `a + b` fit? (`b >= 0`) | `a <= INT_MAX - b` |
| does `a * b` fit? | calculate in `long long`, or `__builtin_mul_overflow` |
| may I divide? | `b != 0 && !(a == INT_MIN && b == -1)` |
| may I shift? | `n >= 0 && n < 32`, and an unsigned type |
| is there room for `n` more bytes, if `used` of `size` are full? | `n <= size - used` |
| the middle, for `0 <= a <= b` (exercise 1) | `a + (b - a) / 2` |
| areas may overlap | `memmove` |
:::

Everything in memory is made of bytes. But what do the bytes of a `double` or of a structure look like, and may one look at them at all? This is allowed, if you do it correctly. In the next chapter, you look behind the values.
