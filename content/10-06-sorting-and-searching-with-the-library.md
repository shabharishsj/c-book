# Sorting and searching with the library

This little function compares two numbers. You will find it in countless programs, in tutorials, and in answers on the internet:

```c
static int compare(const void *a, const void *b)
{
    return *(const int *)a - *(const int *)b;
}
```

If `a` is smaller, the difference is negative. If both are equal, it is 0. If `a` is larger, it is positive. This is exactly what the sorting function of the library wants to know. It is short, it is clever, and it passes every test that people usually write.

It is also wrong. For certain numbers, it says "smaller" when the opposite is true, and then the whole list comes out in a muddle. Can you see for which ones? The answer comes in the second section. In 2024, functions of this kind became the subject of a security report about a library that has been in use for more than thirty years.

::: goals
- Sort any array with `qsort`
- Write comparison functions that are right for all values
- Sort by several criteria, for example by points, and then by name
- Find things in a sorted array with `bsearch`, in a few steps
:::

## qsort: you say what smaller means [Core]

You have already built a function that sorts any array, in [Void pointers](06-09-void-pointers.md). The library has one that is faster. It is in `stdlib.h`, and takes four arguments:

| Argument | Meaning |
|---|---|
| `base` | the address of the first element |
| `count` | how many elements |
| `size` | how many bytes one element has |
| `compare` | your function that compares two elements |

```c file=sort.c
#include <stdio.h>
#include <stdlib.h>

static int compare_ints(const void *a, const void *b)
{
    const int *x = a;
    const int *y = b;

    return (*x > *y) - (*x < *y);
}

int main(void)
{
    int numbers[] = {42, 7, -3, 19, 7};
    size_t count = sizeof numbers / sizeof numbers[0];

    qsort(numbers, count, sizeof numbers[0], compare_ints);
    for (size_t i = 0; i < count; i++) {
        printf("%d ", numbers[i]);
    }
    printf("\n");
    return 0;
}
```

```output for=sort.c
-3 7 7 19 42
```

`qsort` does not know what is in the array. It sees only a row of blocks, all of the same size. So whenever it needs to know which of two blocks belongs further to the front, it calls your function. It hands over two *addresses*, and expects a number:

| `compare(a, b)` hands back | Meaning |
|---|---|
| less than 0 | `a` belongs in front of `b` |
| 0 | as far as the order is concerned, both are equal |
| more than 0 | `a` belongs behind `b` |

```flow alt="qsort takes two elements, calls compare with their addresses, and moves them according to the result. This repeats until the order is right."
qsort picks two elements -> compare(address, address) -> negative, 0 or positive -> qsort moves blocks -> qsort picks two elements
```

A comparison function always has three parts: turn both `const void *` into pointers to the real type, look at the elements, and hand back the verdict.

::: mental-model An assistant who cannot read
You have a shelf full of closed boxes, and an assistant who is quick and strong, but cannot read. The assistant holds up two boxes, and asks: "Which one goes first?" You look into both, and point to one. The assistant moves them, and asks the next question. In the end, the shelf is in order, although the assistant has never known what is in the boxes.

It follows that the order is only as good as your answers. If you say that A comes before B, and B before C, but then C before A, nobody can sort the shelf.

**Where this breaks down:** a human assistant would notice the contradiction and ask again. `qsort` trusts you completely. With contradictory answers, anything can happen.
:::

## Comparing without overflow [Core]

What is wrong with the subtraction? Let it sort three numbers that are far apart:

```c file=subtract.c broken
#include <stdio.h>
#include <stdlib.h>

static int compare(const void *a, const void *b)
{
    return *(const int *)a - *(const int *)b;       /* BROKEN - do not copy */
}

int main(void)
{
    int numbers[] = {2000000000, 5, -2000000000};

    qsort(numbers, 3, sizeof numbers[0], compare);
    printf("%d %d %d\n", numbers[0], numbers[1], numbers[2]);
    return 0;
}
```

```output for=subtract.c
2000000000 -2000000000 5
```

```output for=subtract.c tool=sanitizer match="signed integer overflow"
subtract.c:6:28: runtime error: signed integer overflow: 2000000000 - -2000000000 cannot be represented in type 'int'
```

The largest number stands at the front. 2000000000 minus -2000000000 would be 4000000000, and that does not fit into an `int`. On this computer, it became a negative number, so "smaller". In fact, a signed overflow is undefined behaviour, and nothing at all is guaranteed.

Look at what the function answers on this computer for each of the three pairs (`qsort` does not always ask about all of them):

