# Sorting

Here are three ways to sort, each with 2000 numbers: once in a mixed order, once already sorted, and once exactly the other way round. The program counts the comparisons:

```c file=contest.c flags="-Wshadow -Wconversion"
#include <stdio.h>
#include <string.h>

enum { N = 2000 };

static long comparisons;

static int less(int a, int b)
{
    comparisons++;
    return a < b;
}

static void insertion_sort(int *items, int n)
{
    for (int i = 1; i < n; i++) {
        int card = items[i];
        int k = i;

        while (k > 0 && less(card, items[k - 1])) {
            items[k] = items[k - 1];
            k--;
        }
        items[k] = card;
    }
}

static void merge_sort(int *items, int n)
{
    static int help[N];
    int middle = n / 2;
    int a = 0;
    int b = middle;

    if (n < 2) {
        return;
    }
    merge_sort(items, middle);
    merge_sort(items + middle, n - middle);
    for (int i = 0; i < n; i++) {
        if (b == n || (a < middle && !less(items[b], items[a]))) {
            help[i] = items[a++];
        } else {
            help[i] = items[b++];
        }
    }
    memcpy(items, help, (size_t)n * sizeof *items);
}

static void quick_sort(int *items, int n)
{
    int low = 0;
    int high = n - 1;

    if (n < 2) {
        return;
    }

    int pivot = items[n / 2];

    while (low <= high) {
        while (less(items[low], pivot)) {
            low++;
        }
        while (less(pivot, items[high])) {
            high--;
        }
        if (low <= high) {
            int swap = items[low];

            items[low++] = items[high];
            items[high--] = swap;
        }
    }
    quick_sort(items, high + 1);
    quick_sort(items + low, n - low);
}

static void test(const char *name, void (*sort)(int *, int))
{
    static int items[N];

    printf("%-10s", name);
    for (int order = 0; order < 3; order++) {
        for (int i = 0; i < N; i++) {
            items[i] = order == 0 ? (int)(i * 7919L % N) : order == 1 ? i : N - i;
        }
        comparisons = 0;
        sort(items, N);
        for (int i = 1; i < N; i++) {
            if (items[i - 1] > items[i]) {
                printf(" WRONG");
                break;
            }
        }
        printf(" %9ld", comparisons);
    }
    printf("\n");
}

int main(void)
{
    printf("%-10s %9s %9s %9s\n", "", "mixed", "sorted", "reversed");
    test("insertion", insertion_sort);
    test("merge", merge_sort);
    test("quick", quick_sort);
    return 0;
}
```

```output for=contest.c
               mixed    sorted  reversed
insertion    1012600      1999   1999000
merge          18126     10864     11088
quick          26539     20010     20018
```

Look at the first line. The simplest method needs a million comparisons for mixed numbers, about forty to fifty times as many as the others. But if the numbers are already sorted, it is by far the best of all.

So there is no "best" sorting method. Each has data that it likes. This chapter shows how the three work, what else distinguishes them, and why `qsort` is mostly the right answer all the same.

::: goals
- Explain insertion sort, merge sort and quicksort
- Know when each of them is good, and when it is bad
- Say what *stable* means, and when one needs it
- Decide between `qsort` and a sort of your own
:::

## Insertion sort: like playing cards [Core]

You hold sorted cards in your left hand. You take the next card from the table and push it into its place: all larger ones move one place to the right.

```c
for (int i = 1; i < n; i++) {
    int card = items[i];
    int k = i;

    while (k > 0 && items[k - 1] > card) {
        items[k] = items[k - 1];
        k--;
    }
    items[k] = card;
}
```

The promise (invariant): before each round, the first `i` elements are sorted among themselves. At the end, `i` is n, so all are sorted.

In the worst case, each card has to pass all the others: 1 + 2 + 3 + ... + (n - 1) steps, so O(n²). But if everything is already sorted, each card stays where it is, after one comparison: O(n). And if every element is only a few places away from its right one, only a few steps are needed for each.

Therefore insertion sort is not a toy. For up to about 20 elements, it is the *fastest* method, because it is so simple. Nearly all large sorting functions use it for small pieces.

## Merge sort: divide and join [Core]

You know merging from [Threads](13-11-threads.md) and [Linked list](14-03-linked-list.md): two sorted rows can be joined into one in a single pass, by always taking the smaller one of the two first elements. The rest is one idea:

1. Divide the array into two halves.
2. Sort each half (in the same way).
3. Merge the two.

A piece with one element is always sorted. There, the recursion ends.

```layers alt="Merge sort of 5 2 9 1. Divided into 5 2 and 9 1, then into single elements. Merged into 2 5 and 1 9, then into 1 2 5 9."
divide | 5 2 9 1 | 
divide | 5 2 | 9 1
merge | 2 5 | 1 9
merge | 1 2 5 9 | 
```

How much work is that? In each level, every element is copied once, so n steps. And how many levels are there? As often as one can halve n: log n. So it is **O(n log n), always**, whatever the data looks like.

The price: one needs a second array of the same size for merging. For linked lists, this is not necessary, because there one only bends arrows. So merge sort is the best method for lists. And it is the only one of the three that also works with files that are larger than the memory: one sorts pieces, writes them out, and merges the files.

## Quicksort: large ones to the right [Core]

Quicksort was invented by Tony Hoare around 1960. It also divides, but in another way. It chooses one element, the **pivot**. Then all smaller ones go to the left, and all larger ones to the right. After that, the two sides are sorted in the same way. Nothing needs to be joined, because nothing on the left is larger than anything on the right.

```c
int pivot = items[n / 2];

while (low <= high) {
    while (items[low] < pivot) {        /* this one may stay, go on */
        low++;
    }
    while (items[high] > pivot) {
        high--;
    }
    if (low <= high) {                  /* both are on the wrong side */
        swap(&items[low], &items[high]);
        low++;
        high--;
    }
}
```

(At the beginning, `low` is the first place and `high` the last one. `swap` exchanges two elements.) Two fingers walk towards each other. `low` stops at an element that is too large for the left side, and `high` at one that is too small for the right side. These two are exchanged. When the fingers have passed each other, the array is divided.

An example with the pivot 5:

| Array | What happens |
|---|---|
| 8 2 5 9 1 | `low` stops at 8, `high` at 1: exchange |
| 1 2 5 9 8 | `low` goes on to 5 and stops, `high` goes back to 5 and stops: exchange with itself |
| 1 2 \| 5 \| 9 8 | the fingers have passed each other. Now sort 1 2 and 9 8. |

On average, quicksort is O(n log n). In the table at the beginning, it needed more *comparisons* than merge sort. Still, it is usually the fastest one, because comparisons are not everything: it needs no second array, copies less, and reads the array from both ends without jumping, which the cache likes.

But there is a **worst case**. If the pivot is always the smallest or largest one, only a single element is split off each time. Then there are n levels in place of log n, so O(n²), and n frames on the stack. If one takes the *first* element as the pivot, this happens with sorted data, which is the most frequent kind of all. With the middle one, sorted data is ideal. But even then, there are special orders that are bad for it, and somebody can build them on purpose.

Good libraries protect themselves. They look at three elements, the first, the last and the one in the middle, and take the one with the middle *value* as the pivot. And they count the depth of the recursion: if it becomes too large, they switch to heapsort, which has no bad case. This mixture is called **introsort**, and the `std::sort` of C++ works like that.

::: mental-model Three teachers sort exam papers
- **Insertion**: one teacher takes one paper after the other and pushes it into the right place of the pile.
- **Merge**: they divide the papers. Each one sorts a small pile. Then two piles at a time are put together, always the lower name from the top of the two.
- **Quick**: one teacher calls: "A to L to the left table, M to Z to the right one!" Then each table does the same again. At the end, the piles are only put on top of each other.

**Where this breaks down:** with real papers, taking out and pushing in costs the same everywhere. In an array, each paper behind the place has to move.
:::

```quiz
Q: Quicksort takes the *first* element as the pivot. Which data is the worst for it?
- [ ] mixed data :: There, the pivot is somewhere in the middle most of the time.
- [x] data that is already sorted :: Yes. The first one is the smallest each time, and only one element is split off.
- [ ] data with few elements :: With few elements, everything is fast.
why: A good pivot divides into two halves of similar size.
```

## Stable or not? [Core]

A list of pupils is sorted by name. Now you sort it by class. Within each class, should the names still be in alphabetical order? With a **stable** method, yes: elements that are *equal* for the comparison keep their order. With another one, they may be mixed up.

