# What the optimiser may do

Somebody wants the program to wait for a moment. So this function lets the processor count up to one million:

```c file=delay.c part
void delay(void)
{
    for (int i = 0; i < 1000000; i++) {
    }
}
```

Now with `-O2`:

```console
$ gcc -std=c17 -O2 -S -masm=intel -fno-asynchronous-unwind-tables -o - delay.c | grep -A3 '^delay:'
delay:
	endbr64
	ret
	.size	delay, .-delay
```

`ret`, back at once. The loop is gone. (The command is the one from [the last chapter](09-01-how-a-compiler-works.md). `endbr64` is the protection that you know from there, and a line beginning with a point, such as `.size`, is no instruction but a note for the linker.) The compiler has asked itself: what does this function *do*? It counts, and nobody ever looks at the result. So it does nothing. And one can do nothing much faster.

Is it allowed to do that? Yes. And in this chapter, you learn exactly why. There is a contract between you and the compiler. Whoever knows it writes fast programs without tricks. Whoever does not know it writes programs that suddenly break with `-O2`.

::: goals
- Say what the compiler must keep, and what it may change as it likes
- Know which optimisations take place all the time
- Recognise the four typical cases in which something "disappears"
- Choose between `-O0`, `-Og`, `-O2` and others
:::

## The contract: as if [Core]

The C standard does not describe what a processor does. It describes an imaginary computer, the **abstract machine**. It works through your program line by line, exactly as you wrote it. No register, no cache, no shortcuts.

The real program does not have to do that. It only has to behave **as if** it did. This is called the **as-if rule**, and it is the whole contract:

> Everything that one can *observe from outside* must be the same. *How* it comes about is the compiler's business.

What counts as **observable behaviour**?

1. What the program writes into files and onto the screen, and in which order.
2. The interplay with the user: a question appears before the program waits for the answer.
3. Accesses to variables that are marked with the word `volatile`. (More about it below.)

And what does *not* belong to it?

- How long it takes.
- Which variables exist, and what is in them.
- How often a loop runs, and whether a function is really called.
- In which order things happen that one cannot distinguish from outside.
- How much memory is used.

Now the delay loop is clear. It prints nothing. That it *takes time* is not observable in the sense of the contract. So the empty function is a perfect translation.

```flow alt="The compiler wants to change something. Is the output the same on the abstract machine for every input without undefined behaviour? If yes, it may do it. If no, it must not."
The compiler wants to change something -> Can anybody see a difference from outside? -no-> It may do it [good]
Can anybody see a difference from outside? -yes-> Is there a difference only in runs with undefined behaviour? -yes-> It may do it, too. Nothing was promised there
Is there a difference only in runs with undefined behaviour? -no-> It must not do it [bad]
```

::: mental-model The menu and the kitchen
You order a menu: soup, main course, dessert. The menu says what comes to your table, and in which order. How the kitchen does it is up to the cook. They may prepare the dessert first, cook the potatoes for ten guests at once, or leave out washing a pan that nobody needs any more.

You will never notice, as long as what you ordered arrives. If you have to know what is happening in the kitchen, you must order it explicitly.

**Where this breaks down:** if you order something that is not on the menu, a cook asks what you mean. The compiler does not ask. If your program does something for which the standard makes no promise, you may get anything at all. This is called undefined behaviour.
:::

## What it does all day [Core]

A few of the most important optimisations. You will see them everywhere if you look at assembly:

| Name | What happens |
|---|---|
| constant folding | `60 * 60 * 24` becomes `86400` |
| keep in a register | a variable never appears in memory at all |
| inlining | the body of a small function is inserted in place of the call |
| dead code | what never runs is left out |
| dead stores | writing a value that nobody reads any more is left out |
| moving out of the loop | what is the same in each iteration is calculated once |
| cheaper operation | `x * 8` becomes a shift, and `x / 10` a multiplication |
| several at once | four or eight elements of an array with one instruction |

How far this goes is shown by a function that adds up the numbers from 1 to 100:

```c file=sum.c part
int sum(void)
{
    int total = 0;

    for (int i = 1; i <= 100; i++) {
        total += i;
    }
    return total;
}
```

```console continue
$ gcc -std=c17 -O2 -S -masm=intel -fno-asynchronous-unwind-tables -o - sum.c | grep -A3 '^sum:'
sum:
	endbr64
	mov	eax, 5050
	ret
```

No loop. The compiler has run it through in its head and written down the result.

(How can a division become a multiplication? Dividing by 10 is the same as multiplying by 1/10. For small numbers, `x * 6554 >> 16` does this, because 6554 / 65536 is about 1/10. GCC takes larger numbers for the factor and the shift, so that the result is exact for *every* `int`.)

