# Searching

In the 1980s, Jon Bentley gave courses for professional programmers. He explained the binary search to them: look into the middle of a sorted list, and throw away one half. Then he asked them to write it down as a program, and gave them several hours.

The result: about nine out of ten programs contained a mistake. Some did not run properly at all. Others gave a wrong answer in rare cases, at the borders.

Bentley wrote about it in a famous book, and developed a correct version there, step by step, with a proof. About twenty years later, somebody noticed that his version had a mistake as well. For very large arrays, it calculated a negative place.

So the binary search sounds easy, and hardly anybody writes it correctly. In this chapter, you learn a way of thinking with which it becomes right at the first attempt. And you learn that "find" is often not even the right question.

::: goals
- Write a binary search that is right at both ends
- Explain the overflow in the middle, and avoid it
- Find the *first* place that fits, and not only some place
- Use the idea without any array
- Decide between searching linearly, in a sorted array, and in other ways
:::

## Looking at each one [Core]

The **linear search** goes through all elements, one after the other. It is O(n), and it has two great advantages: the data need not be sorted, and nobody makes a mistake with it.

```c
for (size_t i = 0; i < n; i++) {
    if (items[i] == wanted) {
        return i;
    }
}
return n;                       /* not found */
```

For a few dozen elements, it is the *fastest* method of all. The processor reads the array from front to back, everything is already in the cache, and there is hardly anything to calculate. Even for a few hundred, it is good enough in most cases. So do not sort anything if you only want to search it once: sorting is O(n log n), and looking through it once is only O(n).

One question has to be decided for every search function: what does it return if nothing was found? Here, it is `n`, a place that does not exist. Others return -1, `NULL`, or a `bool`. All are right, if it is written in the header, and the caller checks it.

## The binary search, with a promise [Core]

Now for sorted data. The secret is not in the code, but in a sentence that one decides on *before* writing. We use two places, `low` and `high`, and promise:

> If the wanted value is in the array, then it is at a place from `low` up to, but **not including**, `high`.

Such a sentence, which is true before and after every round of a loop, is called an **invariant**. You know the word from [Assertions and logging](12-04-assertions-and-logging.md). All decisions follow from it:

| Question | Answer from the promise |
|---|---|
| Where do we begin? | `low = 0`, `high = n`. Then the promise contains all places. |
| How long do we go on? | while `low < high`. Otherwise, there is no place left. |
| The middle is too small. | Everything up to `middle` is ruled out, so `low = middle + 1`. |
| The middle is too large. | `middle` and everything behind it is ruled out, so `high = middle`. |

```c file=binary.c flags="-Wshadow -Wconversion"
#include <stdio.h>

/* The place of the value in the sorted array, or n if it is not there. */
static size_t find(const int *items, size_t n, int wanted)
{
    size_t low = 0;
    size_t high = n;

    while (low < high) {
        size_t middle = low + (high - low) / 2;

        if (items[middle] < wanted) {
            low = middle + 1;
        } else if (items[middle] > wanted) {
            high = middle;
        } else {
            return middle;
        }
    }
    return n;
}

int main(void)
{
    const int items[] = {2, 3, 5, 7, 11, 13, 17};

    for (int wanted = 0; wanted <= 18; wanted++) {
        size_t place = find(items, 7, wanted);

        if (place < 7) {
            printf("%d at %zu, ", wanted, place);
        }
    }
    printf("empty: %zu\n", find(items, 0, 5));
    return 0;
}
```

```output for=binary.c
2 at 0, 3 at 1, 5 at 2, 7 at 3, 11 at 4, 13 at 5, 17 at 6, empty: 0
```

`high = middle`, but `low = middle + 1`: this looks unequal, and many people "correct" it. But `high` is the first place that no longer belongs to it, and `low` the first one that still does. So it must be unequal. If one writes `low = middle`, the loop does not end when only *one* place is left: with `low` 2 and `high` 3, the middle is 2, and `low` stays at 2 for ever.

Does the loop always end? In each round, `middle` is at least `low` and *less* than `high`, because the division rounds down. So in every case, the range becomes smaller by at least one. This is the second half of the thinking: a promise that is always true, and something that always becomes smaller.