```c file=stable.c flags="-Wshadow -Wconversion"
#include <stdio.h>

struct pupil {
    const char *name;
    int class;
};

/* stable: a card only passes those that are really larger */
static void insertion_by_class(struct pupil *p, int n)
{
    for (int i = 1; i < n; i++) {
        struct pupil card = p[i];
        int k = i;

        while (k > 0 && p[k - 1].class > card.class) {
            p[k] = p[k - 1];
            k--;
        }
        p[k] = card;
    }
}

/* not stable: exchanges over long distances */
static void selection_by_class(struct pupil *p, int n)
{
    for (int i = 0; i < n; i++) {
        int smallest = i;

        for (int k = i + 1; k < n; k++) {
            if (p[k].class < p[smallest].class) {
                smallest = k;
            }
        }

        struct pupil help = p[i];

        p[i] = p[smallest];
        p[smallest] = help;
    }
}

static void show(const char *title, const struct pupil *p, int n)
{
    printf("%s", title);
    for (int i = 0; i < n; i++) {
        printf(" %d:%s", p[i].class, p[i].name);
    }
    printf("\n");
}

int main(void)
{
    struct pupil a[] = {{"Ada", 2}, {"Ben", 2}, {"Cleo", 1}, {"Dan", 2}, {"Eve", 1}};
    struct pupil b[] = {{"Ada", 2}, {"Ben", 2}, {"Cleo", 1}, {"Dan", 2}, {"Eve", 1}};

    insertion_by_class(a, 5);
    selection_by_class(b, 5);
    show("insertion:", a, 5);
    show("selection:", b, 5);
    return 0;
}
```

```output for=stable.c
insertion: 1:Cleo 1:Eve 2:Ada 2:Ben 2:Dan
selection: 1:Cleo 1:Eve 2:Ada 2:Dan 2:Ben
```

Both are sorted by class. But in the second line, Ben stands before Ada, and the work of the first sorting is lost. (Selection sort looks for the smallest one each time and exchanges it with the one in front. This exchange has thrown Ada behind Ben.)

Insertion sort and merge sort are stable, if one writes them carefully: with equal elements, the *left* one goes first. In merge sort, this hangs on a single character: with `left <= right`, the left one goes first if both are equal, and with `left < right`, the right one. (In the program at the beginning, this is written as "not `right < left`", which means the same.) Quicksort and heapsort are not stable.

If you need a stable order and only have `qsort`: compare a second criterion as well, such as the name or the original place. You know this from [Sorting and searching with the library](10-06-sorting-and-searching-with-the-library.md).

## All of them side by side [Core]

| | Best case | Average | Worst case | Additional memory | Stable |
|---|---|---|---|---|---|
| insertion | O(n) | O(n²) | O(n²) | O(1) | yes |
| merge | O(n log n) | O(n log n) | O(n log n) | O(n) | yes |
| quick | O(n log n) | O(n log n) | O(n²), if the pivot is bad | stack: O(log n) on average | no |
| heap | O(n log n) | O(n log n) | O(n log n) | O(1) | no |

So what do you take?

```flow alt="Is there a special reason for a sort of your own? No: qsort. Yes: is it because there are at most about 20 elements? Insertion sort. Otherwise: is it a linked list, or must it be stable? Merge sort. Otherwise: is there little memory and a fixed deadline? Heapsort."
Is `qsort` good enough? -yes-> `qsort` [good]
Is `qsort` good enough? -no-> At most about 20 elements? -yes-> insertion sort [good]
At most about 20 elements? -no-> A linked list, or stable? -yes-> merge sort [good]
A linked list, or stable? -no-> heapsort: no bad case, no memory
```

Reasons why `qsort` may not be good enough: on a small chip, you do not know how much memory it takes. It is not stable. And it calls the comparison function through a pointer each time, and the compiler cannot insert it directly into the loop. A sort of your own for `int` can be two to three times as fast. But first measure whether that matters.

::: bug-story A mistake in a famous function
In 2002, Tim Peters wrote a new sorting function for the language Python. It looks for pieces that are already in order, as they often occur in real data, and merges them cleverly. It is stable and very fast, and it was named *Timsort* after him. Later, Java and the phones with Android took it over. So it sorted lists on a very large number of devices, every day, for years.