What do you learn from it for your own style? **Write clearly, and leave the small tricks to the compiler.** `x << 3` in place of `x * 8` makes nothing faster, only harder to read. A variable with a good name costs nothing: it disappears. What the compiler *cannot* do is to replace your bad method with a good one. If your program goes through a whole sorted list to find one entry, the optimiser will not turn this into a search by halving.

Does it bring much? Here is a sum over ten million numbers, a hundred times. (The `^ round` changes the numbers a little in each round, so that the compiler cannot simply calculate one round and multiply by 100.)

```c file=speed.c part
#include <stdio.h>
#include <time.h>

enum { N = 10000000 };

static int numbers[N];

int main(void)
{
    long long total = 0;

    for (int i = 0; i < N; i++) {
        numbers[i] = i % 10;
    }

    clock_t start = clock();

    for (int round = 0; round < 100; round++) {
        for (int i = 0; i < N; i++) {
            total += numbers[i] ^ round;
        }
    }
    printf("%lld in %.2f s\n", total, (double)(clock() - start) / CLOCKS_PER_SEC);
    return 0;
}
```

```console continue varying-output timeout=60
$ gcc -std=c17 -O0 speed.c -o speed && ./speed
49628000000 in 0.89 s
$ gcc -std=c17 -O2 speed.c -o speed && ./speed
49628000000 in 0.13 s
```

The same source code and the same result. Only the kitchen has been reorganised.

```quiz
Q: The compiler removes a variable completely. Is this allowed?
- [ ] No, every variable must be somewhere in memory :: Only on the abstract machine. The real program has to do nothing but behave in the same way.
- [x] Yes, as long as the output of the program does not change :: Yes. Variables are not observable from outside.
- [ ] Only if it is not used :: It may be used, too. Its value may simply be in a register, or already have been calculated.
why: As if.
```

## Four things that disappear [Core]

Most surprises with `-O2` belong to one of these four groups.

### 1. Waiting without doing anything

The delay loop from above. If you want to wait, say so to somebody who knows the time: `nanosleep` on Linux, or a timer on a chip. Even if the loop were kept, its duration would be different on each computer.

### 2. Writing something that nobody reads

```c file=password.c part
#include <string.h>

void ask(char *text, size_t size);
void check(const char *text);

void login(void)
{
    char password[32];

    ask(password, sizeof password);
    check(password);
    memset(password, 0, sizeof password);       /* leave no traces */
}
```

If a program has a mistake that shows strangers a piece of its memory, they could find old passwords there. So a careful person wants to delete the password as soon as it is no longer needed. But after `memset`, nobody reads the array any more, and the function is at its end. A "dead store":

```console continue
$ gcc -std=c17 -O0 -S -o - password.c | grep -c memset
1
$ gcc -std=c17 -O2 -S -o - password.c | grep -c memset
0
```

With `-O0`, `memset` is called. With `-O2`, the word does not appear any more. (`grep -c` counts the lines that contain the word.) The password remains in memory, until something else happens to be written over it.

For this purpose, there are special functions, which the compiler must not remove, even if nobody reads the memory after that. In C23, it is `memset_explicit(password, 0, sizeof password);`. On Linux, you can already use `explicit_bzero(password, sizeof password);` from `string.h`. It does not belong to standard C, so compile with `-std=gnu17` in place of `-std=c17`.

### 3. Waiting for something that changes from outside

This program waits until an alarm goes off after one second. The operating system then calls `ring`, no matter where the program is at the moment. `signal(SIGALRM, ring);` says "if the alarm goes off, call `ring`", and `alarm(1);` sets it to one second. (More about it comes in [Signals](13-09-signals.md). These functions belong to Linux, and so the program needs `-std=gnu17`. Here, only the loop matters.)

```c file=alarm.c build-only std=gnu17
#include <signal.h>
#include <stdio.h>
#include <unistd.h>

static int done;

static void ring(int signal_number)
{
    (void)signal_number;
    done = 1;
}

int main(void)
{
    signal(SIGALRM, ring);
    alarm(1);
    while (!done) {
    }
    printf("ring!\n");
    return 0;
}
```

```console continue
$ gcc -std=gnu17 -O0 alarm.c -o alarm && timeout 3 ./alarm; echo "result $?"
ring!
result 0
$ gcc -std=gnu17 -O2 alarm.c -o alarm && timeout 3 ./alarm; echo "result $?"
result 124
```

(`timeout 3 ./alarm` runs the program, but at most 3 seconds, and `echo "result $?"` prints its exit status.) With `-O0`, it rings. With `-O2`, it hangs, and `timeout` ends it after three seconds (result 124). Why? The compiler looks at the loop, and thinks like this:

