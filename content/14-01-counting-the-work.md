# Counting the work

A shop has a list of customer numbers. Each number should be there only once. Is any number in it twice, by mistake? The simplest way: compare each one with all that come after it.

```c file=pairs.c flags="-Wshadow -Wconversion"
#include <stdio.h>

/* Are two of the numbers equal? Counts the comparisons. */
static long long count_comparisons(const int *numbers, int n)
{
    long long comparisons = 0;

    for (int i = 0; i < n; i++) {
        for (int k = i + 1; k < n; k++) {
            comparisons++;
            if (numbers[i] == numbers[k]) {
                return comparisons;
            }
        }
    }
    return comparisons;
}

int main(void)
{
    static int numbers[10000];

    for (int i = 0; i < 10000; i++) {
        numbers[i] = i;                 /* no number is there twice */
    }
    for (int n = 10; n <= 10000; n *= 10) {
        printf("%6d customers: %10lld comparisons\n", n, count_comparisons(numbers, n));
    }
    return 0;
}
```

```output for=pairs.c
    10 customers:         45 comparisons
   100 customers:       4950 comparisons
  1000 customers:     499500 comparisons
 10000 customers:   49995000 comparisons
```

Read the lines one after the other. Each time, there are ten times as many customers. But there are about a *hundred* times as many comparisons.

A test with 100 customers takes no noticeable time. With a million customers, there would be 500 billion comparisons. Even if the processor makes a billion of them in a second, that takes more than eight minutes. Nothing in the program is wrong, and no tool will complain. The *method* does not fit large lists. This chapter shows how you can see that beforehand, without a computer.

::: goals
- Count the steps of a loop, and say how the number grows
- Read and write the notation O(n), O(n²), O(log n)
- Recognise hidden loops
- Say what a measurement can tell you, and what thinking can tell you
:::

## How does the work grow? [Core]

"How long does this program take?" is hard to answer. It depends on the processor, on the compiler and on the data. A better question is: **if there is twice as much data, how much more work is there?** The answer depends only on the method.

Here are four small functions. Each one only counts how often its loop runs. `n` is the amount of data:

```c file=growth.c flags="-Wshadow -Wconversion"
#include <stdio.h>

/* throws half of the data away each time */
static long long halving(int n)
{
    long long steps = 0;

    for (int left = n; left > 1; left /= 2) {
        steps++;
    }
    return steps;
}

/* looks at everything once */
static long long one_pass(int n)
{
    long long steps = 0;

    for (int i = 0; i < n; i++) {
        steps++;
    }
    return steps;
}

/* looks at everything once, and halves for each one */
static long long pass_and_halving(int n)
{
    long long steps = 0;

    for (int i = 0; i < n; i++) {
        steps += halving(n);
    }
    return steps;
}

/* looks at everything again for each one */
static long long each_with_each(int n)
{
    long long steps = 0;

    for (int i = 0; i < n; i++) {
        for (int k = 0; k < n; k++) {
            steps++;
        }
    }
    return steps;
}

int main(void)
{
    printf("%6s %8s %8s %13s %13s\n", "n", "halving", "one pass", "pass+halving", "each w. each");
    for (int n = 16; n <= 4096; n *= 4) {
        printf("%6d %8lld %8lld %13lld %13lld\n", n, halving(n), one_pass(n),
               pass_and_halving(n), each_with_each(n));
    }
    return 0;
}
```

```output for=growth.c
     n  halving one pass  pass+halving  each w. each
    16        4       16            64           256
    64        6       64           384          4096
   256        8      256          2048         65536
  1024       10     1024         10240       1048576
  4096       12     4096         49152      16777216
```

From line to line, `n` becomes four times as large. Look at what happens in each column:

- **Halving**: only 2 more steps each time. If the data becomes four times as much, one needs only two more halvings.
- **One pass**: four times as many steps. Work and data grow together.
- **Pass and halving**: a little more than four times as many. For each of the `n` elements, the halving is done once, so it is `n` times the first column.
- **Each with each**: *sixteen* times as many, so 4 times 4.