In 2015, a group of researchers around Stijn de Gouw wanted to show what their tool could do. It can *prove* that a program is right, for every possible input. As an example, they chose this function, because it was well known and well tested.

The proof did not succeed. The function keeps a small list of the pieces that still have to be merged. After each merge, their lengths should follow a certain rule: each piece must be longer than the next two together. From this rule, somebody had calculated how long the list can become at most. But the function checked the rule only for the last few pieces. With very special data, it was broken further in front. Then there were more pieces than calculated, and in Java, the program stopped with an error message. The researchers even wrote a program that produces such data.

The error had already been reported in 2013, and somebody had simply made the list a little longer. This made it rarer, but did not remove the cause. Now the researchers could show the cause and offer a real repair. So a mistake that years of use had not explained was found by people who wanted to prove that there was none.
:::

## Mistakes everyone makes [Core]

::: mistake A comparison that contradicts itself
```c
return rand() % 2 ? 1 : -1;     /* "shuffles the array": BROKEN */
return a <= b ? -1 : 1;         /* says "smaller" for equal ones: BROKEN */
```

**What you see:** mostly a sorted array. With some sorting functions, a crash.

**Why:** a sorting function relies on the answers fitting together. If a is before b, then b must not be before a. A quicksort that relies on the pivot as a "stop sign" can otherwise walk out of the array.

**How to avoid it:** for equal elements, a function for `qsort` returns 0. A function such as `less(a, b)` returns false for them. For shuffling, there is the right method from [Random numbers](10-05-random-numbers.md).
:::

::: mistake Writing <= in the inner loops of quicksort
```c
while (items[low] <= pivot) {   /* BROKEN - do not copy */
    low++;
}
```

**What you see:** with an array in which all elements are equal, it reads behind the end.

**Why:** with `<`, the finger stops at every element that is equal to the pivot or larger. There is always at least one: at first the pivot itself, and later the elements that have been exchanged to this side. With `<=`, it walks past all equal ones, and nothing stops it.

**How to avoid it:** stop at equal elements, and exchange them. This looks like useless work. But it also divides an array with many equal ones into two *halves*, and so prevents O(n²).
:::

Some shorter ones:

- **The recursion for a piece of the wrong size.** `quick_sort(items, high)` is wrong. The function wants the *number* of elements, and from place 0 to place `high`, there are `high + 1`.
- **Testing only that it is sorted.** An array full of zeros is sorted, too. Check also that all elements are still there, for example with the sum, or by comparing with the result of `qsort`.
- **Sorting large structures.** Each exchange copies all bytes. Sort an array of addresses or indexes.
- **Sorting again after each new element.** Insert it into the right place, or collect them and sort once.

::: tip Which inputs should a test contain?
Empty, one element, two in both orders, all equal, sorted, reversed, many equal ones, and a few hundred random arrays of random length. If it survives this, it is probably right. A wrong sort nearly always fails with "all equal" or with two elements.
:::

::: in-firmware The median against spikes
A sensor sometimes delivers a nonsensical value, a spike. An average is ruined by it. So one takes the last 5 readings, sorts a *copy*, and uses the middle one: the **median**. A single spike then has no influence at all. For 5 values, insertion sort needs at most 10 comparisons, 10 lines of code and 20 bytes. This is where you will most often sort by yourself.
:::

::: wondering
**Can sorting be faster than O(n log n)?** Not by comparing, this has been proved. But if one knows more about the values, one can do without comparisons. The next section shows it.

**Why does quicksort have the better name, although its worst case is bad?** Because of its small constant factor. And with a protected pivot, the bad case practically never occurs.

**Is there a `mergesort` in C?** The BSD systems and macOS have one in their library. The standard has only `qsort`. By the way, the `qsort` of glibc was a merge sort for a long time.
:::

## Without a single comparison [Deeper]

If there are only few different values, for example grades from 1 to 6 or bytes from 0 to 255, one *counts* how often each one occurs, and then writes them down in order:

```c file=counting.c flags="-Wshadow -Wconversion"
#include <stdio.h>
#include <string.h>

static void sort_bytes(unsigned char *bytes, size_t n)
{
    size_t times[256] = {0};
    size_t place = 0;

    for (size_t i = 0; i < n; i++) {
        times[bytes[i]]++;
    }
    for (int value = 0; value < 256; value++) {
        memset(bytes + place, value, times[value]);
        place += times[value];
    }
}

int main(void)
{
    unsigned char text[] = "sorting without comparing";

    sort_bytes(text, strlen((const char *)text));
    printf("[%s]\n", (const char *)text);
    return 0;
}
```

```output for=counting.c
[  acgghiiimnnoooprrstttuw]
```

This is **counting sort**, and it is O(n). For larger numbers, one does it digit by digit: first sort by the lowest byte, then by the next one, and so on, each time with a *stable* method. Because it is stable, each round keeps the order of the rounds before for those that are equal now. So after four rounds, 32-bit numbers are sorted. This is called **radix sort**. For millions of whole numbers, it is faster than quicksort. For texts of different length or your own comparison, it does not fit.

## Fine points [Expert]

- In the worst case, no method that compares can manage with fewer than about n · log2(n) - 1.44 · n comparisons. For 2000 elements, this is about 19,000. Merge sort comes very close to it.
- To keep quicksort's stack small even in bad cases, sort the *smaller* side with recursion, and the larger one with a loop. Then the depth is at most log n.
- With many equal elements, a division into *three* parts (smaller, equal, larger) is best. The equal ones are then finished. Dijkstra described it as the problem of the Dutch flag.
- In October 2023, the developers of glibc replaced the merge sort in `qsort` by an introsort without additional memory. In January 2024, they took this back. One of the reasons: many programs relied on `qsort` being stable, although nobody had ever promised it.
- For 3 to 5 elements, there are fixed sequences of instructions. In 2023, a program of the company DeepMind found slightly shorter ones than the best ones known before. They are now in the C++ library of LLVM.

## Exercises [Core]

Save your answers in `my-work/14-11/`, and check them from there with
`python3 ../../tools/try.py 14-11 1`.

::: exercise 1 Predict, then sort the other way
This program shows the array after each round of insertion sort. What does it print?

```c file=ex1-start.c
#include <stdio.h>

int main(void)
{
    int items[] = {3, 1, 4, 2};

    for (int i = 1; i < 4; i++) {
        int card = items[i];
        int k = i;

        while (k > 0 && items[k - 1] > card) {
            items[k] = items[k - 1];
            k--;
        }
        items[k] = card;
        printf("%d%d%d%d ", items[0], items[1], items[2], items[3]);
    }
    printf("\n");
    return 0;
}
```

```output for=ex1-start.c predict
1342 1342 1234
```

Change one character, so that it sorts from the largest to the smallest. Then it prints `3142 4312 4321 `. Save it as `ex1.c`.

::: hint
First round: the card is the 1.
:::

::: solution
```c file=ex1.c flags="-Wshadow -Wconversion"
#include <stdio.h>

int main(void)
{
    int items[] = {3, 1, 4, 2};

    for (int i = 1; i < 4; i++) {
        int card = items[i];
        int k = i;

        while (k > 0 && items[k - 1] < card) {
            items[k] = items[k - 1];
            k--;
        }
        items[k] = card;
        printf("%d%d%d%d ", items[0], items[1], items[2], items[3]);
    }
    printf("\n");
    return 0;
}
```

```output for=ex1.c
3142 4312 4321
```

In the second round of the first program, nothing moves: the 4 is already at the right place. That is the good case of insertion sort.
:::
:::

::: exercise 2 Complete the merging
Complete `merge`. It joins `items[0]` to `items[middle - 1]` and `items[middle]` to `items[n - 1]`, which are both sorted, into `help`, and copies the result back. For equal keys, the one from the left half goes first. Save it as `ex2.c`.

```c file=ex2-starter.c starter
#include <stdio.h>
#include <string.h>

struct item {
    int key;
    char mark;
};

static void merge(struct item *items, int middle, int n, struct item *help)
{
    /* your code here */
    (void)items;
    (void)middle;
    (void)n;
    (void)help;
}

static void merge_sort(struct item *items, int n, struct item *help)
{
    if (n < 2) {
        return;
    }
    merge_sort(items, n / 2, help);
    merge_sort(items + n / 2, n - n / 2, help);
    merge(items, n / 2, n, help);
}

int main(void)
{
    struct item items[] = {{3, 'a'}, {1, 'a'}, {3, 'b'}, {2, 'a'}, {1, 'b'}, {3, 'c'}, {1, 'c'}};
    struct item help[7];

    merge_sort(items, 7, help);
    for (int i = 0; i < 7; i++) {
        printf("%d%c ", items[i].key, items[i].mark);
    }
    printf("\n");
    return 0;
}
```