1. Nothing *in* the loop changes `done`.
2. So `done` has the same value in each round. It is enough to look at it once, before the loop.
3. If it is 0 then, the loop never ends.

So the program looks once, sees a 0, and never looks again. After one second, `ring` does store a 1 in `done`, but nobody notices.

Is the compiler allowed to do this? Yes. The standard says: if a function that is called from outside in this way changes a normal variable, the behaviour is undefined. So this program was wrong from the beginning, and with `-O0`, it worked only by luck.

For such a variable, one must tell the compiler the truth. With **`volatile`**, you say to it: "This variable can change without your seeing it. So really do each access, exactly as it is written."

So the line `static int done;` becomes:

```c part
static volatile sig_atomic_t done;
```

The type changes as well. `sig_atomic_t` is a whole-number type that the standard provides for exactly this purpose. Writing to it is never interrupted in the middle, so the loop cannot see a number that is only half written. Let us try it. (`sed` makes a copy of the file in which this one line is replaced.)

```console continue
$ sed 's/static int done;/static volatile sig_atomic_t done;/' alarm.c > alarm2.c
$ gcc -std=gnu17 -O2 alarm2.c -o alarm2 && timeout 3 ./alarm2; echo "result $?"
ring!
result 0
```

`volatile` is also important for programs on a chip, because there, the hardware changes certain places in memory by itself. It is *not* suitable for making threads work together. More about it in [Volatile](13-07-volatile.md).

### 4. Checks that "can never be true"

```c file=overflow-check.c broken
#include <limits.h>
#include <stdio.h>

static int add_hundred(int x)
{
    int sum = x + 100;

    if (sum < x) {
        printf("overflow! ");
        return INT_MAX;
    }
    return sum;
}

int main(void)
{
    int near_the_end = INT_MAX - 5;

    printf("%d\n", add_hundred(near_the_end));
    return 0;
}
```

```output for=overflow-check.c
overflow! 2147483647
```

```output for=overflow-check.c tool=O2
-2147483554
```

With `-O2`, the check is gone, and the result is a negative number: at the end of its range, the sum has jumped to the smallest `int`. (Without optimising, it seems to work, but that is luck as well.) The reasoning of the compiler: an overflow of `int` is undefined, so I may assume that it does not happen. Without an overflow, `sum` is always larger than `x`. So the condition is always false, and I can remove it.

This is the most important point of the whole chapter: **the compiler assumes that undefined behaviour does not occur, and draws conclusions from it.** It does not look for your mistakes in order to punish you. It simply believes you.

So check *before* the calculation, in a way that cannot overflow itself:

```c part
if (x > INT_MAX - 100) {
    return INT_MAX;
}
return x + 100;
```

## Which level? [Core]

| Option | What for |
|---|---|
| `-O0` | what you get if you write no option. Everything is as it was written. Good for debugging. |
| `-Og` | a bit of optimisation, but still easy to debug |
| `-O1` | the most important optimisations |
| `-O2` | the usual level for finished programs |
| `-O3` | even more, mostly for calculations with large arrays. Not always faster. |
| `-Os` | as small as possible. Popular in firmware. |

If you debug a program with `-O2`, the debugger jumps back and forth between the lines, and often says `<optimized out>`: the variable does not exist at this place any more. That is why one debugs with `-O0` or `-Og`.

But the finished program should be tested as it is delivered. So always run your tests twice, with `-O0` and with `-O2`. If they give different results, then there is nearly always undefined behaviour in your program, and only very rarely a mistake in the compiler. The tools of this book do exactly this with every example.

::: in-firmware Small, and yet not too clever
Firmware is mostly translated with `-Os`, because the flash memory is small. And there, the cases from above come up every day: waiting loops for a slow display, variables that are changed from outside by a button or a timer, and memory cells of the hardware that have to be written although nobody in the program reads them. That is why the rumour persists there that "optimisation breaks programs". Mostly, a `volatile` was missing. With it, one can optimise without fear.
:::

## Mistakes everyone makes [Core]

::: mistake "It works without -O2, so the compiler is broken"
```c file=uninitialised.c broken varying-output
#include <stdio.h>

static int find(const int list[], int count, int wanted)
{
    int place;

    for (int i = 0; i < count; i++) {
        if (list[i] == wanted) {
            place = i;
        }
    }
    return place;
}

int main(void)
{
    const int list[] = {4, 8, 15};

    printf("%d\n", find(list, 3, 15));
    printf("%d\n", find(list, 3, 99));
    return 0;
}
```

```output for=uninitialised.c
2
2
```

```output for=uninitialised.c tool=O2
2
0
```