| Question | Difference | Answer |
|---|---|---|
| 5 and -2000000000 | 2000000005 | -2000000000 comes before 5 |
| 2000000000 and 5 | 1999999995 | 5 comes before 2000000000 |
| 2000000000 and -2000000000 | too large, became negative | 2000000000 comes before -2000000000 |

This is a circle. Each number is supposed to come before the next one, and the last one before the first. No order in the world fits these three answers. The assistant with the boxes is standing in front of exactly this shelf.

The compiler says nothing about it, and with small numbers, everything works. The mistake waits until the first really large value comes.

The right pattern is the one from the first program. Take it apart:

`(*x > *y) - (*x < *y)`

A comparison gives 1 or 0. So there are only three cases:

| | `x > y` | `x < y` | Difference |
|---|---|---|---|
| x is larger | 1 | 0 | 1 |
| equal | 0 | 0 | 0 |
| x is smaller | 0 | 1 | -1 |

There is nothing here that could overflow, and it works for every type that can be compared with `<`. If it seems too clever to you, write it with `if`. That is just as good:

```c
if (*x < *y) {
    return -1;
}
if (*x > *y) {
    return 1;
}
return 0;
```

For `double`, the subtraction has a second fault. `return (int)(a - b);` turns a difference of 0.3 into 0, so "equal".

::: bug-story Contradictions in the library
In February 2002, the makers of the mail program Postfix wrote a short note about a correction. On the operating system Solaris, their program had sometimes crashed inside `qsort`. The reason was a comparison function of theirs that contradicted itself. After they had repaired this function, the crashes were gone.

More than twenty years later, researchers at the security company Qualys read this old note, and were surprised. A contradiction should give a wrong *order*. But why a *crash*? They wanted to know whether this could also happen on Linux, and read the source code of `qsort` in glibc, the C library of most Linux systems.

It could. While sorting, `qsort` moves an element towards the front as long as `compare` says "smaller". Normally, this ends at the latest at the first element, because nothing is smaller than the smallest one. But a function that contradicts itself can say "smaller" even there. Then `qsort` went on, out of the array, and wrote over memory that did not belong to it. (This happened only if the computer had too little memory at the same moment, because `qsort` used this method only then.) As an example of such a function, the report names `return a - b`: the one from the beginning of this chapter. Qualys published the report in January 2024. All versions of glibc since 1992 were affected.

Whose fault was it? The makers of glibc said: the program's. The standard demands a comparison function without contradictions, and promises nothing for others. They are right. But by then, they had also changed `qsort` so that it stays inside the array in any case.

The lesson is for you as the *caller*: a wrong answer in a comparison function can not only give a wrong order. It can destroy memory, far away from the line with the mistake.
:::

```quiz
Q: What does `return *x > *y;` do in a comparison function for `qsort`?
- [ ] It is right, only shorter :: Which answer does it give if x is smaller?
- [x] It never says "smaller", so it is wrong :: Yes. It gives 1 or 0. For a smaller x, it claims "equal".
- [ ] It sorts in the opposite order :: For that, it would have to give the opposite answers.
why: There must be three different answers: negative, 0 and positive. With some libraries, this mistake seems to work. Do not rely on it.
```

## Structures, and more than one criterion [Core]

A list of results should be sorted by points, the highest first. If two people have the same number, their names decide:

```c file=scores.c
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

struct player {
    char name[12];
    int points;
};

/* Highest points first, then by name. */
static int compare_players(const void *a, const void *b)
{
    const struct player *x = a;
    const struct player *y = b;

    if (x->points != y->points) {
        return x->points > y->points ? -1 : 1;
    }
    return strcmp(x->name, y->name);
}

int main(void)
{
    struct player list[] = {
        {"Mia", 120}, {"Tom", 95}, {"Ada", 120}, {"Zoe", 310}, {"Bob", 95}
    };
    size_t count = sizeof list / sizeof list[0];

    qsort(list, count, sizeof list[0], compare_players);
    for (size_t i = 0; i < count; i++) {
        printf("%-5s %4d\n", list[i].name, list[i].points);
    }
    return 0;
}
```

```output for=scores.c
Zoe    310
Ada    120
Mia    120
Bob     95
Tom     95
```

The pattern works for any number of criteria: **if the most important one differs, it decides. Only if it is equal, ask the next one.** For the opposite direction, swap the two answers, here -1 and 1.

What if you leave out the last line, and hand back 0 for equal points? Then the order of Ada and Mia is *unspecified*. `qsort` does not promise to keep the original order. A sorting function that does promise this is called **stable**, and `qsort` is not. So if the order of equal elements matters to you, there must be no equal elements: add one more criterion.

### A list of strings

An array of strings is an array of *pointers*. This makes the comparison function a little unusual:

```c file=words.c
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int compare_strings(const void *a, const void *b)
{
    const char *const *x = a;
    const char *const *y = b;

    return strcmp(*x, *y);
}

int main(void)
{
    const char *words[] = {"pear", "apple", "fig"};

    qsort(words, 3, sizeof words[0], compare_strings);
    printf("%s %s %s\n", words[0], words[1], words[2]);
    return 0;
}
```

```output for=words.c
apple fig pear
```

Why is `x` a pointer to a pointer? `qsort` hands over the address *of an element*, and the elements are themselves pointers, `const char *`. So `x` leads to an element, and `*x` *is* the element: the address of the first letter. This is what `strcmp` wants:

```memory-diagram title="What compare_strings gets for the first two words"
# a and b point to the elements, and the elements point to the letters
[compare_strings]
a | 7000 | 5000 -> main.words[0]
b | 7008 | 5008 -> main.words[1]
[main]
words[0] | 5000 | 2000 -> static.pear
words[1] | 5008 | 2005 -> static.apple
words[2] | 5016 | 2011 -> static.fig
[static]
pear | 2000 | "pear"
apple | 2005 | "apple"
fig | 2011 | "fig"
```

`qsort` moves only the pointers in `main`. The letters stay where they are.

## bsearch: searching as in a dictionary [Core]

Nobody reads a dictionary from the first page to look up a word. You open it in the middle, see whether the word must be in front or behind, and throw away the other half. With each step, only one half is left. This is a **binary search**, and it works only because the dictionary is *sorted*.

The function `bsearch` does this. It takes the same four arguments as `qsort`, and in front of them the address of the **key**, which is the thing that you are looking for:

```c file=find.c
#include <stdio.h>
#include <stdlib.h>

static int compare_ints(const void *a, const void *b)
{
    const int *x = a;
    const int *y = b;

    return (*x > *y) - (*x < *y);
}

int main(void)
{
    const int primes[] = {2, 3, 5, 7, 11, 13, 17, 19, 23, 29};
    size_t count = sizeof primes / sizeof primes[0];

    for (int n = 13; n <= 15; n += 2) {
        const int *found = bsearch(&n, primes, count, sizeof primes[0],
                                   compare_ints);

        if (found != NULL) {
            printf("%d is at index %td\n", n, found - primes);
        } else {
            printf("%d is not in the list\n", n);
        }
    }
    return 0;
}
```

```output for=find.c
13 is at index 5
15 is not in the list
```

- The result is the **address of the element**, or `NULL` if there is none.
- If you need the index, subtract the start of the array.
- If several elements are equal, you get any one of them.

How much does it save? Count the calls of the comparison function:

```c file=steps.c
#include <stdio.h>
#include <stdlib.h>

static int calls = 0;

static int compare_ints(const void *a, const void *b)
{
    const int *x = a;
    const int *y = b;

    calls++;
    return (*x > *y) - (*x < *y);
}

int main(void)
{
    enum { MANY = 1000000 };
    int *list = malloc(MANY * sizeof *list);

    if (list == NULL) {
        return 1;
    }
    for (int i = 0; i < MANY; i++) {
        list[i] = i * 2;
    }
    for (size_t count = 10; count <= MANY; count *= 10) {
        int missing = -1;

        calls = 0;
        if (bsearch(&missing, list, count, sizeof *list, compare_ints) == NULL) {
            printf("%7zu elements: %2d comparisons\n", count, calls);
        }
    }
    free(list);
    return 0;
}
```

```output for=steps.c
     10 elements:  4 comparisons
    100 elements:  7 comparisons
   1000 elements: 10 comparisons
  10000 elements: 14 comparisons
 100000 elements: 17 comparisons
1000000 elements: 20 comparisons
```

For ten times as many elements, there are only three or four comparisons more. A loop from front to back would need a million.

But sorting also takes time. For a *single* search, sorting first is not worth it: a simple loop is faster. It is worth it if you search often, or if the table never changes, and you can write it down already sorted.

### Searching a table by name

Usually, you do not have a whole element in your hand, but only its name. Then the key may have a *different type* from the elements. `bsearch` promises that the first argument of the comparison function is always the key, and the second always an element:

```c file=table.c
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

struct country {
    const char *code;
    const char *name;
};

/* Sorted by code! */
static const struct country countries[] = {
    {"AT", "Austria"}, {"BR", "Brazil"}, {"DE", "Germany"},
    {"IN", "India"}, {"JP", "Japan"}, {"KE", "Kenya"}
};

enum { COUNTRIES = sizeof countries / sizeof countries[0] };

static int compare_code(const void *key, const void *element)
{
    const char *code = key;
    const struct country *c = element;

    return strcmp(code, c->code);
}

static const char *country_name(const char *code)
{
    const struct country *found = bsearch(code, countries, COUNTRIES,
                                          sizeof countries[0], compare_code);

    return found != NULL ? found->name : "unknown";
}

int main(void)
{
    printf("IN: %s\n", country_name("IN"));
    printf("XX: %s\n", country_name("XX"));
    return 0;
}
```