It should print `1a 1b 1c 2a 3a 3b 3c `.

::: hint
Two places, `a = 0` and `b = middle`. In each round, one element goes to `help`. When is it the one at `a`?
:::

::: hint
One of the halves is used up first. Then only the other one is left.
:::

::: solution
```c file=ex2.c flags="-Wshadow -Wconversion"
#include <stdio.h>
#include <string.h>

struct item {
    int key;
    char mark;
};

static void merge(struct item *items, int middle, int n, struct item *help)
{
    int a = 0;
    int b = middle;

    for (int i = 0; i < n; i++) {
        if (b == n || (a < middle && items[a].key <= items[b].key)) {
            help[i] = items[a++];
        } else {
            help[i] = items[b++];
        }
    }
    memcpy(items, help, (size_t)n * sizeof *items);
}

static void merge_sort(struct item *items, int n, struct item *help)
{
    if (n < 2) {
        return;
    }
    merge_sort(items, n / 2, help);
    merge_sort(items + n / 2, n - n / 2, help);
    merge(items, n / 2, n, help);
}

int main(void)
{
    struct item items[] = {{3, 'a'}, {1, 'a'}, {3, 'b'}, {2, 'a'}, {1, 'b'}, {3, 'c'}, {1, 'c'}};
    struct item help[7];

    merge_sort(items, 7, help);
    for (int i = 0; i < 7; i++) {
        printf("%d%c ", items[i].key, items[i].mark);
    }
    printf("\n");
    return 0;
}
```

```output for=ex2.c
1a 1b 1c 2a 3a 3b 3c
```

The `<=` makes it stable. With `<`, the result would still be sorted by key, but the letters would be mixed up.
:::
:::

::: exercise 3 The quicksort that takes the wrong one
This quicksort divides with only *one* finger. It puts the pivot at place 0. Then it goes through the rest, and exchanges each smaller element to the front. `border` counts them. At the end, the pivot is exchanged into the place between the two sides. It works with mixed numbers. But with 5000 sorted ones, it needs more than 12 million comparisons, and with 5 million, it would overflow the stack. Repair it with *one* small change. The program should print `sorted, fast`. Save it as `ex3.c`.

```c file=ex3-starter.c starter
#include <stdio.h>

enum { N = 5000 };

static long comparisons = 0;

static void swap(int *a, int *b)
{
    int help = *a;

    *a = *b;
    *b = help;
}

static void quick_sort(int *items, int n)
{
    if (n < 2) {
        return;
    }

    int pivot = items[0];
    int border = 0;             /* so many are smaller than the pivot */

    for (int i = 1; i < n; i++) {
        comparisons++;
        if (items[i] < pivot) {
            border++;
            swap(&items[i], &items[border]);
        }
    }
    swap(&items[0], &items[border]);
    quick_sort(items, border);
    quick_sort(items + border + 1, n - border - 1);
}

int main(void)
{
    static int items[N];
    int sorted = 1;

    for (int i = 0; i < N; i++) {
        items[i] = i;
    }
    quick_sort(items, N);
    for (int i = 1; i < N; i++) {
        sorted = sorted && items[i - 1] <= items[i];
    }
    printf("%s, %s\n", sorted ? "sorted" : "wrong", comparisons < 100000 ? "fast" : "slow");
    return 0;
}
```

::: hint
The function expects the pivot at place 0. But nobody says that it has to be the one that was there from the beginning.
:::