**What you see:** 15 is at place 2, that is right. But 99 is not in the list at all, and yet there is an answer. Without optimisation, it is 2 again. With `-O2`, it is 0. (On your computer, it can be something else.)

**Why:** if nothing is found, `place` never gets a value. Without optimisation, the number from the call before happens to be still in its place on the stack. With optimisation, `place` is only in a register, and there, some other number happens to be, here a 0.

**Fixed:** `int place = -1;`

**How to avoid it:** if a program behaves differently with `-O2`, do not change the option, but look for the undefined behaviour. The sanitizers and Valgrind help with it.
:::

::: mistake Measuring something that is not there
Somebody wants to know how fast the computer divides, and measures the time before and after a call of this function:

```c file=benchmark.c part
void benchmark(void)
{
    for (int i = 1; i < 100000000; i++) {
        int rest = 1000000007 % i;

        rest = rest * 3;
    }
}
```

```console continue
$ gcc -std=c17 -O0 -S -masm=intel -o - benchmark.c | grep -c div
1
$ gcc -std=c17 -O2 -S -masm=intel -o - benchmark.c | grep -c div
0
```

**What you see:** with `-O2`, the measurement says that a hundred million divisions took 0.0 seconds. The assembly shows the reason. The instruction for a division has `div` in its name. With `-O0`, there is one line with it, and with `-O2`, there is none left.

**Why:** nobody uses the results. So nobody needs to calculate them.

**Fixed:** use the result: add everything up, and print the sum at the end.

**How to avoid it:** if a measurement is too good to be true, it is not true. Look at the assembly, or check whether twice the work takes twice as long.
:::

Some shorter ones:

- **`volatile` everywhere**, "to be on the safe side". It switches off optimisation for these variables and hides the real mistake.
- **Tricks in place of clear code.** `x >> 1` for `x / 2`, or one's own loop in place of `memcpy`. The compiler knows all of them, and often better ones.
- **Turning off optimisation for the finished program** because of an unexplained mistake. The mistake is still there. It only does not show at the moment.
- **`register`** in front of a variable. Compilers have been ignoring this wish for decades.

::: wondering
**Does optimisation change my results?** Not if the program has no undefined behaviour. For `double`, there is one exception: with `-ffast-math`, you allow the compiler to reorder calculations, and then the last digits can change. Without this option, it does not do so.

**Why is `-O2` not simply always on?** Translating takes longer, and debugging becomes harder. While writing, one wants it fast and simple.

**May the compiler reorder my `printf` calls?** No. Output is observable, and so is its order.
:::

::: tip Use it as a second reviewer
With `-O2`, GCC follows more thoroughly which values a variable can have at each place. So it finds unset variables, overflowing arrays and wrong `free` calls that it does not see with `-O0`. So compile with `-O2 -Wall -Wextra` from time to time, even if you use `-O0` for your daily work.
:::

::: bug-story "Not a bug"
In November 2002, somebody reported a serious problem to the developers of GCC. Their function deleted a password from memory with `memset` before it returned. But the finished program did not contain this `memset` any more. "Optimizer removes code necessary for security" is the title of the report, with the number 8537.

The answer: this is not a bug. The C standard says nothing about "deleting traces". It only knows observable behaviour, and an array that nobody reads any more is not part of it. The compiler had kept to the contract.

Formally, that was right. But for all those who write software for passwords and keys, it was a shock. How many programs believed that they had deleted their secrets, and had not? Since then, the case has had an entry of its own in the large catalogue of typical security flaws (CWE-14). Many projects built their own functions for deleting, for example with a `volatile` pointer, so that the compiler must really carry out each write. It took more than twenty years until the C standard itself got one: `memset_explicit`, in C23.
:::

## A look at the reasoning [Deeper]

The strangest effect comes from checks that are done too late:

```c file=too-late.c part
int first(const int *p)
{
    int value = *p;

    if (p == 0) {
        return -1;
    }
    return value;
}
```

```console continue
$ gcc -std=c17 -O2 -S -masm=intel -fno-asynchronous-unwind-tables -o - too-late.c | grep -A3 '^first:'
first:
	endbr64
	mov	eax, DWORD PTR [rdi]
	ret
```

`mov eax, DWORD PTR [rdi]` means: read the `int` at the address `p`. After that comes `ret` at once. There is no comparison and no jump. The check for `NULL` has disappeared. The chain of thought: in the first line, `*p` is read. If `p` were `NULL`, this would be undefined. So it is not `NULL`. So the check is unnecessary.

In 2009, this happened in the Linux kernel. It read something through a pointer and checked only afterwards whether the pointer was `NULL`. The compiler removed the check. In this special case, an attacker could arrange that there really was memory at the address 0, so that the kernel did not crash, but went on with the attacker's data. You met this story in [When C makes no promise](02-08-when-c-makes-no-promise.md). Since then, the kernel has been translated with `-fno-delete-null-pointer-checks`.