```output for=table.c
IN: India
XX: unknown
```

Here, `code` is handed over without `&`, because it is already an address: that of the first letter. For `qsort`, such a function with two different types would not work, because there, both arguments are elements.

::: tip Let the program check the table
A sorted table in the source code is quickly spoiled: somebody adds a line at the end, and from then on, `bsearch` misses some entries. So write a small test that goes through the table once, and checks with `assert` that each entry is smaller than the next one. It runs in no time, and finds the mistake on the same day.
:::

::: in-firmware Sorted tables in flash memory
A table with `static const` lies in the flash memory of a chip, and costs no RAM. Sorted and searched with `bsearch`, it is ideal for commands, error texts, or the values of a sensor characteristic curve.

With `qsort`, be careful on small chips. The standard does not say how it works inside. Some versions need a good deal of stack, or even request memory with `malloc`. For the twenty readings of a sensor, a short selection sort from [Arrays and functions](05-03-arrays-and-functions.md) is a good choice: you know exactly what it needs.
:::

## Mistakes everyone makes [Core]

::: mistake One star too few for strings
```c file=one-star.c broken
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int compare(const void *a, const void *b)
{
    return strcmp(a, b);
}

int main(void)
{
    const char *words[] = {"pear", "apple", "fig"};

    qsort(words, 3, sizeof words[0], compare);
    printf("%s %s %s\n", words[0], words[1], words[2]);
    return 0;
}
```

```output for=one-star.c
pear apple fig
```

**What you see:** the words are not sorted, and there is no warning.

**Why:** `a` is the address of the *pointer*, and not of the letters. `strcmp` compares the bytes of two addresses as if they were text. With `void *`, the compiler cannot notice this.

**Fixed:** `const char *const *x = a;` and then `strcmp(*x, *y)`.

**How to avoid it:** say aloud what an element is: "a pointer to `char`". Then `a` is the address of one of these. If the array were `char words[3][8]`, the elements would be the letters themselves, and `strcmp(a, b)` would be right.
:::

::: mistake Searching in disorder
```c file=unsorted.c broken
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int compare(const void *key, const void *element)
{
    return strcmp(key, *(const char *const *)element);
}

int main(void)
{
    const char *const commands[] = {"start", "stop", "status", "help"};

    for (int i = 0; i < 4; i++) {
        printf("%-6s %s\n", commands[i],
               bsearch(commands[i], commands, 4, sizeof commands[0], compare)
               != NULL ? "found" : "NOT found");
    }
    return 0;
}
```

```output for=unsorted.c
start  found
stop   NOT found
status found
help   NOT found
```

**What you see:** some words are found, and others are not, although all of them are in the table.

**Why:** `bsearch` throws away one half with each step, and relies on the order. In an unsorted table, it throws away the half with the right word in it.

**Fixed:** `{"help", "start", "status", "stop"}`

**How to avoid it:** sort with the same function that you use for searching, or check the order with a test. And note: "sorted" means sorted according to `strcmp`. There, all capital letters come before all small ones.
:::

Some shorter ones:

- **Sorting numbers as text.** `strcmp("10", "9")` is negative, because `1` comes before `9`.
- **The wrong size.** With an array of pointers, `sizeof words[0]` is 8, not the length of a word. Always write `sizeof array[0]`.
- **`qsort(list, 100, ...)`, with only 40 elements filled.** Then the empty ones are sorted with them. Hand over the number that is really used.
- **Changing the elements in the comparison function.** It may only look at them.
- **Sorting `double` values with a NaN among them.** NaN is neither smaller nor larger nor equal, so the answers contradict each other. Remove NaN first.

::: wondering
**Is the q in `qsort` for *quick*?** The name comes from the sorting method *quicksort*. But the standard does not say which method a library has to use. How the different methods work is the topic of [14-11](14-11-sorting.md).

**Why does the comparison function take `const void *`?** So that one single `qsort` works for all types. `const`, because the function should only look.

**Can I add an element to a sorted array without sorting everything again?** Yes: find the place, move everything behind it by one place with `memmove`, and put the new element into the gap.
:::

## Sorting something else than the elements [Deeper]

Suppose each element has 500 bytes, or you need the same list in two orders at the same time. Then do not sort the elements themselves, but an array of *pointers* to them:

```c file=two-orders.c
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

struct city {
    const char *name;
    int people;             /* thousands */
};

static int by_name(const void *a, const void *b)
{
    const struct city *const *x = a;
    const struct city *const *y = b;

    return strcmp((*x)->name, (*y)->name);
}

static int by_people(const void *a, const void *b)
{
    const struct city *const *x = a;
    const struct city *const *y = b;

    return ((*x)->people > (*y)->people) - ((*x)->people < (*y)->people);
}

int main(void)
{
    static const struct city cities[] = {
        {"Vienna", 2006}, {"Graz", 303}, {"Linz", 213}
    };
    const struct city *name_order[3] = {NULL};
    const struct city *size_order[3] = {NULL};

    for (int i = 0; i < 3; i++) {
        name_order[i] = &cities[i];
        size_order[i] = &cities[i];
    }
    qsort(name_order, 3, sizeof name_order[0], by_name);
    qsort(size_order, 3, sizeof size_order[0], by_people);
    for (int i = 0; i < 3; i++) {
        printf("%-7s %-7s\n", name_order[i]->name, size_order[i]->name);
    }
    return 0;
}
```

```output for=two-orders.c
Graz    Linz
Linz    Graz
Vienna  Vienna
```

The table itself stays untouched, and may even be `const`. Databases call such a list of pointers an *index*.

This also gives you a stable sort. If two elements are equal, let their places in the table decide. The end of `by_people` would then look like this:

```c
if ((*x)->people != (*y)->people) {
    return (*x)->people > (*y)->people ? 1 : -1;
}
return (*x > *y) - (*x < *y);       /* the addresses of the two cities */
```

Here, `*x` and `*y` are addresses in the same array `cities`, so they may be compared. The city that stands further to the front there has the smaller address.

### Handing over something extra

Perhaps the comparison needs additional information, for example, by which column to sort. With `qsort`, only a global variable helps. That is unpleasant, and dangerous with several threads. Glibc has `qsort_r`, which hands one more pointer through to your function. It was also added to the 2024 edition of POSIX. But be careful: on macOS and FreeBSD, there has long been a function of the same name whose arguments stand in a *different order*. So it is not portable without precautions.

## The exact rules [Expert]

- The comparison function must be consistent: the same two objects always give the same answer, independent of where they lie in the array. For `qsort`, it must describe a total order: for any two elements, there is exactly one answer, and there are no circles. Otherwise, the behaviour is undefined.
- For `bsearch`, the array does not have to be sorted completely. It is enough if first come all elements that are smaller than the key, then all that are equal to it, and then all that are larger.
- The standard does not say how many comparisons are needed, and not whether additional memory is requested. For a long time, glibc has used a merge sort that requests additional memory with `malloc`, and a different method if it does not get any. That was the case in the story above.
- A count of 0 is allowed. The address must be valid even then, and in C17 it may not be `NULL`.
- `bsearch` takes a `const void *` and hands back a `void *` without `const`. In C23, the result keeps the `const` of the array.
- C11 has `qsort_s` and `bsearch_s` in Annex K, with an additional pointer for information of your own. Hardly any library has them in this form.

## Exercises [Core]

Save your answers in `my-work/10-06/`, and check them from there with
`python3 ../../tools/try.py 10-06 1`.

::: exercise 1 Predict, then change
What does this program print? (`abs` hands back a number without its sign: `abs(-9)` is 9.)

```c file=ex1-start.c
#include <stdio.h>
#include <stdlib.h>

static int compare(const void *a, const void *b)
{
    int x = abs(*(const int *)a);
    int y = abs(*(const int *)b);

    return (x > y) - (x < y);
}

int main(void)
{
    int list[] = {-9, 4, 1, -6};

    qsort(list, 4, sizeof list[0], compare);
    for (int i = 0; i < 4; i++) {
        printf("%d ", list[i]);
    }
    printf("\n");
    return 0;
}
```

```output for=ex1-start.c predict
1 4 -6 -9
```

Save it as `ex1.c`. Change only the comparison function, so that the list is sorted by its real values, the largest first: `4 1 -6 -9`.

::: hint
Two changes: `abs` has to go, and the answers must be the other way round.
:::

::: solution
```c file=ex1.c
#include <stdio.h>
#include <stdlib.h>

static int compare(const void *a, const void *b)
{
    int x = *(const int *)a;
    int y = *(const int *)b;

    return (x < y) - (x > y);
}

int main(void)
{
    int list[] = {-9, 4, 1, -6};

    qsort(list, 4, sizeof list[0], compare);
    for (int i = 0; i < 4; i++) {
        printf("%d ", list[i]);
    }
    printf("\n");
    return 0;
}
```