The first column has a name in mathematics. How often can one halve a number until 1 is left? This is its **logarithm**, more exactly the one to the base 2. For 1024, it is 10, and for a million about 20. You need nothing else about it.

## Big-O notation [Core]

For these four ways of growing, there is a short notation. One writes a large O, and in brackets how the work grows with the amount `n`. Each line of this table is called a **class**. Methods of the same class grow in the same way:

| Notation | Read | Example | With 1000 times as much data |
|---|---|---|---|
| O(1) | "constant" | `numbers[i]` | the same work |
| O(log n) | "logarithmic" | searching by halving | 10 steps more |
| O(n) | "linear" | finding the largest number | 1000 times as much |
| O(n log n) | "n log n" | good sorting methods, such as that of `qsort` | about 2000 times as much |
| O(n²) | "quadratic" | comparing each with each | 1,000,000 times as much |
| O(2ⁿ) | "exponential" | trying all combinations of n switches: each further switch doubles their number | hopeless |

This is called **Big-O notation**. The O stands for "order", so the order of growth.

Two things are left out on purpose:

1. **Constant factors.** Our first program compares each number only with the *later* ones, so half of all pairs. That is n · (n - 1) / 2 comparisons. One still writes O(n²). With ten times as much data, it is a hundred times as much work, with the half or without it.
2. **Everything that grows more slowly.** If a function first makes one pass and then compares each with each, that is n + n² steps. With a million, this is a million plus a million million. Nobody notices the first part. So it is O(n²).

So Big-O does not say how long something takes. It says what will happen when there is more data.

How large is the difference? Suppose that one step takes a millionth of a second:

| n | O(log n) | O(n) | O(n log n) | O(n²) |
|---|---|---|---|---|
| 1,000 | 0.00001 s | 0.001 s | 0.01 s | 1 s |
| 1,000,000 | 0.00002 s | 1 s | 20 s | 11.6 days |

::: mental-model Invitations to a party
You give a party with n guests.

- You announce the date once, on the radio: O(1).
- You ring up every guest: O(n).
- Every guest shakes hands with every other one: O(n²).

With 10 guests, nobody notices a difference. With 1000 guests, the announcement takes as long as before, and the handshakes last the whole night.

**Where this breaks down:** at a party, many pairs can shake hands at the same time. A simple program does one thing after the other.
:::

```quiz
Q: A function takes 2 ms for 1000 elements, and it is O(n²). How long does it take for 10,000, roughly?
- [ ] 20 ms :: That would be so with O(n).
- [x] 200 ms :: Yes. Ten times as much data, so a hundred times as much work.
- [ ] 2 ms :: That would be O(1).
why: With O(n²), square the factor by which the data has grown.
```

## Counting a loop [Core]

How do you find the class of a piece of code? Go from the inside outwards, and ask for each loop: how often does it run, depending on n?

| Code | Runs | Class |
|---|---|---|
| no loop | once | O(1) |
| `for (i = 0; i < 100; i++)` | always 100 times | O(1) |
| `for (i = 0; i < n; i++)` | n times | O(n) |
| two of them, one *after* the other | n + n | O(n) |
| two of them, one *inside* the other | n · n | O(n²) |
| `for (i = 1; i < n; i *= 2)` | log n times | O(log n) |
| `for (i = 0; i < n; i++)`, and inside it `for (k = 1; k < n; k *= 2)` | n · log n | O(n log n) |

One after the other: **add**. One inside the other: **multiply**. (In the row with `i *= 2`, the number doubles from 1 up to n. This takes as many steps as halving from n down to 1.)

### Hidden loops

It is easy to overlook a loop that is inside a *function*. `strlen` walks through the whole text. So this harmless line contains two loops, one inside the other:

```c
for (size_t i = 0; i < strlen(text); i++) {     /* BROKEN for long texts */
```