Such options change the contract: `-fwrapv` makes the overflow of `int` defined (it wraps round), and `-fno-strict-aliasing` switches off the assumption about types. Large old projects use them. For your own code, it is better to keep to the normal contract, because it is the only one that holds everywhere.

## The exact rules [Expert]

- The as-if rule is in section 5.1.2.3 of the standard: a compiler must reproduce only the observable behaviour of the abstract machine.
- If an execution of the program contains undefined behaviour, the standard makes no demands on it at all. According to the common reading, this also applies to what comes *before* the undefined operation. (For output that has already been given, C23 has clarified that it stays.)
- Accesses to a `volatile` variable happen strictly according to the rules of the abstract machine. What exactly "access" means is implementation-defined.
- If the compiler does not know the content of a function, for example because it is in another file, it must assume that this function reads and changes every variable that it can reach. So such variables must have their right values in memory before the call. With the option `-flto` (link-time optimisation), GCC looks into the other files of the program as well.
- A compiler may assume that a loop ends one day if it does nothing observable and its condition is not a constant. So it could even remove the waiting loop in `alarm.c` completely, and the program would print `ring!` at once. For C, GCC does not do this. It keeps the loop, and that is why the program hangs. (`while (1) { }` has a constant as its condition, and must never be removed.)
- With several threads, "observable" also includes the rules of the memory model. See [Threads](13-11-threads.md).

## Exercises [Core]

Save your answers in `my-work/09-02/`, and check them from there with
`python3 ../../tools/try.py 09-02 1`.

::: exercise 1 Predict, then change
What does this program print? And which of its lines will hardly leave a trace in the machine code with `-O2`?

```c file=ex1-start.c
#include <stdio.h>

int main(void)
{
    int a = 6;
    int b = a * 7;
    int unused = b * b;

    a = 100;
    for (int i = 0; i < 1000; i++) {
        unused++;
    }
    a = 5;
    printf("%d %d\n", a, b);
    return 0;
}
```

```output for=ex1-start.c predict
5 42
```

Save it as `ex1.c`. Remove everything that does not belong to the observable behaviour. In the end, only three statements should be left: a declaration of `b`, the `printf` (you may put a number directly into it), and `return 0;`.

::: hint
Go backwards from `printf`: which values does it need?
:::

::: hint
Is `a = 100` ever read?
:::

::: solution
```c file=ex1.c
#include <stdio.h>

int main(void)
{
    int b = 6 * 7;

    printf("%d %d\n", 5, b);
    return 0;
}
```

```output for=ex1.c
5 42
```

This is approximately what the compiler makes of it, too. It would even put the 42 there directly.
:::
:::

::: exercise 2 Complete the safe calculations
Complete three functions so that they recognise an overflow *before* it happens. None of them may contain undefined behaviour, whatever the parameters are. Save the program as `ex2.c`.

```c file=ex2-starter.c starter
#include <assert.h>
#include <limits.h>
#include <stdbool.h>
#include <stdio.h>

/* All three: store the result and return true, or return false in case of overflow. */
static bool add(int a, int b, int *result)
{
    /* your code here */
}

static bool negate(int a, int *result)
{
    /* your code here */
}

static bool divide(int a, int b, int *result)
{
    /* your code here: there are two cases in which it is not possible */
}

int main(void)
{
    int r = 0;

    assert(add(2, 3, &r) && r == 5);
    assert(add(INT_MAX, 0, &r) && r == INT_MAX);
    assert(!add(INT_MAX, 1, &r));
    assert(!add(INT_MIN, -1, &r));
    assert(add(INT_MIN, INT_MAX, &r) && r == -1);
    assert(negate(5, &r) && r == -5);
    assert(!negate(INT_MIN, &r));
    assert(divide(-7, 2, &r) && r == -3);
    assert(!divide(1, 0, &r));
    assert(!divide(INT_MIN, -1, &r));
    printf("All tests passed.\n");
    return 0;
}
```

::: hint
For `add`, treat positive and negative `b` separately. If `b > 0`: is `a > INT_MAX - b`?
:::

::: hint
There is one negative number more than there are positive ones. So `-INT_MIN` does not exist, and `INT_MIN / -1` would be `-INT_MIN` as well.
:::