```output for=ex1.c
4 1 -6 -9
```

The first program compares only the size without the sign. The elements themselves keep their sign.
:::
:::

::: exercise 2 Complete the comparison of dates
Complete `compare_dates`: first the year decides, then the month, then the day. Save the program as `ex2.c`.

```c file=ex2-starter.c starter
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

struct date {
    int year;
    int month;
    int day;
};

static int compare_ints(int x, int y)
{
    return (x > y) - (x < y);
}

static int compare_dates(const void *a, const void *b)
{
    const struct date *x = a;
    const struct date *y = b;

    /* your code here */
    return compare_ints(x->day, y->day);
}

int main(void)
{
    struct date list[] = {
        {2027, 3, 1}, {2026, 12, 31}, {2027, 1, 15}, {2027, 1, 2}
    };

    assert(compare_dates(&list[0], &list[0]) == 0);
    assert(compare_dates(&list[1], &list[0]) < 0);
    assert(compare_dates(&list[2], &list[3]) > 0);
    qsort(list, 4, sizeof list[0], compare_dates);
    for (int i = 0; i < 4; i++) {
        printf("%d-%02d-%02d\n", list[i].year, list[i].month, list[i].day);
    }
    return 0;
}
```

::: hint
"If the most important one differs, it decides": `if (x->year != y->year) { return ...; }`
:::

::: solution
```c file=ex2.c
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

struct date {
    int year;
    int month;
    int day;
};

static int compare_ints(int x, int y)
{
    return (x > y) - (x < y);
}

static int compare_dates(const void *a, const void *b)
{
    const struct date *x = a;
    const struct date *y = b;

    if (x->year != y->year) {
        return compare_ints(x->year, y->year);
    }
    if (x->month != y->month) {
        return compare_ints(x->month, y->month);
    }
    return compare_ints(x->day, y->day);
}

int main(void)
{
    struct date list[] = {
        {2027, 3, 1}, {2026, 12, 31}, {2027, 1, 15}, {2027, 1, 2}
    };

    assert(compare_dates(&list[0], &list[0]) == 0);
    assert(compare_dates(&list[1], &list[0]) < 0);
    assert(compare_dates(&list[2], &list[3]) > 0);
    qsort(list, 4, sizeof list[0], compare_dates);
    for (int i = 0; i < 4; i++) {
        printf("%d-%02d-%02d\n", list[i].year, list[i].month, list[i].day);
    }
    return 0;
}
```

```output for=ex2.c
2026-12-31
2027-01-02
2027-01-15
2027-03-01
```

By the way: dates as text in the form `2027-01-02` can be sorted with `strcmp`, because the most important part stands in front, and every part always has the same length. This is one reason why programmers like this form.
:::
:::

::: exercise 3 Repair the price list
The program looks up the prices of three things. The right output is `apple 30`, `milk 110`, `tea: not in the list`. There are three mistakes. Save it as `ex3.c`.

```c file=ex3-starter.c starter
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

struct item {
    const char *name;
    int cents;
};

static int compare(const void *a, const void *b)
{
    const struct item *x = a;
    const struct item *y = b;

    return strcmp(x->name, y->name) > 0;
}

int main(void)
{
    struct item list[] = {
        {"milk", 110}, {"bread", 250}, {"rice", 180}, {"apple", 30}, {"egg", 40}
    };
    const char *const wanted[] = {"apple", "milk", "tea"};
    size_t count = sizeof list / sizeof list[0];

    for (int i = 0; i < 3; i++) {
        struct item key = {wanted[i], 0};
        const struct item *found = bsearch(&key, list, count, sizeof list[0],
                                           compare);

        printf("%s %d\n", found->name, found->cents);
    }
    return 0;
}
```

::: hint
What does `bsearch` demand of the array? And what does it hand back for `tea`?
:::

::: hint
The third is in the last line of `compare`: it never says "smaller".
:::

::: solution
```c file=ex3.c
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

struct item {
    const char *name;
    int cents;
};

static int compare(const void *a, const void *b)
{
    const struct item *x = a;
    const struct item *y = b;

    return strcmp(x->name, y->name);
}

int main(void)
{
    struct item list[] = {
        {"milk", 110}, {"bread", 250}, {"rice", 180}, {"apple", 30}, {"egg", 40}
    };
    const char *const wanted[] = {"apple", "milk", "tea"};
    size_t count = sizeof list / sizeof list[0];

    qsort(list, count, sizeof list[0], compare);
    for (int i = 0; i < 3; i++) {
        struct item key = {wanted[i], 0};
        const struct item *found = bsearch(&key, list, count, sizeof list[0],
                                           compare);

        if (found == NULL) {
            printf("%s: not in the list\n", wanted[i]);
        } else {
            printf("%s %d\n", found->name, found->cents);
        }
    }
    return 0;
}
```