The condition is checked before every round, and each time `strlen` goes to the end of the text. So it is O(n²). With 100 characters, nobody notices. With a file of 10 MB, the program seems to hang. The repair is one line: calculate the length once, before the loop. (An optimiser *may* do that for you if nothing in the loop changes the text. Do not count on it.)

These functions of the library contain a loop over all elements: `strlen`, `strcpy`, `strcat`, `strcmp`, `strstr`, `memcpy`, `memset`, `memmove`. `qsort` is usually O(n log n), and `bsearch` is O(log n). In case of doubt, ask: "can it know the answer without looking at everything?"

::: bug-story Five minutes in nine instructions
In 2019, the developer Bruce Dawson noticed that his very fast Windows computer sometimes stood still for minutes. Programs did not start, and others did not react. He recorded what the computer was doing at such a moment.

He found a system program that checks a database in which Windows keeps information about the computer. While it is checking, it locks the database, and every program that wants to read something there has to wait, also some that are just starting. The check itself was a loop of only nine machine instructions. And the number of its rounds grew with the *square* of the size of the database. On a normal computer, this took a fraction of a second. But on the computers of his company, the database had grown to more than a gigabyte. So the check took five minutes, on one of them even ten. And it was started once an hour.

Dawson gave a rule for that, half as a joke. He calls O(n²) the "sweet spot" of bad methods: fast enough to be delivered to customers, but slow enough to make everything collapse there. With an even worse method, somebody would have noticed it in the first test.
:::

## Best, worst and average [Core]

The function at the beginning stops as soon as it finds two equal numbers. If the first two are equal, it needs *one* comparison, even with a million customers. So the work also depends on what the data looks like:

- the **best case**: the first two are equal. O(1).
- the **worst case**: no two are equal. O(n²).
- the **average case**: somewhere between them. For this, one has to know what is usual.

If somebody says "this method is O(n²)" and nothing else, they usually mean the worst case. For good reason: whoever writes a program for a brake or a heart monitor must know the longest time, and not the usual one. And data from strangers may have been chosen on purpose so that the worst case occurs, in order to bring a server to a standstill.

There is one more kind of cost: *memory*. A function that needs a copy of all data needs O(n) additional memory. One that manages with a few variables needs O(1).

## Doing it better [Core]

Back to the customers. Can one find equal numbers without comparing each with each? Yes, if the list is *sorted*. Then equal ones stand next to each other, and one pass is enough:

```c file=sorted.c flags="-Wshadow -Wconversion" sanitize-off="AddressSanitizer brings its own qsort, which needs another number of comparisons"
#include <stdio.h>
#include <stdlib.h>

static long long comparisons = 0;

static int compare(const void *a, const void *b)
{
    int x = *(const int *)a;
    int y = *(const int *)b;

    comparisons++;
    return (x > y) - (x < y);
}

int main(void)
{
    static int numbers[10000];

    for (int n = 10; n <= 10000; n *= 10) {
        for (int i = 0; i < n; i++) {
            numbers[i] = (i * 7919) % n;    /* mixed, but no number twice */
        }
        comparisons = 0;
        qsort(numbers, (size_t)n, sizeof numbers[0], compare);
        for (int i = 1; i < n; i++) {
            comparisons++;
            if (numbers[i] == numbers[i - 1]) {
                printf("%d is there twice\n", numbers[i]);
            }
        }
        printf("%6d customers: %10lld comparisons\n", n, comparisons);
    }
    return 0;
}
```

```output for=sorted.c
    10 customers:         30 comparisons
   100 customers:        637 comparisons
  1000 customers:       9414 comparisons
 10000 customers:     131145 comparisons
```

The simple sorting methods that you have written so far compare each with each, so they are O(n²). `qsort` uses a better one, and is O(n log n). (How that works is the topic of a chapter of its own.) The pass after it is O(n). Together, this is O(n log n). For 10,000 customers, it needs far less than a hundredth of the comparisons. And for 10 customers? There, it hardly makes a difference.