::: solution
```c file=ex2.c
#include <assert.h>
#include <limits.h>
#include <stdbool.h>
#include <stdio.h>

/* All three: store the result and return true, or return false in case of overflow. */
static bool add(int a, int b, int *result)
{
    if ((b > 0 && a > INT_MAX - b) || (b < 0 && a < INT_MIN - b)) {
        return false;
    }
    *result = a + b;
    return true;
}

static bool negate(int a, int *result)
{
    if (a == INT_MIN) {
        return false;
    }
    *result = -a;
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

int main(void)
{
    int r = 0;

    assert(add(2, 3, &r) && r == 5);
    assert(add(INT_MAX, 0, &r) && r == INT_MAX);
    assert(!add(INT_MAX, 1, &r));
    assert(!add(INT_MIN, -1, &r));
    assert(add(INT_MIN, INT_MAX, &r) && r == -1);
    assert(negate(5, &r) && r == -5);
    assert(!negate(INT_MIN, &r));
    assert(divide(-7, 2, &r) && r == -3);
    assert(!divide(1, 0, &r));
    assert(!divide(INT_MIN, -1, &r));
    printf("All tests passed.\n");
    return 0;
}
```

```output for=ex2.c
All tests passed.
```

C23 brings `ckd_add` and its siblings for this in `stdckdint.h`. GCC has had `__builtin_add_overflow` for a long time.
:::
:::

::: exercise 3 Repair the average
With `-O0`, this program sometimes prints the right thing. It should print `average 20` and then `no values`, with *every* option. There are three cases of undefined behaviour in it. Save it as `ex3.c`, and translate it with `-O0`, `-O2` and the sanitizers.

```c file=ex3-starter.c starter
#include <stdio.h>

static int average(const int *values, int count)
{
    int first = values[0];
    int total;

    if (values == NULL || count == 0) {
        return -1;
    }
    for (int i = 1; i <= count; i++) {
        total += values[i];
    }
    return (first + total) / count;
}

int main(void)
{
    const int values[] = {10, 20, 30};
    int result = average(values, 3);

    printf("average %d\n", result);
    result = average(NULL, 0);
    if (result < 0) {
        printf("no values\n");
    }
    return 0;
}
```

::: hint
In which order do the check and the first access stand?
:::

::: hint
Which value does `total` have before the loop? And which element is the last one that is read?
:::

::: solution
```c file=ex3.c
#include <stdio.h>

static int average(const int *values, int count)
{
    int total = 0;

    if (values == NULL || count == 0) {
        return -1;
    }
    for (int i = 0; i < count; i++) {
        total += values[i];
    }
    return total / count;
}

int main(void)
{
    const int values[] = {10, 20, 30};
    int result = average(values, 3);

    printf("average %d\n", result);
    result = average(NULL, 0);
    if (result < 0) {
        printf("no values\n");
    }
    return 0;
}
```

```output for=ex3.c
average 20
no values
```

The access before the check, `total` without a start value, and the element `values[3]`.
:::
:::

::: exercise 4 From an empty file
Be the optimiser yourself. A tiny program for an imaginary machine consists of lines like these:

```
a = 5
b = 7
a = 9
print a
c = 3
```

Variables are single small letters. There is only the assignment of a whole number (it may be negative) and `print`. Write a program `ex4.c` that reads at most 100 such lines, until the end of the input, and prints only the assignments that are *needed*, and all the `print` lines, in the same order:

```
a = 9
print a
```

(`a = 5` is a dead store, because `a` is written again before it is read. `b` and `c` are never read.)

::: hint
Read each line with `fgets`. `sscanf(text, "print %c", &name) == 1` tells you whether it is a `print`, and `sscanf(text, "%c = %d", &name, &value) == 2` whether it is an assignment. Store everything in an array of structures first. Then go through it *backwards*. For each variable, remember whether its value will still be needed.
:::

::: hint
Backwards: with `print a`, `a` is needed. With `a = 5`: if `a` is needed, keep the line, and after that (that is, further up) `a` is not needed any more. If it is not needed, remove the line.
:::

::: solution
```c file=ex4.c input="a = 5\nb = 7\na = 9\nprint a\nc = 3\n"
#include <stdbool.h>
#include <stdio.h>

enum { MAX = 100, LETTERS = 26 };

struct line {
    bool is_print;
    bool keep;
    char name;
    int value;                  /* only for an assignment */
};

int main(void)
{
    struct line program[MAX] = {0};
    bool needed[LETTERS] = {false};
    char text[32] = "";
    int count = 0;

    while (count < MAX && fgets(text, sizeof text, stdin) != NULL) {
        struct line *l = &program[count];

        l->is_print = sscanf(text, "print %c", &l->name) == 1;
        if (!l->is_print && sscanf(text, "%c = %d", &l->name, &l->value) != 2) {
            return 1;
        }
        if (l->name < 'a' || l->name > 'z') {
            return 1;
        }
        count++;
    }

    for (int i = count - 1; i >= 0; i--) {
        int k = program[i].name - 'a';

        program[i].keep = program[i].is_print || needed[k];
        needed[k] = program[i].is_print;
    }

    for (int i = 0; i < count; i++) {
        if (program[i].keep && program[i].is_print) {
            printf("print %c\n", program[i].name);
        } else if (program[i].keep) {
            printf("%c = %d\n", program[i].name, program[i].value);
        }
    }
    return 0;
}
```