::: mental-model Fences around a field
A sheep is somewhere on a long field. There are two fences, `low` and `high`, and the promise says: if there is a sheep at all, it is between them. You look at the middle, and move one of the fences. You may move it only so far that the promise certainly remains true. And you must move it at least one step each time, or you will stand there for ever.

At the end, the two fences stand together. Then either you have the sheep, or there is none.

**Where this breaks down:** a real sheep runs away in the meantime. In a program with threads, this can happen, too: somebody could change the array during the search.
:::

### The overflow in the middle

Why `low + (high - low) / 2`, and not simply `(low + high) / 2`? In mathematics, the two are the same. But suppose that `low` and `high` are `int`, and the array has 1.5 billion elements:

```c file=middle.c broken
#include <stdio.h>

int main(void)
{
    int low = 1400000000;
    int high = 1500000000;

    printf("%d\n", low + (high - low) / 2);
    printf("%d\n", (low + high) / 2);       /* BROKEN - do not copy */
    return 0;
}
```

```output for=middle.c
1450000000
-697483648
```

The sum is larger than the largest `int`. This is undefined behaviour, and in practice, a negative place comes out. This was the mistake in Bentley's book, and also in the library of Java, as you know from [Loops you can trust](03-08-loops-you-can-trust.md). In the 1980s, no computer had so much memory that the sum could become too large. The mistake was there from the beginning, but nobody could notice it.

With `size_t`, the danger is far away, because no array is so large. All the same, use the safe form. You then do not have to think about it each time.

```quiz
Q: `low` is 4, `high` is 5, and the promise is "from `low` up to, but not including, `high`". What does this mean?
- [ ] nothing is left :: That would be so for 5 and 5.
- [x] only place 4 is left :: Yes. `middle` is 4, and after this round, the loop ends in any case.
- [ ] places 4 and 5 are left :: `high` itself does not belong to it.
why: The number of places that are left is `high - low`.
```

## The better question: where would it be? [Core]

Often, one does not want to know *whether* a value is there, but for example:

- Which is the first appointment after 14:00?
- How many customers are between 20 and 30 years old?
- At which place do I have to insert a new value, so that everything stays sorted?
- The value is there several times. Where does the first one stand?

All these are the same question: **which is the first place at which something is true?** For this, imagine that you ask each element a yes-no question, such as "are you at least 14:00?". In a sorted array, the answers look like this:

```layers alt="A sorted array with 9, 11, 14, 14, 16, 20. The answers to the question, at least 14: no, no, yes, yes, yes, yes. The first yes is at place 2."
9 | 11 | **14** | 14 | 16 | 20
no | no | **yes** | yes | yes | yes
place 0 | 1 | **2** | 3 | 4 | 5
```

First only "no", then only "yes". One looks for the border. This function is called `lower_bound` in many libraries:

```c file=bounds.c flags="-Wshadow -Wconversion"
#include <stdio.h>

/* The first place whose value is at least the limit, or n if there is none. */
static size_t first_at_least(const int *items, size_t n, int limit)
{
    size_t low = 0;
    size_t high = n;

    while (low < high) {
        size_t middle = low + (high - low) / 2;

        if (items[middle] < limit) {
            low = middle + 1;           /* a "no": the border is behind it */
        } else {
            high = middle;              /* a "yes": the border is here or before */
        }
    }
    return low;
}

int main(void)
{
    const int ages[] = {9, 11, 14, 14, 16, 20};
    size_t n = sizeof ages / sizeof ages[0];
    size_t from = first_at_least(ages, n, 14);
    size_t to = first_at_least(ages, n, 17);

    printf("first with at least 14: place %zu\n", from);
    printf("from 14 to 16: %zu people\n", to - from);
    printf("a 12 would belong at place %zu\n", first_at_least(ages, n, 12));
    printf("at least 99: place %zu of %zu\n", first_at_least(ages, n, 99), n);
    return 0;
}
```

```output for=bounds.c
first with at least 14: place 2
from 14 to 16: 3 people
a 12 would belong at place 2
at least 99: place 6 of 6
```