```output for=ex3.c
apple 30
milk 110
tea: not in the list
```

This is the second way to search by name: build a whole element as the key, in which only the name is filled in. The advantage is that the same comparison function serves for sorting and for searching.
:::
:::

::: exercise 4 From an empty file
Write `ex4.c`, which finds the most frequent words. It reads words from `stdin` (at most 1000, each with at most 31 letters; white space separates them), and counts how often each one occurs. Then it prints the words, the most frequent first. For the same count, the alphabet decides:

```
a rose is a rose is a rose
3 a
3 rose
2 is
```

The first line is what you type. (End the input with Ctrl+D.)

A trick makes this easy: first sort all words. Then equal words stand next to each other, and you only have to count each group.

::: hint
Two arrays: `char words[1000][32]`, and an array of `struct entry { const char *word; int count; }`. Read with `scanf("%31s", words[n])`, as long as it hands back 1 and there is still room.
:::

::: hint
Go through the sorted words. If a word is the same as the one before it, increase the count of the last entry. Otherwise, begin a new entry. Then sort the entries with a second comparison function.
:::

::: solution
```c file=ex4.c input="a rose is a rose is a rose\n"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { MAX_WORDS = 1000, WORD_SIZE = 32 };

struct entry {
    const char *word;
    int count;
};

/* The elements are the letters themselves: char[WORD_SIZE]. */
static int compare_words(const void *a, const void *b)
{
    return strcmp(a, b);
}

static int compare_entries(const void *a, const void *b)
{
    const struct entry *x = a;
    const struct entry *y = b;

    if (x->count != y->count) {
        return x->count > y->count ? -1 : 1;
    }
    return strcmp(x->word, y->word);
}

int main(void)
{
    static char words[MAX_WORDS][WORD_SIZE];
    static struct entry entries[MAX_WORDS];
    size_t n = 0;
    size_t used = 0;

    while (n < MAX_WORDS && scanf("%31s", words[n]) == 1) {
        n++;
    }
    qsort(words, n, sizeof words[0], compare_words);
    for (size_t i = 0; i < n; i++) {
        if (used > 0 && strcmp(entries[used - 1].word, words[i]) == 0) {
            entries[used - 1].count++;
        } else {
            entries[used] = (struct entry){words[i], 1};
            used++;
        }
    }
    qsort(entries, used, sizeof entries[0], compare_entries);
    for (size_t i = 0; i < used; i++) {
        printf("%d %s\n", entries[i].count, entries[i].word);
    }
    return 0;
}
```

```output for=ex4.c
a rose is a rose is a rose
3 a
3 rose
2 is
```

```output for=ex4.c input="to be or not to be\n"
to be or not to be
2 be
2 to
1 not
1 or
```

In `compare_words`, `strcmp(a, b)` without stars is right. The elements of `words` are arrays of 32 letters, so the address of an element is the address of its first letter.
:::
:::

::: challenge 5 Suggestions while typing
A search field suggests words as soon as you have typed the first letters. Write `ex5.c`. It contains this sorted table, gets the beginning of a word as an argument, and prints all words that begin with it, in order:

`"bar", "bark", "barn", "base", "bat", "bath", "bean", "bee", "beer", "car", "card"`

```
./ex5 bar
bar
bark
barn
```

If there is none, print `no suggestion` and return 1. Without exactly one argument, print `Usage: ex5 BEGINNING` on `stderr`, and return 2.

Do not go through the whole table. `bsearch` does not help directly, because it gives *any* one of several matches, and you need the first. So write a binary search of your own:

`static size_t first_not_less(const char *const *list, size_t count, const char *text)`

It hands back the index of the first word that is not smaller than `text`, or `count` if there is none. From there on, print as long as the words begin with the text.

::: hint
Two borders, `low = 0` and `high = count`. What must always be true: everything in front of `low` is smaller than `text`, and everything from `high` on is not smaller. The loop runs as long as `low < high`.
:::

::: hint
In the middle, `middle = low + (high - low) / 2`: if this word is smaller than `text`, then `low = middle + 1`, otherwise `high = middle`. At the end, both are equal, and this is the answer. "Begins with" is `strncmp(word, text, strlen(text)) == 0`.
:::