```output for=ex4.c
a = 5
b = 7
a = 9
print a
c = 3
a = 9
print a
```

```output for=ex4.c input="x = 1\nprint x\nprint x\nx = 2\nx = 3\nprint x\n"
x = 1
print x
print x
x = 2
x = 3
print x
x = 1
print x
print x
x = 3
print x
```

This is a real optimisation, and real compilers also do it backwards. It is called *liveness analysis*: at which places is a variable still "alive"? (The program relies on the small letters lying next to each other, as in ASCII.)
:::
:::

::: challenge 5 Folding with variables
Extend the machine from exercise 4: on the right of an assignment, there may now also be a sum of two operands, each of them a number or a variable:

```
a = 2
b = a + 3
c = b + b
print c
```

Your optimiser goes through the program *forwards*, and remembers which variables have a known value. If both operands are known, it calculates the result. After that, dead stores are removed as before. From the example, this remains:

```
c = 10
print c
```

There is one more instruction, `read a`: the value comes from outside, and is not known. `read` may never be removed (it is observable). Test with:

```
read a
b = 4
c = a + b
b = c + 1
print b
```

This must become

```
read a
c = a + 4
b = c + 1
print b
```

You may assume that there is exactly one space between the parts, that no variable is used before it has a value, and that no sum is too large for a `long`.

::: hint
A structure `struct operand { bool is_name; char name; long value; }`, and for a line: the kind (read, print, assign), the target, the number of operands, and two operands.
:::

::: hint
Forwards: replace each operand whose variable is known with its value. If all operands of an assignment are numbers, add them up into one, and remember the target as known. With `read` or an unknown result, the target becomes unknown. Backwards: a line that is kept also *needs* the variables on its right.
:::

::: solution
```c file=ex5.c input="read a\nb = 4\nc = a + b\nb = c + 1\nprint b\n"
#include <ctype.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { MAX = 100, LETTERS = 26 };
enum kind { KIND_READ, KIND_PRINT, KIND_ASSIGN };

struct operand {
    bool is_name;
    char name;
    long value;
};

struct line {
    enum kind kind;
    bool keep;
    char target;
    int operands;               /* 1 or 2 for an assignment */
    struct operand operand[2];
};

static bool parse_operand(const char *word, struct operand *o)
{
    char *end = NULL;

    if (islower((unsigned char)word[0]) && word[1] == '\0') {
        *o = (struct operand){.is_name = true, .name = word[0]};
        return true;
    }
    *o = (struct operand){.value = strtol(word, &end, 10)};
    return end != word && *end == '\0';
}

static bool parse_line(const char *text, struct line *l)
{
    char target[2] = "";
    char left[16] = "";
    char right[16] = "";

    *l = (struct line){0};
    if (sscanf(text, "read %1[a-z]", target) == 1) {
        l->kind = KIND_READ;
    } else if (sscanf(text, "print %1[a-z]", target) == 1) {
        l->kind = KIND_PRINT;
    } else {
        int found = sscanf(text, "%1[a-z] = %15s + %15s", target, left, right);

        if (found < 2) {
            return false;
        }
        l->kind = KIND_ASSIGN;
        l->operands = found - 1;
        if (!parse_operand(left, &l->operand[0])
            || (l->operands == 2 && !parse_operand(right, &l->operand[1]))) {
            return false;
        }
    }
    l->target = target[0];
    return true;
}

static void fold(struct line program[], int count)
{
    bool known[LETTERS] = {false};
    long value[LETTERS] = {0};

    for (int i = 0; i < count; i++) {
        struct line *l = &program[i];
        int t = l->target - 'a';
        bool all_numbers = true;

        if (l->kind == KIND_READ) {
            known[t] = false;
        }
        if (l->kind != KIND_ASSIGN) {
            continue;
        }
        for (int k = 0; k < l->operands; k++) {
            struct operand *o = &l->operand[k];

            if (o->is_name && known[o->name - 'a']) {
                *o = (struct operand){.value = value[o->name - 'a']};
            }
            all_numbers = all_numbers && !o->is_name;
        }
        if (all_numbers && l->operands == 2) {
            l->operand[0].value += l->operand[1].value;
            l->operands = 1;
        }
        known[t] = all_numbers;
        value[t] = l->operand[0].value;
    }
}

static void mark_needed(struct line program[], int count)
{
    bool needed[LETTERS] = {false};

    for (int i = count - 1; i >= 0; i--) {
        struct line *l = &program[i];
        int t = l->target - 'a';

        if (l->kind == KIND_PRINT) {
            l->keep = true;
            needed[t] = true;
            continue;
        }
        l->keep = l->kind == KIND_READ || needed[t];
        needed[t] = false;
        for (int k = 0; l->keep && k < l->operands; k++) {
            if (l->operand[k].is_name) {
                needed[l->operand[k].name - 'a'] = true;
            }
        }
    }
}

static void print_line(const struct line *l)
{
    if (l->kind != KIND_ASSIGN) {
        printf("%s %c\n", l->kind == KIND_READ ? "read" : "print", l->target);
        return;
    }
    printf("%c =", l->target);
    for (int k = 0; k < l->operands; k++) {
        printf("%s", k > 0 ? " + " : " ");
        if (l->operand[k].is_name) {
            printf("%c", l->operand[k].name);
        } else {
            printf("%ld", l->operand[k].value);
        }
    }
    printf("\n");
}

int main(void)
{
    static struct line program[MAX];
    char text[64] = "";
    int count = 0;

    while (count < MAX && fgets(text, sizeof text, stdin) != NULL) {
        if (!parse_line(text, &program[count])) {
            return 1;
        }
        count++;
    }
    fold(program, count);
    mark_needed(program, count);
    for (int i = 0; i < count; i++) {
        if (program[i].keep) {
            print_line(&program[i]);
        }
    }
    return 0;
}
```