How many are from 14 to 16? The first one with at least 14 is at place 2. The first one with at least 17 is at place 5, so it is the first one that no longer belongs to them. All places from 2 up to, but not including, 5 belong to the range, and these are 5 - 2 = 3.

This version is even *simpler* than the first one. There is only one comparison, and only two cases. It always goes on until `low` and `high` meet. The new promise: all places before `low` say "no", and all from `high` on say "yes". At the end, both are the border.

**Learn this one by heart.** Whether a value is there, you can find out with one more line: `place < n && items[place] == wanted`.

### Searching without an array

The idea works everywhere where the answers are first "no" and then "yes". There need not be an array. Example: which is the largest whole number whose square is at most n? Ask each number: "is your square larger than n?". First, all say no, and from some point on, all say yes:

```c file=root.c flags="-Wshadow -Wconversion"
#include <stdint.h>
#include <stdio.h>

/* The whole part of the square root. */
static uint32_t whole_root(uint32_t n)
{
    uint32_t low = 0;
    uint32_t high = 65536;              /* its square is larger than every uint32_t */

    while (low < high) {
        uint32_t middle = low + (high - low) / 2;

        if ((uint64_t)middle * middle > n) {
            high = middle;
        } else {
            low = middle + 1;
        }
    }
    return low - 1;                     /* the last one that said "no" */
}

int main(void)
{
    printf("%u %u %u %u\n", (unsigned int)whole_root(0), (unsigned int)whole_root(99),
           (unsigned int)whole_root(100), (unsigned int)whole_root(UINT32_MAX));
    return 0;
}
```

```output for=root.c
0 9 10 65535
```

At the beginning, 65,536 = 2¹⁶ numbers are possible, so after 16 or 17 rounds, it is finished. No floating-point number is needed. You have already used the same idea when hunting for a mistake: `git bisect` asks the versions of a program "is the mistake in you?", and finds the first "yes".

::: in-firmware Which entry in the table?
A temperature sensor often gives a number that is not proportional to the temperature. So the manufacturer supplies a table: 512 means 20 degrees, 540 means 22 degrees, and so on. For a measured value of 523, one looks for the border between the two neighbours with `first_at_least`, and calculates the value in between. This is called *interpolation*. The table is `const` and lies in flash. For 64 entries, 6 or 7 comparisons are enough, whatever the value is. So the longest time is known in advance, and this is an advantage if a deadline has to be kept.
:::

## Which search for which data? [Core]

| Situation | Take |
|---|---|
| fewer than about 50 elements | linear, unsorted |
| you search only once | linear |
| sorted, and changes rarely | sorted array, binary search |
| exact keys, many changes | hash table |
| order *and* many changes | balanced tree |
| only the smallest one, again and again | heap |

The sorted array is undervalued. It needs no pointers, lies in one piece, and can be `const`. A list of a million entries that is read in once and then only searched is in good hands there: 20 steps.

```flow alt="Will you search more than once? If no, look at each one. If yes: does the data change often? If no, sort it once and use binary search. If yes: hash table for exact keys, balanced tree if the order counts."
Will you search often? -no-> Look at each one [good]
Will you search often? -yes-> Does the data change often? -no-> Sort once, then binary search [good]
Does the data change often? -yes-> Hash table, or a balanced tree
```

And the ready-made `bsearch` from [Sorting and searching with the library](10-06-sorting-and-searching-with-the-library.md)? It is right for "is it there?". But it does not tell you where a missing value *would* be. And if there are several equal ones, it may return any of them. So for the border, one needs a function of one's own.

## Mistakes everyone makes [Core]

::: mistake Searching in something that is not sorted
```c file=unsorted.c broken
#include <stdio.h>

static int is_there(const int *items, size_t n, int wanted)
{
    size_t low = 0;
    size_t high = n;

    while (low < high) {
        size_t middle = low + (high - low) / 2;

        if (items[middle] < wanted) {
            low = middle + 1;
        } else {
            high = middle;
        }
    }
    return low < n && items[low] == wanted;
}

int main(void)
{
    const int items[] = {8, 3, 5, 1, 9};        /* BROKEN: not sorted */

    printf("%d %d\n", is_there(items, 5, 9), is_there(items, 5, 8));
    return 0;
}
```