In this part, you will meet several ways of *storing* data so that a question can be answered quickly: one of them, the hash table, finds an entry in O(1) on average. Choosing the way of storing decides more about speed than any cleverness in the loop.

## Thinking or measuring? [Core]

Both. They answer different questions.

```c file=measure.c varying-output flags="-Wshadow -Wconversion" timeout=30
#include <stdio.h>
#include <time.h>

static int numbers[8000];

static int count_equal_pairs(int n)
{
    int pairs = 0;

    for (int i = 0; i < n; i++) {
        for (int k = i + 1; k < n; k++) {
            pairs += numbers[i] == numbers[k];
        }
    }
    return pairs;
}

int main(void)
{
    int pairs = 0;

    for (int n = 1000; n <= 8000; n *= 2) {
        clock_t start = clock();

        pairs += count_equal_pairs(n);

        double ms = 1000.0 * (double)(clock() - start) / CLOCKS_PER_SEC;

        printf("%5d: %7.2f ms\n", n, ms);
    }
    return pairs == 0;
}
```

```output for=measure.c
 1000:    0.60 ms
 2000:    2.02 ms
 4000:    7.82 ms
 8000:   32.76 ms
```

From line to line, `n` doubles, and the time becomes about four times as long. So the measurement confirms what the two loops say: O(n²). Your numbers will be different ones, but not the factor 4. This is a good test for every function whose class you do not know: **double the data, and look at the factor.** 2 means O(n), a little more than 2 means O(n log n), 4 means O(n²), and hardly any change means O(log n) or O(1).

::: tip The doubling test
Time for n, time for 2n, divide. It takes two minutes, needs no theory, and also works with a program of which you do not have the source code. Take amounts for which the program runs at least a tenth of a second. Shorter times vary too much.
:::

| | Thinking (Big-O) | Measuring |
|---|---|---|
| answers | "what happens with much more data?" | "how long does it take here and now?" |
| needs | only the source code | a computer and realistic data |
| does not see | the constant factor, the cache | the amount of data that you did not try |

That the constant factor is left out is sometimes important. Suppose that one method needs 100 · n steps, and another one n · n. The first is O(n), and the second O(n²). But as long as there are fewer than 100 elements, the second one is faster. And walking through an array is much faster than following pointers through the memory, although both are O(n). You know the reason from [Virtual memory and cache](07-08-virtual-memory-and-cache.md).

```flow alt="How much data will there be at most? If a few hundred: take the simplest method. If more: is the class better than O of n squared? If no, look for another method. If yes: does a measurement with realistic data show that it is fast enough? If yes, done. If no, improve it."
Will there always be only a few hundred? -yes-> Take the simplest method [good]
Will there always be only a few hundred? -no-> Is it O(n²) or worse? -yes-> Look for another method [bad]
Is it O(n²) or worse? -no-> Measure with realistic data: fast enough? -yes-> Done [good]
Measure with realistic data: fast enough? -no-> Improve the place where the time is spent
```

::: in-firmware Few elements, but a fixed deadline
On a small chip, n is mostly small: 8 sensors, 32 tasks, 100 readings. So a simple O(n) or even O(n²) is often right there, because the code is short and easy to check. But another question becomes important: what is the *longest* time? An interrupt function that is finished in 5 microseconds nearly always, but sometimes needs 500, can miss a deadline. That is why methods with a constant time, such as the ring buffer, are so popular in firmware.
:::

## Mistakes everyone makes [Core]

::: mistake Testing with little data only
**What you see:** all tests pass, in no time. At the customer's, the program "hangs".

**Why:** with 100 elements, even O(n²) is only 10,000 steps. The class of a method does not show with small amounts.

**How to avoid it:** for each function that works on a list, have one test with 100 times as much data as you expect. And do the doubling test: time for n, time for 2n.
:::