::: solution
```c file=ex3.c flags="-Wshadow -Wconversion"
#include <stdio.h>

enum { N = 5000 };

static long comparisons = 0;

static void swap(int *a, int *b)
{
    int help = *a;

    *a = *b;
    *b = help;
}

static void quick_sort(int *items, int n)
{
    if (n < 2) {
        return;
    }

    swap(&items[0], &items[n / 2]);

    int pivot = items[0];
    int border = 0;             /* so many are smaller than the pivot */

    for (int i = 1; i < n; i++) {
        comparisons++;
        if (items[i] < pivot) {
            border++;
            swap(&items[i], &items[border]);
        }
    }
    swap(&items[0], &items[border]);
    quick_sort(items, border);
    quick_sort(items + border + 1, n - border - 1);
}

int main(void)
{
    static int items[N];
    int sorted = 1;

    for (int i = 0; i < N; i++) {
        items[i] = i;
    }
    quick_sort(items, N);
    for (int i = 1; i < N; i++) {
        sorted = sorted && items[i - 1] <= items[i];
    }
    printf("%s, %s\n", sorted ? "sorted" : "wrong", comparisons < 100000 ? "fast" : "slow");
    return 0;
}
```

```output for=ex3.c
sorted, fast
```

This form of dividing with one finger (after Nico Lomuto) is shorter than the one in the text. But if *all* elements are equal, it is always O(n²), whichever pivot one takes, because no element is smaller. The form with two fingers does not have this problem.
:::
:::

::: exercise 4 From an empty file
Write `ex4.c`, a filter for a sensor. It reads whole numbers from the input until the end. For each one, it prints the median of the last five values, separated by spaces. As long as there are fewer than five, it takes those that are there. With an even number, it takes the smaller one of the two in the middle. For the input `20 21 900 22 21 20 -50 23`, it prints

```
20 20 21 21 21 21 21 21 
```

The last five values must remain in the order of their arrival. So sort a copy.

::: hint
Keep the values in a ring with five places. The order in the ring does not matter for the sorting.
:::

::: hint
With `n` values in the sorted copy, the median is at place `(n - 1) / 2`.
:::

::: solution
```c file=ex4.c flags="-Wshadow -Wconversion" input="20 21 900 22 21 20 -50 23\n"
#include <stdio.h>
#include <string.h>

enum { LAST = 5 };

static int median(const int *values, int n)
{
    int sorted[LAST];

    memcpy(sorted, values, (size_t)n * sizeof *values);
    for (int i = 1; i < n; i++) {
        int card = sorted[i];
        int k = i;

        while (k > 0 && sorted[k - 1] > card) {
            sorted[k] = sorted[k - 1];
            k--;
        }
        sorted[k] = card;
    }
    return sorted[(n - 1) / 2];
}

int main(void)
{
    int ring[LAST];
    int count = 0;              /* never more than LAST */
    int next = 0;
    int value = 0;

    while (scanf("%d", &value) == 1) {
        ring[next] = value;
        next = (next + 1) % LAST;
        if (count < LAST) {
            count++;
        }
        printf("%d ", median(ring, count));
    }
    printf("\n");
    return 0;
}
```

```output for=ex4.c
20 21 900 22 21 20 -50 23
20 20 21 21 21 21 21 21
```

```output for=ex4.c input="1 1000 1000 1 1 1\n"
1 1000 1000 1 1 1
1 1 1000 1 1 1
```

Neither 900 nor -50 shows in the output. An average would have jumped to 196 with the 900.
:::
:::

::: challenge 5 The k-th smallest, without sorting everything
Which value would stand at place k if the array were sorted? For this, one need not sort everything. Divide as in quicksort. After that, you know in which side the place k lies, and go on only *there*. This method is called **quickselect**, and also comes from Hoare.

Write `ex5.c`. It reads k (counted from 0), then the number n (1 to 100,000), and then n whole numbers. It prints the k-th smallest one. Your function may use neither recursion nor `qsort`. If the input is wrong, or if k is not from 0 to n - 1, end with 1. For the input `2 7  9 1 8 1 5 7 3`, it prints 3.

::: hint
Keep the range in which the place must lie: `first` and `last`. Dividing with the two fingers from the text leaves three ranges: `first` to `high`, `low` to `last`, and possibly one element between them.
:::

::: hint
If `k <= high`, go on in the left range. If `k >= low`, in the right one. Otherwise, you have found it.
:::