```output for=unsorted.c
1 0
```

**What you see:** the 9 is found, and the 8 is not. There is no error message.

**Why:** the search throws away a half without looking at it. This is only allowed if the order is right.

**How to avoid it:** write the condition into the comment of the function. And in a debug build, check it with a loop and `assert`. This makes the search O(n), so only for tests.
:::

::: mistake Mixing two promises
```c
size_t high = n - 1;            /* "including high" */
while (low < high) {            /* BROKEN: belongs to "not including high" */
```

**What you see:** the last element is never found, or an array with one element is always "empty". And with n = 0, `n - 1` is a huge number.

**Why:** one can write the search with an included `high`: then it is `low <= high`, and `high = middle - 1`. But one must decide on one version, and not take lines from both.

**How to avoid it:** always use the same promise. "Up to, but not including" is the custom in C anyway, for example in `for (i = 0; i < n; i++)`.
:::

Some shorter ones:

- **Another order for sorting than for searching.** If the texts were sorted with `strcmp`, one has to search with `strcmp`, and not without regard to capital letters.
- **Forgetting to look at the last one.** `first_at_least` can return `n`. `items[n]` does not exist.
- **Floating-point values.** `==` is rarely right. Look for the border, and then check whether the value there or the one before it is close enough to the wanted one.
- **Two pointers in place of two indexes.** Some programs store the *addresses* of the first and the last element in `low` and `high`. Two pointers cannot be added. But `low + (high - low) / 2` works for them, too.

::: tip Five tests that find nearly every mistake
For each search function: an empty array; one element (there and not there); the first; the last; a value that is smaller than all, and one that is larger than all. Even better: try all lengths from 0 to 10, and for each one, every possible wanted value, and compare with the linear search. This takes a millisecond, and there is no place left where a mistake could hide.
:::

::: wondering
**Is it not faster to stop as soon as the value is found?** Hardly. Half of all elements are only reached in the last round anyway. And the version with one comparison per round has the simpler loop.

**Would it be faster to divide into three parts?** The number of rounds is smaller, but each one needs two comparisons. Altogether, it is a little more. In databases, one divides into hundreds of parts, because there, *fetching* is expensive and comparing is cheap.

**How do people search in a telephone book?** They do not begin in the middle. For "Baker", they open it near the front. This is the next section.
:::

## Guessing better than the middle [Deeper]

If the values are distributed evenly, one can *estimate* the place. Suppose that the values go from 0 to 1000, and you are looking for 200. This is 20 percent of the way, so look at 20 percent of the places. This is called **interpolation search**. With evenly distributed data, it needs only about log(log n) rounds, so about 5 for a million elements.

But if the data is not even, it can become O(n). With the values 1, 2, 3, ..., 999, 1000000000, look for 500. This is nearly 0 percent of the way to the last value, so the estimate is place 0. There stands a 1, so one goes on behind it, and the next estimate is place 1, and so on. So the ordinary halving is usually the better choice: 20 rounds, whatever the data looks like.

A related idea helps if one does not know the length, for example with a function that says "yes" from some unknown number on. One first asks 1, 2, 4, 8, 16, ... until there is a "yes", and then searches between the last two. This needs about 2 · log n questions. It is called *exponential* or *galloping* search.

## Searching in a text [Deeper]

`strstr` looks for a word in a text. The simple way tries each place and compares from there:

```c file=text.c flags="-Wshadow -Wconversion"
#include <stdio.h>

/* The first place of the word in the text, or -1. */
static long find_word(const char *text, const char *word)
{
    for (long i = 0;; i++) {
        long k = 0;

        while (word[k] != '\0' && text[i + k] == word[k]) {
            k++;
        }
        if (word[k] == '\0') {
            return i;
        }
        if (text[i + k] == '\0') {
            return -1;
        }
    }
}

int main(void)
{
    printf("%ld\n", find_word("searching is easy", "is"));
    printf("%ld\n", find_word("aaaaaaaab", "aab"));
    printf("%ld\n", find_word("short", "shorter"));
    return 0;
}
```

```output for=text.c
10
6
-1
```