::: mistake Improving the wrong place
Somebody replaces `i / 2` by `i >> 1` in a loop, and writes the inner part anew in three evenings.

**What you see:** the program is a tenth faster. With twice as much data, it is slow again.

**Why:** the class has remained O(n²). Work on the inside of a loop changes only the constant factor.

**How to avoid it:** first ask for a better method. Only when the class is right is it worth looking at the single steps, and only where a measurement shows that the time is spent.
:::

Some shorter ones:

- **"Two loops, so O(n²)."** Only if one is *inside* the other, and if both depend on n.
- **"O(n) is always faster than O(n²)."** Only from a certain amount on.
- **`strcat` in a loop.** It looks for the end of the text again each time. Remember the end yourself.
- **Several amounts mixed up.** There may be two amounts, for example `m` words and a list of `n` names. Looking for each word in the whole list is O(m · n). One pass through both is O(n + m).

::: wondering
**Do I have to calculate the number of steps exactly?** No. It is enough to see which loops are inside which others, and how often each one runs.

**Is O(log n) really almost as good as O(1)?** In practice, yes. For a thousand million elements, the logarithm is 30.

**Where does the base of the logarithm go?** To another base, the logarithm is only multiplied by a constant factor, and constant factors are left out. That is why one simply writes O(log n).
:::

## The exact definition [Expert]

- A function f(n) is O(g(n)) if there are two constants c and n₀ such that f(n) ≤ c · g(n) for all n ≥ n₀. So "from some point on, it is at most a fixed multiple of g".
- Strictly speaking, this is only an *upper* limit. A function that is O(n) is also O(n²). For "grows exactly like", there is Θ(n), "theta", and for a lower limit Ω(n), "omega". In everyday language, O is used for all three.
- Sorting by comparing cannot be better than O(n log n) in the worst case. This has been proved. With n elements, there are n · (n-1) · ... · 1 possible orders. Each comparison can at best rule out half of them, and so many halvings are needed until one is left that their number grows like n log n.
- The C standard makes no promises about the class of `qsort` and `bsearch`, in spite of their names.
- In this chapter, each operation counts as one step. With very large numbers, for example `_BitInt(4096)`, this is no longer true: there, a multiplication itself takes longer the more bits there are.

## Exercises [Core]

Save your answers in `my-work/14-01/`, and check them from there with
`python3 ../../tools/try.py 14-01 1`.

::: exercise 1 Predict, then halve the work
What does this program print? Think, and do not count on your fingers.

```c file=ex1-start.c
#include <stdio.h>

int main(void)
{
    int n = 100;
    int steps = 0;

    for (int i = 0; i < n; i++) {
        for (int k = 0; k < n; k++) {
            steps++;
        }
    }
    for (int i = 1; i < n; i *= 2) {
        steps++;
    }
    printf("%d\n", steps);
    return 0;
}
```

```output for=ex1-start.c predict
10007
```

Now change the inner loop so that each pair is counted only once, and no number is paired with itself: 0 with 1, 0 with 2, ..., but not 1 with 0 and not 1 with 1. The program should print 4957. Save it as `ex1.c`.

::: hint
The second part: 1, 2, 4, 8, 16, 32, 64. After that, it is 128, and the loop ends.
:::

::: hint
Where must `k` begin?
:::

::: solution
```c file=ex1.c flags="-Wshadow -Wconversion"
#include <stdio.h>

int main(void)
{
    int n = 100;
    int steps = 0;

    for (int i = 0; i < n; i++) {
        for (int k = i + 1; k < n; k++) {
            steps++;
        }
    }
    for (int i = 1; i < n; i *= 2) {
        steps++;
    }
    printf("%d\n", steps);
    return 0;
}
```

```output for=ex1.c
4957
```

100 · 99 / 2 = 4950, and 7 more. It is only half as much work, but the class is the same: O(n²).
:::
:::