::: solution
```c file=ex5.c flags="-Wshadow -Wconversion" input="2 7  9 1 8 1 5 7 3\n"
#include <stdio.h>

enum { MOST = 100000 };

/* Changes the order of the array. k must be from 0 to n - 1. */
static int kth_smallest(int *items, int n, int k)
{
    int first = 0;
    int last = n - 1;

    while (first < last) {
        int pivot = items[first + (last - first) / 2];
        int low = first;
        int high = last;

        while (low <= high) {
            while (items[low] < pivot) {
                low++;
            }
            while (items[high] > pivot) {
                high--;
            }
            if (low <= high) {
                int help = items[low];

                items[low++] = items[high];
                items[high--] = help;
            }
        }
        if (k <= high) {
            last = high;
        } else if (k >= low) {
            first = low;
        } else {
            break;
        }
    }
    return items[k];
}

int main(void)
{
    static int items[MOST];
    int k = 0;
    int n = 0;

    if (scanf("%d %d", &k, &n) != 2 || n < 1 || n > MOST || k < 0 || k >= n) {
        return 1;
    }
    for (int i = 0; i < n; i++) {
        if (scanf("%d", &items[i]) != 1) {
            return 1;
        }
    }
    printf("%d\n", kth_smallest(items, n, k));
    return 0;
}
```

```output for=ex5.c
2 7  9 1 8 1 5 7 3
3
```

```output for=ex5.c input="0 1  42\n"
0 1  42
42
```

```output for=ex5.c input="4 5  3 3 3 3 3\n"
4 5  3 3 3 3 3
3
```

```output for=ex5.c input="5 5  1 2 3 4 5\n" exit=1
5 5  1 2 3 4 5
```

On average, half of the rest is thrown away each time: n + n/2 + n/4 + ... is less than 2n. So it is O(n), and faster than sorting. For the median of a million values, this is the usual method.
:::
:::

## Quiz [Core]

```quiz
Q: An array is nearly sorted: each element is at most two places away from its right one. Which method is best?
- [x] insertion sort :: Yes. Each element moves by two places at most, so it is O(n).
- [ ] quicksort :: It would divide everything log n times all the same.
- [ ] heapsort :: It first destroys the order completely.
why: Insertion sort makes use of order that is already there.

Q: What does it mean that a sorting method is stable?
- [ ] It never crashes :: This should be so for every method.
- [ ] It always needs the same time :: This has nothing to do with it.
- [x] Elements that are equal for the comparison keep their order :: Yes. So one can sort by one criterion after the other.
why: Important if the elements consist of more than the key.

Q: What is the disadvantage of merge sort with arrays?
- [ ] a bad worst case :: It is always O(n log n).
- [x] It needs a second array of the same size :: Yes. On a small chip, this can rule it out.
- [ ] It is not stable :: It is, if the left one goes first with equal elements.
why: With linked lists, this disadvantage does not exist.

Q: Why does quicksort stop at elements that are equal to the pivot, and exchange them?
- [ ] to be stable :: It is not stable in any case.
- [x] so that no finger runs out of the array, and so that many equal elements are divided in half :: Yes. Both at once.
- [ ] out of habit :: With `<=`, it would be wrong.
why: Many equal elements are frequent, for example ages or zeros.

Q: You have to sort 300 structures once, when the program starts. What do you do?
- [x] `qsort` with a comparison function :: Yes. Three lines, tested, and finished in a moment.
- [ ] write a quicksort with a protected pivot :: Much work and many possibilities for mistakes, for nothing.
- [ ] use radix sort, because it is O(n) :: With 300 elements, nobody notices the class.
why: A sort of your own needs a reason.
```

## Summary [Core]

::: summary
- Insertion sort: O(n²), but the best for few or nearly sorted elements.
- Merge sort: always O(n log n), stable, needs a second array. Ideal for lists and files.
- Quicksort: usually the fastest, not stable, O(n²) with a bad pivot. So take the middle one, never the first one.
- Stable means that equal elements keep their order.
- Take `qsort`, unless you have a reason that you can name.

| To do this | Write this |
|---|---|
| push a card in | `while (k > 0 && items[k - 1] > card) { items[k] = items[k - 1]; k--; }` |
| merge, stable | take the left one if `a <= b` |
| divide | `while (x[low] < pivot) low++; while (x[high] > pivot) high--;`, exchange, go on |
| few different values | count them |
| the k-th smallest | divide, and go on only in one side |
| test | is it sorted, *and* are all elements still there? |
:::

Until now, everything was in a row or in a tree. But many things in the world are connected crosswise: streets, friends, tasks that wait for each other. For these, one needs the last and most general structure of this part. It began with a walk over seven bridges.