(If the text ends in the middle of a comparison, the rest is shorter than the word. Then no later place can fit either, so the search is over.)

With n characters of text and m of the word, this is O(n · m) in the worst case: if the text is `aaaaaaaa` and the word `aaab`, each attempt fails only at the last letter. With ordinary texts, nearly every attempt ends at the first letter, so it is nearly O(n). There are cleverer methods that learn from each failed attempt and never go back (Knuth, Morris and Pratt), or that begin with the *last* letter of the word and jump over whole pieces (Boyer and Moore). The `strstr` of glibc uses such a method for long words. So take `strstr`, and write your own only for practice.

## Fine points [Expert]

- The method was mentioned in a lecture in 1946. But the first versions only worked for lengths such as 1, 3, 7, 15, which can be halved without a remainder. The first published one for every length appeared around 1960.
- On modern processors, a binary search in a large array is limited by the memory: the first ten steps or so are jumps to places that are not in the cache. One can put the elements into the order in which they are asked: first the middle one, then the two middles of the halves, then the four of the quarters, and so on, as the levels of a heap. This *Eytzinger* order can make it two to three times as fast.
- The comparison `items[middle] < wanted` is unpredictable for the processor. A version without a jump, `low = items[middle] < wanted ? middle + 1 : low`, is often faster, because nothing has to be guessed. GCC sometimes does this by itself.
- With `bsearch`, the comparison function gets the wanted key as its first argument and the element as the second one. The standard guarantees this order, so the two may even have different types.

## Exercises [Core]

Save your answers in `my-work/14-10/`, and check them from there with
`python3 ../../tools/try.py 14-10 1`.

::: exercise 1 Predict, then count the rounds
What does this program print?

```c file=ex1-start.c
#include <stdio.h>

int main(void)
{
    const int items[] = {1, 4, 4, 4, 9, 12, 15, 20};
    int low = 0;
    int high = 8;

    while (low < high) {
        int middle = low + (high - low) / 2;

        printf("%d ", items[middle]);
        if (items[middle] < 4) {
            low = middle + 1;
        } else {
            high = middle;
        }
    }
    printf("-> %d\n", low);
    return 0;
}
```

```output for=ex1-start.c predict
9 4 4 1 -> 1
```

Change the comparison in the `if` so that the program finds the first place *behind* the last 4. Then it prints `9 4 4 -> 4`. Save it as `ex1.c`.

::: hint
The first middle is (0 + 8) / 2 = 4. There stands a 9.
:::

::: hint
Now even a 4 has to answer "no, the border is behind me".
:::

::: solution
```c file=ex1.c flags="-Wshadow -Wconversion"
#include <stdio.h>

int main(void)
{
    const int items[] = {1, 4, 4, 4, 9, 12, 15, 20};
    int low = 0;
    int high = 8;

    while (low < high) {
        int middle = low + (high - low) / 2;

        printf("%d ", items[middle]);
        if (items[middle] < 5) {
            low = middle + 1;
        } else {
            high = middle;
        }
    }
    printf("-> %d\n", low);
    return 0;
}
```

```output for=ex1.c
9 4 4 -> 4
```

`< 5` or `<= 4`: for whole numbers, both are the same. This is `upper_bound`. The difference between the two borders, 4 - 1 = 3, is the number of fours.
:::
:::

::: exercise 2 How many in the range?
Complete `count_between`. It returns how many values from `from` to `to` (both included) are in the sorted array. Use only `first_at_least`, and no loop of your own. Save it as `ex2.c`.

```c file=ex2-starter.c starter
#include <limits.h>
#include <stdio.h>

static size_t first_at_least(const int *items, size_t n, int limit)
{
    size_t low = 0;
    size_t high = n;

    while (low < high) {
        size_t middle = low + (high - low) / 2;

        if (items[middle] < limit) {
            low = middle + 1;
        } else {
            high = middle;
        }
    }
    return low;
}

static size_t count_between(const int *items, size_t n, int from, int to)
{
    /* your code here. Careful with to == INT_MAX, and with from > to. */
    (void)first_at_least(items, n, from);
    (void)to;
    return 0;
}

int main(void)
{
    const int items[] = {3, 3, 5, 8, 8, 8, 10, INT_MAX};

    printf("%zu ", count_between(items, 8, 3, 8));
    printf("%zu ", count_between(items, 8, 6, 7));
    printf("%zu ", count_between(items, 8, 10, INT_MAX));
    printf("%zu\n", count_between(items, 8, 8, 3));
    return 0;
}
```