::: exercise 2 Two sorted lists
Two lists are sorted. How many numbers are in both? (No list contains a number twice.) `count_common` should find that in *one* pass through both lists together, so in O(n + m). Complete the loop. `steps` counts the rounds. Save it as `ex2.c`.

```c file=ex2-starter.c starter
#include <stdio.h>

static int count_common(const int *a, int n, const int *b, int m, int *steps)
{
    int common = 0;
    int i = 0;
    int k = 0;

    while (i < n && k < m) {
        (*steps)++;
        /* your code here: compare a[i] and b[k], and move on */
        (void)a;
        (void)b;
        break;
    }
    return common;
}

int main(void)
{
    int a[] = {2, 3, 5, 8, 13, 21};
    int b[] = {1, 2, 3, 4, 5, 6, 7, 8};
    int steps = 0;
    int common = count_common(a, 6, b, 8, &steps);

    printf("%d common, %d steps\n", common, steps);
    return 0;
}
```

It should print `4 common, 8 steps`.

::: hint
Lay a finger on the first number of each list. Which finger may move on if the numbers are different? And which ones if they are equal?
:::

::: solution
```c file=ex2.c flags="-Wshadow -Wconversion"
#include <stdio.h>

static int count_common(const int *a, int n, const int *b, int m, int *steps)
{
    int common = 0;
    int i = 0;
    int k = 0;

    while (i < n && k < m) {
        (*steps)++;
        if (a[i] < b[k]) {
            i++;
        } else if (a[i] > b[k]) {
            k++;
        } else {
            common++;
            i++;
            k++;
        }
    }
    return common;
}

int main(void)
{
    int a[] = {2, 3, 5, 8, 13, 21};
    int b[] = {1, 2, 3, 4, 5, 6, 7, 8};
    int steps = 0;
    int common = count_common(a, 6, b, 8, &steps);

    printf("%d common, %d steps\n", common, steps);
    return 0;
}
```

```output for=ex2.c
4 common, 8 steps
```

In each round, at least one finger moves on, and none ever goes back. So there are at most n + m rounds. Comparing each with each would have been up to 48.
:::
:::

::: exercise 3 The slow text
This program builds a text out of 1000 letters. `steps` counts how many characters it looks at. It should be no more than 1000, but it is about half a million. Find the hidden loop, and repair `add_letter` and its caller. Save it as `ex3.c`.

```c file=ex3-starter.c starter
#include <stdio.h>

static long steps = 0;

/* Appends one letter to the text. */
static void add_letter(char *text, char letter)
{
    char *end = text;

    while (*end != '\0') {
        end++;
        steps++;
    }
    end[0] = letter;
    end[1] = '\0';
}

int main(void)
{
    static char text[1001] = "";

    for (int i = 0; i < 1000; i++) {
        add_letter(text, (char)('a' + i % 26));
    }
    printf("%.10s..., %s\n", text, steps <= 1000 ? "fast" : "slow");
    return 0;
}
```

It should print `abcdefghij..., fast`.

::: hint
Who already knows where the text ends?
:::

::: hint
Let the function return the address of the new end, and hand it over at the next call.
:::

::: solution
```c file=ex3.c flags="-Wshadow -Wconversion"
#include <stdio.h>

static long steps = 0;

/* Appends one letter at the end of a text. Returns the new end. */
static char *add_letter(char *end, char letter)
{
    steps++;
    end[0] = letter;
    end[1] = '\0';
    return end + 1;
}

int main(void)
{
    static char text[1001] = "";
    char *end = text;

    for (int i = 0; i < 1000; i++) {
        end = add_letter(end, (char)('a' + i % 26));
    }
    printf("%.10s..., %s\n", text, steps <= 1000 ? "fast" : "slow");
    return 0;
}
```

```output for=ex3.c
abcdefghij..., fast
```

The old function walked through the whole text each time: 0 + 1 + 2 + ... + 999 steps, so O(n²) for building it. `strcat` does the same.
:::
:::