```output for=ex5.c
read a
b = 4
c = a + b
b = c + 1
print b
read a
c = a + 4
b = c + 1
print b
```

```output for=ex5.c input="a = 2\nb = a + 3\nc = b + b\nprint c\n"
a = 2
b = a + 3
c = b + b
print c
c = 10
print c
```

Two simple passes, and yet, the first example shrinks to its result. GCC does the same thing with more than two hundred such passes, and one makes work for the next one: only because the values were put in did `a = 2` become a dead store.
:::
:::

## Quiz [Core]

```quiz
Q: What must the compiler keep?
- [ ] Every line of the source code :: Lines can be combined, moved or left out.
- [x] The observable behaviour, such as the output and its order :: Yes. This is the as-if rule.
- [ ] The running time :: On the contrary, it is supposed to become shorter.
why: The menu is fixed, and not the kitchen.

Q: Why may the compiler remove the check `if (x + 1 < x)` for an `int`?
- [ ] Because comparisons are slow :: This would not be a reason to change the behaviour.
- [ ] Because it is a bug in GCC :: It keeps to the contract.
- [x] Because it would be true only after an overflow, and an overflow is undefined :: Yes. The compiler may assume that it does not happen.
why: So check before the calculation, and not after it.

Q: A program works with `-O0` and crashes with `-O2`. What is the most likely reason?
- [ ] The optimiser is broken :: This happens, but very rarely.
- [x] Undefined behaviour in the program :: Yes. It was there before. It just did not show.
- [ ] `-O2` is only meant for large programs :: It is suitable for all programs.
why: The sanitizers are the next step.

Q: What does `volatile` say to the compiler?
- [ ] "Optimise this variable particularly well." :: On the contrary.
- [x] "Really do every access, because the value can change without your seeing it." :: Yes.
- [ ] "This variable is constant." :: That would be `const`.
why: For hardware registers and signals, and not as a cure-all.
```

## Summary [Core]

::: summary
- The standard describes an abstract machine. The real program only has to behave as if it were this machine.
- Observable are output, interaction, and accesses to `volatile`. Time, variables and steps are not.
- The compiler assumes that there is no undefined behaviour, and draws conclusions from this.
- What can disappear: empty waiting loops, writes that nobody reads, repeated reading of a variable, and checks that come only after the undefined behaviour.
- Write clearly. The small tricks are the compiler's job, and the right method is yours.
- Test with `-O0` and with `-O2`. Differences are nearly always undefined behaviour.

| To do this | Write this |
|---|---|
| debug | `-O0 -g` or `-Og -g` |
| finished program | `-O2` |
| small program | `-Os` |
| really read each time | `volatile` |
| delete secrets | `explicit_bzero`, C23: `memset_explicit` |
| check for overflow | `if (x > INT_MAX - 100)` before calculating |
:::

Now you know what happens between the source text and the assembly. But `gcc hello.c -o hello` does even more. Where does `printf` come from? What is in an `.o` file? And why are there mistakes that appear only when the compiler has long been finished? In the next chapter, you take the whole path apart, and look at the file after every single step.