It should print `6 0 2 0`.

::: hint
The first place behind `to` is the first one with at least `to + 1`. For which `to` does this go wrong?
:::

::: solution
```c file=ex2.c flags="-Wshadow -Wconversion"
#include <limits.h>
#include <stdio.h>

static size_t first_at_least(const int *items, size_t n, int limit)
{
    size_t low = 0;
    size_t high = n;

    while (low < high) {
        size_t middle = low + (high - low) / 2;

        if (items[middle] < limit) {
            low = middle + 1;
        } else {
            high = middle;
        }
    }
    return low;
}

static size_t count_between(const int *items, size_t n, int from, int to)
{
    if (from > to) {
        return 0;
    }

    size_t behind = to == INT_MAX ? n : first_at_least(items, n, to + 1);

    return behind - first_at_least(items, n, from);
}

int main(void)
{
    const int items[] = {3, 3, 5, 8, 8, 8, 10, INT_MAX};

    printf("%zu ", count_between(items, 8, 3, 8));
    printf("%zu ", count_between(items, 8, 6, 7));
    printf("%zu ", count_between(items, 8, 10, INT_MAX));
    printf("%zu\n", count_between(items, 8, 8, 3));
    return 0;
}
```

```output for=ex2.c
6 0 2 0
```

`INT_MAX + 1` would be undefined. A second function `first_above` with `<=` in place of `<` avoids this special case, and also works for texts and floating-point numbers, for which there is no "+ 1".
:::
:::

::: exercise 3 The search that stands still
This search does not end for some values. Repair it. Do not change the promise "from `low` up to, but not including, `high`". Save it as `ex3.c`.

```c file=ex3-starter.c starter timeout=2
#include <stdio.h>

static int find(const int *items, int n, int wanted)
{
    int low = 0;
    int high = n;

    while (low < high) {
        int middle = (low + high) / 2;

        if (items[middle] <= wanted) {
            low = middle;
        } else {
            high = middle - 1;
        }
    }
    return low < n && items[low] == wanted ? low : -1;
}

int main(void)
{
    const int items[] = {10, 20, 30, 40, 50};

    for (int wanted = 5; wanted <= 55; wanted += 5) {
        printf("%d ", find(items, 5, wanted));
    }
    printf("\n");
    return 0;
}
```

It should print `-1 0 -1 1 -1 2 -1 3 -1 4 -1 `.

::: hint
Go through the four questions of the table one after the other. Two lines do not fit to the promise.
:::

::: hint
What happens with `low = middle` if `low` is 2 and `high` is 3?
:::

::: solution
```c file=ex3.c flags="-Wshadow -Wconversion"
#include <stdio.h>

static int find(const int *items, int n, int wanted)
{
    int low = 0;
    int high = n;

    while (low < high) {
        int middle = low + (high - low) / 2;

        if (items[middle] < wanted) {
            low = middle + 1;
        } else {
            high = middle;
        }
    }
    return low < n && items[low] == wanted ? low : -1;
}

int main(void)
{
    const int items[] = {10, 20, 30, 40, 50};

    for (int wanted = 5; wanted <= 55; wanted += 5) {
        printf("%d ", find(items, 5, wanted));
    }
    printf("\n");
    return 0;
}
```

```output for=ex3.c
-1 0 -1 1 -1 2 -1 3 -1 4 -1
```

With `low = middle`, the range does not become smaller when only one place is left. And `high = middle - 1` rules out a place that has not been checked. The safe middle was the third point: it was right for these numbers, but not for very large arrays.
:::
:::

::: exercise 4 From an empty file
A sensor delivers raw values, and a table says which temperature belongs to some of them:

| Raw | 200 | 300 | 420 | 560 | 700 | 820 |
|---|---|---|---|---|---|---|
| Tenths of a degree | -200 | 0 | 200 | 400 | 600 | 800 |