::: exercise 4 From an empty file
Write `ex4.c`, which estimates times. Each line of the input has the form

```
CLASS N MILLISECONDS M
```

It means: for N elements, somebody has measured this time, and the method has this class. How long does it take for M elements? The classes are `1`, `log`, `n`, `nlog`, `n2` and `n3` (three loops inside each other). For the input

```
n 1000 5 4000
n2 1000 5 4000
log 1024 10 1048576
nlog 1024 10 2048
1 10 3 1000000
fast 1 1 1
```

it prints

```
20.0 ms
80.0 ms
20.0 ms
22.0 ms
3.0 ms
unknown class
```

For the known classes, N and M are at least 2. All numbers may have a decimal point.

::: hint
For each class, write a function that gives the number of steps for n. The new time is the old one, times steps(M), divided by steps(N).
:::

::: hint
`log2` is in `math.h`. Do not forget `-lm`.
:::

::: solution
```c file=ex4.c flags="-Wshadow -Wconversion -lm" input="n 1000 5 4000\nn2 1000 5 4000\nlog 1024 10 1048576\nnlog 1024 10 2048\n1 10 3 1000000\nfast 1 1 1\n"
#include <math.h>
#include <stdio.h>
#include <string.h>

/* The number of steps for n elements, or 0 if the class is unknown. */
static double steps(const char *class_name, double n)
{
    if (strcmp(class_name, "1") == 0) {
        return 1.0;
    }
    if (strcmp(class_name, "log") == 0) {
        return log2(n);
    }
    if (strcmp(class_name, "n") == 0) {
        return n;
    }
    if (strcmp(class_name, "nlog") == 0) {
        return n * log2(n);
    }
    if (strcmp(class_name, "n2") == 0) {
        return n * n;
    }
    if (strcmp(class_name, "n3") == 0) {
        return n * n * n;
    }
    return 0.0;
}

int main(void)
{
    char class_name[20] = "";
    double n = 0.0;
    double ms = 0.0;
    double m = 0.0;

    while (scanf("%19s %lf %lf %lf", class_name, &n, &ms, &m) == 4) {
        double before = steps(class_name, n);

        if (before == 0.0) {
            printf("unknown class\n");
        } else {
            printf("%.1f ms\n", ms * steps(class_name, m) / before);
        }
    }
    return 0;
}
```

```output for=ex4.c
n 1000 5 4000
20.0 ms
n2 1000 5 4000
80.0 ms
log 1024 10 1048576
20.0 ms
nlog 1024 10 2048
22.0 ms
1 10 3 1000000
3.0 ms
fast 1 1 1
unknown class
```

```output for=ex4.c input="n3 100 1 1000\nn2 7000 42 1000000\n"
n3 100 1 1000
1000.0 ms
n2 7000 42 1000000
857142.9 ms
```

In the last line, 42 ms become more than 14 minutes. Such an estimate takes ten seconds, and it can save a lot of trouble.
:::
:::

::: challenge 5 Two numbers with a given sum
Write `ex5.c`. It reads a wanted sum, then the number of values `n` (at most 100,000), and then `n` whole numbers from smallest to largest. It prints two of them that have the wanted sum, first the smaller one, or `none`. If there are several pairs, it takes the one with the smallest first number. The two must stand at different places in the list.

Comparing each with each would take 5 billion steps for 100,000 numbers. Your program must manage with one pass. Memory is needed only for the list. For the input `10 6  1 3 4 7 8 12`, it prints `3 7`. If the numbers are not in order, the program ends with the exit status 1.

::: hint
Begin with one finger at the *smallest* number and one at the *largest*. What does it mean if their sum is too large? Which finger can move then?
:::

::: hint
If the sum is too large, the largest number cannot belong to any pair with the numbers that are left. If it is too small, the smallest one cannot.
:::