::: solution
```c file=ex5.c args="bar"
#include <stdio.h>
#include <string.h>

static const char *const words[] = {
    "bar", "bark", "barn", "base", "bat", "bath",
    "bean", "bee", "beer", "car", "card"
};

enum { WORDS = sizeof words / sizeof words[0] };

/* The index of the first word that is not smaller than text, or count. */
static size_t first_not_less(const char *const *list, size_t count,
                             const char *text)
{
    size_t low = 0;
    size_t high = count;

    while (low < high) {
        size_t middle = low + (high - low) / 2;

        if (strcmp(list[middle], text) < 0) {
            low = middle + 1;
        } else {
            high = middle;
        }
    }
    return low;
}

int main(int argc, char *argv[])
{
    if (argc != 2) {
        fprintf(stderr, "Usage: ex5 BEGINNING\n");
        return 2;
    }

    size_t length = strlen(argv[1]);
    size_t first = first_not_less(words, WORDS, argv[1]);
    size_t i = first;

    while (i < WORDS && strncmp(words[i], argv[1], length) == 0) {
        printf("%s\n", words[i]);
        i++;
    }
    if (i == first) {
        printf("no suggestion\n");
        return 1;
    }
    return 0;
}
```

```output for=ex5.c
bar
bark
barn
```

```output for=ex5.c args="bee"
bee
beer
```

```output for=ex5.c args="ca"
car
card
```

```output for=ex5.c args="zoo" exit=1
no suggestion
```

```output for=ex5.c args="" exit=2
Usage: ex5 BEGINNING
```

This variant, "the first one that is not smaller", is more useful in practice than `bsearch`. It also tells you where a missing word would have to be inserted.
:::
:::

## Quiz [Core]

```quiz
Q: Why is `return *x - *y;` wrong for `int`?
- [ ] `qsort` accepts only -1, 0 and 1 :: Any negative and any positive number is allowed.
- [ ] It sorts from large to small :: For small numbers, the direction is right.
- [x] The difference can overflow, and then the behaviour is undefined :: Yes. For example 2000000000 - (-2000000000).
why: `(*x > *y) - (*x < *y)` can never overflow.

Q: The array is `const char *names[20]`. What does the comparison function get?
- [x] the addresses of two pointers :: Yes. An element is a pointer, and `qsort` hands over addresses of elements.
- [ ] two strings :: Then `strcmp(a, b)` would be right, but it is not.
- [ ] two indexes :: `qsort` does not talk about indexes.
why: So you need `const char *const *x = a;` and `*x`.

Q: Two players have the same number of points, and `compare` gives 0. In which order do they stand afterwards?
- [ ] As before the sorting :: This would be a stable sort. `qsort` does not promise it.
- [ ] By name :: `compare` knows nothing about names here.
- [x] That is unspecified :: Yes. If it matters, add a second criterion.
why: "Equal" means for `qsort`: it does not matter.

Q: When may you use `bsearch`?
- [ ] Always, but it is slower for unsorted arrays :: In an unsorted array, it simply does not find some elements.
- [x] When the array is sorted in the order of the comparison function :: Yes.
- [ ] Only for numbers :: It works for everything that you can compare.
why: With each step, it throws away the half in which the element cannot be, according to the order.

Q: About how many comparisons does `bsearch` need for one million elements?
- [ ] 1000 :: That would be the square root.
- [ ] 500000 :: That is what a loop from front to back needs on average.
- [x] 20 :: Yes. 2 to the power of 20 is a little more than one million.
why: Each comparison halves what is left.
```

## Summary [Core]

::: summary
- `qsort(array, count, sizeof array[0], compare)` sorts everything. What "smaller" means, you decide.
- The comparison function gets the *addresses* of two elements, and hands back negative, 0 or positive.
- Never subtract. `(x > y) - (x < y)` cannot overflow.
- Several criteria: the most important one that differs decides. Only the last one may give 0.
- `qsort` does not keep the order of equal elements.
- `bsearch` finds things in about 20 steps among a million, but only in a sorted array. The result is an address, or `NULL`.

| To do this | Write this |
|---|---|
| compare numbers | `return (*x > *y) - (*x < *y);` |
| largest first | `return (*x < *y) - (*x > *y);` |
| array of `const char *` | `const char *const *x = a;` and `strcmp(*x, *y)` |
| array of `char[32]` | `strcmp(a, b)` |
| several criteria | `if (x->a != y->a) { return ...; }`, then the next |
| search | `found = bsearch(&key, array, count, sizeof array[0], compare);` |
| index of the result | `found - array` |
:::

You can now sort by numbers, by names, and by dates that are written as three numbers. But where does a program get today's date from? And why does the answer that a computer gives to "What time is it?" consist of a single, gigantic number, which will be too large for many devices in January 2038? This is what the next chapter is about.