Write `ex4.c`. It reads raw values from the input until the end, and prints the temperature for each, in degrees with one digit behind the point. Between two entries, the temperature changes evenly. Find the entry with a binary search, and calculate only with whole numbers (tenths, rounded towards zero by the division). Below 200 and above 820, print `out of range`. For the input `200 360 820 490 199 210`, it prints

```
-20.0
10.0
80.0
30.0
out of range
-18.0
```

::: hint
Find the first entry whose raw value is at least the wanted one. The temperature lies between this entry and the one before it. When is there none before it?
:::

::: hint
`t = t0 + (raw - raw0) * (t1 - t0) / (raw1 - raw0)`. Multiply first, and then divide.
:::

::: solution
```c file=ex4.c flags="-Wshadow -Wconversion" input="200 360 820 490 199 210\n"
#include <stdio.h>

struct entry {
    int raw;
    int tenths;
};

static const struct entry table[] = {
    {200, -200}, {300, 0}, {420, 200}, {560, 400}, {700, 600}, {820, 800},
};

enum { ENTRIES = sizeof table / sizeof table[0] };

int main(void)
{
    int raw = 0;

    while (scanf("%d", &raw) == 1) {
        int low = 0;
        int high = ENTRIES;

        if (raw < table[0].raw || raw > table[ENTRIES - 1].raw) {
            printf("out of range\n");
            continue;
        }
        while (low < high) {
            int middle = low + (high - low) / 2;

            if (table[middle].raw < raw) {
                low = middle + 1;
            } else {
                high = middle;
            }
        }

        int tenths = table[low].tenths;

        if (table[low].raw != raw) {
            const struct entry *a = &table[low - 1];
            const struct entry *b = &table[low];

            tenths = a->tenths + (raw - a->raw) * (b->tenths - a->tenths) / (b->raw - a->raw);
        }

        int size = tenths < 0 ? -tenths : tenths;

        printf("%s%d.%d\n", tenths < 0 ? "-" : "", size / 10, size % 10);
    }
    return 0;
}
```

```output for=ex4.c
200 360 820 490 199 210
-20.0
10.0
80.0
30.0
out of range
-18.0
```

```output for=ex4.c input="299 301 821 700\n"
299 301 821 700
-0.2
0.1
out of range
60.0
```

If the raw value is exactly in the table, there is nothing to calculate. This also covers the case `low == 0`, in which there is no entry before it. `size` is needed because -5 tenths must become `-0.5`, and `-5 / 10` is 0 without a sign.
:::
:::

::: challenge 5 The smallest sufficient truck
A company has to transport parcels within `d` days (at least 1), in the given order. Each day, a truck drives once. How much weight must it be able to carry at least? Write `ex5.c`. The input consists of `d`, the number of parcels `n` (1 to 1000), and the n weights (1 to 10,000 each). The program prints the smallest sufficient load. The parcels must not be rearranged: on each day, one loads the next ones as long as they fit. For the input `3 6  3 2 2 4 1 4`, it prints 6. (Day 1: 3, 2. Day 2: 2, 4. Day 3: 1, 4.)

If a number is missing or outside of its range, end with 1.

::: hint
Ask each load: "are you sufficient?" With small loads, the answer is no, and from some load on, always yes.
:::

::: hint
The load must be at least as large as the heaviest parcel. And with the sum of all, one day is always enough. So the border lies between these two.
:::