::: solution
```c file=ex5.c flags="-Wshadow -Wconversion" input="10 6  1 3 4 7 8 12\n"
#include <stdio.h>

enum { MAX = 100000 };

int main(void)
{
    static int numbers[MAX];
    long long wanted = 0;
    int n = 0;

    if (scanf("%lld %d", &wanted, &n) != 2 || n < 0 || n > MAX) {
        return 1;
    }
    for (int i = 0; i < n; i++) {
        if (scanf("%d", &numbers[i]) != 1 || (i > 0 && numbers[i] < numbers[i - 1])) {
            return 1;
        }
    }

    int low = 0;
    int high = n - 1;

    while (low < high) {
        long long sum = (long long)numbers[low] + numbers[high];

        if (sum == wanted) {
            printf("%d %d\n", numbers[low], numbers[high]);
            return 0;
        }
        if (sum < wanted) {
            low++;
        } else {
            high--;
        }
    }
    printf("none\n");
    return 0;
}
```

```output for=ex5.c
10 6  1 3 4 7 8 12
3 7
```

```output for=ex5.c input="8 5  1 2 4 9 11\n"
8 5  1 2 4 9 11
none
```

```output for=ex5.c input="8 5  1 4 4 9 11\n"
8 5  1 4 4 9 11
4 4
```

```output for=ex5.c input="8 3  1 9 2\n" exit=1
8 3  1 9 2
```

The order of the list saves the work. In the second example, 4 + 4 would be 8, but there is only one 4. This way of using two fingers is called the *two-pointer technique*. You will meet it again with sorting.
:::
:::

## Quiz [Core]

```quiz
Q: One loop runs over n elements. After it, a second loop runs over the same n elements. Which class?
- [x] O(n) :: Yes. n + n is 2n, and constant factors are left out.
- [ ] O(n²) :: Only if one loop is inside the other.
- [ ] O(log n) :: Nothing is halved here.
why: One after the other: add. One inside the other: multiply.

Q: You double the data, and the time becomes four times as long. What do you conclude?
- [ ] O(n) :: Then the time would only double.
- [ ] O(4n) :: Constant factors are not written, and this would be O(n).
- [x] O(n²) :: Yes. 2 times 2 is 4.
why: The factor when doubling is the simplest test for the class.

Q: Which statement about O(n²) is true?
- [ ] It is always slow :: With 20 elements, these are 400 steps. Nobody notices them.
- [x] With enough data, it becomes slower than every method with O(n log n) :: Yes. From some amount on, the class decides.
- [ ] It takes n² microseconds :: Big-O contains no time at all.
why: Big-O is a statement about growth.

Q: `for (i = 0; i < strlen(s); i++)` What is the problem with a long text?
- [ ] `strlen` may return a wrong value :: It is right each time.
- [ ] `i` can overflow :: Not with `size_t`.
- [x] `strlen` walks through the whole text in every round :: Yes. A hidden loop inside a loop, so O(n²).
why: Look into the functions that you call in a loop.

Q: What can only a measurement tell you?
- [ ] what happens with a thousand times as much data :: For this, thinking is better, because you cannot try everything.
- [x] whether the program is fast enough on this computer with this data :: Yes. Constant factors and the cache are not in the notation.
- [ ] which loops are inside which others :: You see that in the source code.
why: Thinking gives the growth, and measuring the size.
```

## Summary [Core]

::: summary
- Ask how the work grows if the data doubles. This depends on the method, and not on the computer.
- Big-O leaves out constant factors and everything that grows more slowly.
- Loops one after the other: add. Loops inside each other: multiply. Look for hidden loops in functions.
- If nothing else is said, the worst case is meant.
- First choose the right method, then measure, and only then improve details.

| Class | If the data doubles, the time is |
|---|---|
| O(1) | the same |
| O(log n) | one step longer |
| O(n) | twice as long |
| O(n log n) | a little more than twice as long |
| O(n²) | four times as long |
:::

With this measure, you can now compare ways of storing data. The next chapter begins with the one that you already know best: the array that grows. Why does one double its size, and not simply add ten places each time?