::: solution
```c file=ex5.c flags="-Wshadow -Wconversion" input="3 6  3 2 2 4 1 4\n"
#include <stdio.h>

enum { MOST = 1000, HEAVIEST = 10000 };

/* The number of days that are needed with this load. No parcel is heavier than it. */
static int days_needed(const int *weights, int n, int load)
{
    int days = 1;
    int on_truck = 0;

    for (int i = 0; i < n; i++) {
        if (on_truck + weights[i] > load) {
            days++;
            on_truck = 0;
        }
        on_truck += weights[i];
    }
    return days;
}

int main(void)
{
    int weights[MOST];
    int days = 0;
    int n = 0;
    int low = 0;                /* the heaviest parcel: perhaps too little */
    int high = 0;               /* the sum: certainly enough */

    if (scanf("%d %d", &days, &n) != 2 || days < 1 || n < 1 || n > MOST) {
        return 1;
    }
    for (int i = 0; i < n; i++) {
        if (scanf("%d", &weights[i]) != 1 || weights[i] < 1 || weights[i] > HEAVIEST) {
            return 1;
        }
        high += weights[i];
        if (weights[i] > low) {
            low = weights[i];
        }
    }
    while (low < high) {
        int middle = low + (high - low) / 2;

        if (days_needed(weights, n, middle) > days) {
            low = middle + 1;
        } else {
            high = middle;
        }
    }
    printf("%d\n", low);
    return 0;
}
```

```output for=ex5.c
3 6  3 2 2 4 1 4
6
```

```output for=ex5.c input="1 3  5 5 5\n"
1 3  5 5 5
15
```

```output for=ex5.c input="10 3  5 7 5\n"
10 3  5 7 5
7
```

```output for=ex5.c input="0 1 5\n" exit=1
0 1 5
```

Nobody has sorted anything here, and there is no array of loads. The search goes over the *possible answers*. This trick turns "what is the smallest ...?" into "is this one enough?", and the second question is usually much easier.
:::
:::

## Quiz [Core]

```quiz
Q: What is an invariant of a loop?
- [ ] a variable that does not change :: That would be a constant.
- [x] a sentence that is true before and after every round :: Yes. For the binary search, it says where the wanted value can still be.
- [ ] the condition in the `while` :: This becomes false at the end.
why: If the promise is always true, it is also true at the end, and then it gives the result.

Q: Why is `low + (high - low) / 2` better than `(low + high) / 2`?
- [ ] It is faster :: It is one subtraction more.
- [x] The sum of two large numbers can overflow, and the difference cannot :: Yes. The result is the same.
- [ ] It rounds in the other direction :: Both round down.
why: Nobody noticed the mistake for decades, until arrays became large enough.

Q: An unsorted list with 10,000 numbers is to be searched exactly once. What is best?
- [x] go through it once :: Yes. O(n).
- [ ] sort it, and then use a binary search :: Sorting alone costs more than looking through it once.
- [ ] build a hash table :: For this, one also has to go through everything, and it needs memory.
why: Preparing is worth it only if one searches often.

Q: What does `first_at_least(items, n, x)` return if all values are smaller than `x`?
- [ ] 0 :: This would mean that the very first one is at least x.
- [ ] -1 :: The result is a `size_t`.
- [x] `n` :: Yes. The border is behind the last element. So check the place before you use it.
why: `n` means "there is no such place".

Q: For which question can one use the idea of halving?
- [ ] only for sorted arrays of numbers :: Texts, versions of a program and possible answers work as well.
- [x] for each yes-no question whose answers are first all "no" and then all "yes" :: Yes. One looks for the border.
- [ ] for every yes-no question :: If yes and no alternate, one must not throw away a half.
why: Throwing away a half without looking is only allowed if the order is certain.
```

## Summary [Core]

::: summary
- For few elements or a single search: linear. For sorted data that rarely changes: binary, O(log n).
- Decide on a promise first: "from `low` up to, but not including, `high`". Then all the lines follow.
- The range must become smaller in every round. So `low = middle + 1`, but `high = middle`.
- Calculate the middle as `low + (high - low) / 2`.
- Look for the *border* between "no" and "yes". This also works without an array.

| To do this | Write this |
|---|---|
| begin and go on | `low = 0; high = n; while (low < high)` |
| the middle | `low + (high - low) / 2` |
| first one that is at least x | `if (items[m] < x) low = m + 1; else high = m;` |
| first one above x | `if (items[m] <= x) low = m + 1; else high = m;` |
| is it there? | `p < n && items[p] == x` |
| how many from a to b? | first above b, minus first at least a |
:::

All this needs data that is sorted. Up to now, `qsort` has done that for you. In the next chapter, you look inside: how does one sort a million numbers with only 20 million comparisons? And why did a mistake remain in one of the most used sorting functions of the world until 2015?
