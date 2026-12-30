# Arrays and functions

In [Part 4](04-02-prototypes-and-copies.md), you learned a rule without any exception: a function gets copies, and it cannot change the variables of its caller. What does this program print, then?

```c file=surprise.c
#include <stdio.h>

void clear_number(int n)
{
    n = 0;
    printf("in clear_number: %d\n", n);
}

void clear_list(int list[], int count)
{
    for (int i = 0; i < count; i++) {
        list[i] = 0;
    }
}

int main(void)
{
    int number = 7;
    int numbers[3] = {7, 7, 7};

    clear_number(number);
    clear_list(numbers, 3);
    printf("%d\n", number);
    printf("%d %d %d\n", numbers[0], numbers[1], numbers[2]);
    return 0;
}
```

```output for=surprise.c
in clear_number: 0
7
0 0 0
```

(`int list[]`, with empty brackets, is how you write a parameter for an array. In the call, you write only the name of the array: `clear_list(numbers, 3)`.)

In the function, `n` became 0, but the 7 in `main` has survived. The array has not. Is the rule wrong? No, it still holds, but you need to know *what* is copied. It is not the array.

::: goals
- Say what really arrives in a function when you hand it an array
- Always hand over the length as well, and know why
- Protect an array with `const`
- Write the patterns "sum", "largest" and "search" without thinking long
:::

## What arrives [Core]

An array can have a million elements. Copying it with each call would take time and memory. So C does something different: it hands over only the information **where the array begins**, that is, the address of the first element. This address is copied, and so the old rule holds.

But with this address, the function can reach the *real* elements. There is only one array, and it belongs to the caller:

```memory-diagram title="The function works on the array of main"
# During the call of clear_list
[main]
numbers[0] | 1000 | 7
numbers[1] | 1004 | 7
numbers[2] | 1008 | 7
[clear_list]
list | 1040 | 1000 -> main.numbers[0]
count | 1048 | 3
```

`list` contains only the address 1000. And `list[2]` means: from this address, go two elements further. So it is exactly the place that is called `numbers[2]` in `main`.

This change from "whole array" to "address of the first element" is called **decay**: the array "decays" to an address. It happens nearly everywhere where you write the name of an array alone. (The most important exception is `sizeof numbers`: there, the whole array is meant. That is why `sizeof` works in the function in which the array was declared.) What such an address is exactly, and what else you can do with it, is the topic of [Part 6](06-01-addresses-and-pointers.md). For now, one sentence is enough:

**A function that gets an array works on the original.**

That is practical, because a function can fill an array, sort it or change it. And it is dangerous, because it can also do that when you do not expect it.

::: mental-model The address of the house
You want a painter to work in your street. You do not send the painter a copy of all the houses. You write the address of the first house on a slip of paper. If the painter paints a door red, your real door is red.

On the slip of paper, there is no information about how many houses belong to you. The painter has to be told.

**Where this breaks down:** a painter would see where your street ends. A function cannot see where your array ends. If it is told "5 houses", but there are only 3, it paints other people's houses.
:::

## The length has to come along [Core]

The address says only where the array begins. So the function cannot know how long it is. Also `sizeof` does not help any more:

```c file=wrong-size.c broken
#include <stdio.h>

int count_elements(int list[])
{
    return (int)(sizeof list / sizeof list[0]);
}

int main(void)
{
    int numbers[10] = {0};

    printf("in main:         %zu\n", sizeof numbers / sizeof numbers[0]);
    printf("in the function: %d\n", count_elements(numbers));
    return 0;
}
```

```output for=wrong-size.c
in main:         10
in the function: 2
```

```output for=wrong-size.c tool=compiler
wrong-size.c: In function ‘count_elements’:
wrong-size.c:5:25: warning: ‘sizeof’ on array function parameter ‘list’ will return size of ‘int *’ [-Wsizeof-array-argument]
    5 |     return (int)(sizeof list / sizeof list[0]);
      |                         ^~~~
wrong-size.c:3:24: note: declared here
    3 | int count_elements(int list[])
      |                    ~~~~^~~~~~
```

In the function, `sizeof list` is the size of an *address*, and on your PC, this is 8 bytes. `sizeof list[0]` is the size of one `int`, 4 bytes. 8 / 4 is 2. The array has 10 elements, though, and the result would be 2 for *every* array of `int`, whether it has 3 elements or a million. GCC notices it, and the warning says exactly that: `sizeof` on an array parameter returns the size of `int *`, which is the type "address of an `int`".

You may even write a number into the brackets of the parameter: `int list[10]`. It has no effect. The compiler ignores it. It is no more than a note for people.

So the rule is: **with each array, hand over its length.** Always as a pair. It is best to let the compiler calculate it, in the function in which the array was declared:

```c file=total.c
#include <stdio.h>

long long total(const int list[], size_t count)
{
    long long sum = 0;

    for (size_t i = 0; i < count; i++) {
        sum += list[i];
    }
    return sum;
}

int main(void)
{
    int week[] = {12, 15, 21, 24, 19, 14, 9};
    int weekend[] = {21, 24};

    printf("%lld\n", total(week, sizeof week / sizeof week[0]));
    printf("%lld\n", total(weekend, sizeof weekend / sizeof weekend[0]));
    printf("%lld\n", total(week, 3));
    return 0;
}
```

```output for=total.c
114
45
48
```

That the length is separate also has an advantage: the same function works for each size, and even for only a part of an array, as in the last line.

(In some short examples below, the length is written as a number, such as `find(rooms, 4, 109)`, so that the line stays short. In a real program, do not do that.)

The type for the length is `size_t`. Many programs use `int` instead, and for small arrays, both are fine. In this book, you will see both. With `size_t`, take care when you count backwards: it never gets below 0, but goes round to the largest value.

```quiz
Q: `void f(int a[5])` is called with an array of 3 elements. What happens?
- [ ] The compiler reports an error, because the sizes do not match :: The size in the parameter is ignored. Newer versions of GCC warn in simple cases.
- [x] It is called, and if it uses `a[3]`, the behaviour is undefined :: Yes. The number in the brackets protects nobody.
- [ ] The missing elements are filled with 0 :: Nobody fills anything. The function gets only an address.
why: Only the address of the first element arrives. The length must be handed over separately.
```

## const as a promise [Core]

`total` has a `const` in front of the parameter. It says: this function only *reads* the array. This is useful for two people. The caller sees in the prototype that the data are safe. And you get an error if you break the promise by accident:

```c file=promise.c should-fail
#include <stddef.h>

int largest(const int list[], size_t count)
{
    for (size_t i = 1; i < count; i++) {
        if (list[i] > list[0]) {
            list[0] = list[i];
        }
    }
    return list[0];
}
```

```output for=promise.c tool=compiler
promise.c: In function ‘largest’:
promise.c:7:21: error: assignment of read-only location ‘*list’
    7 |             list[0] = list[i];
      |                     ^
```

(GCC writes `*list` for `list[0]`. Both mean the first element.) This function would find the right number, but on the way, it would destroy the first element of its caller. With `const`, it does not get that far.

So make it a habit: **every array parameter gets a `const`, unless the function is supposed to change the array.** In a well-written program, the prototype alone tells you who changes what:

| Prototype | Says |
|---|---|
| `int largest(const int list[], size_t count);` | only looks |
| `void sort(int list[], size_t count);` | changes the array |
| `void copy(int to[], const int from[], size_t count);` | writes to `to` and reads from `from` |

## The patterns [Core]

Nearly everything that programs do with arrays consists of a few patterns. Learn to recognise them, and you will not have to think them out each time.

### Accumulate: from all elements, one value

Begin with the value for "nothing", and add each element. For a sum, this is 0. You have seen it above.

### Find the largest

Begin with the *first element* as the largest so far, and not with the value 0. Otherwise it goes wrong if all values are negative. (In the program, `best` begins with 0. That is not a value, but the *index* of the first element.) And the array must not be empty:

```c file=largest.c
#include <assert.h>
#include <stdio.h>

/* Hands back the index of the largest element. count must be above 0. */
size_t index_of_largest(const int list[], size_t count)
{
    size_t best = 0;

    assert(count > 0);
    for (size_t i = 1; i < count; i++) {
        if (list[i] > list[best]) {
            best = i;
        }
    }
    return best;
}

int main(void)
{
    int frost[] = {-7, -3, -12, -5};
    size_t where = index_of_largest(frost, 4);

    printf("warmest: %d, on day %zu\n", frost[where], where + 1);
    return 0;
}
```

```output for=largest.c
warmest: -3, on day 2
```

This function hands back the *index* and not the value. If you know the index, you also have the value: `frost[where]`. If you only knew the value, you would have to search for the index again. (Day 1 has the index 0. That is why the program prints `where + 1`.)

### Search

Look at one element after the other, and stop as soon as you have found it. What do you hand back if it is not there? An index that cannot exist. Usually, that is -1. So here, the type must be `int`, because a `size_t` cannot be negative:

```c file=search.c
#include <stdio.h>

/* Hands back the index of the first match, or -1. */
int find(const int list[], int count, int wanted)
{
    for (int i = 0; i < count; i++) {
        if (list[i] == wanted) {
            return i;
        }
    }
    return -1;
}

int main(void)
{
    int rooms[] = {101, 104, 109, 212};

    printf("%d\n", find(rooms, 4, 109));
    printf("%d\n", find(rooms, 4, 300));
    return 0;
}
```

```output for=search.c
2
-1
```

The `return -1` stands *after* the loop. Only when all elements have been looked at do you know that it is missing. Before you use the result as an index, ask whether it is -1.

```flow alt="Search. Is there another element? If no, hand back -1. If yes: is it the wanted one? If yes, hand back the index. If no, go to the next one."
Is there one more element? -no-> Hand back -1: all were looked at
Is there one more element? -yes-> Is it the one I want? -yes-> Hand back its index
Is it the one I want? -no-> Go to the next element -> Is there one more element?
```

### Count, and filter

Count: a counter that begins at 0, and an `if` in the loop. Filter: copy only certain elements. For that, you need *two* indexes, one for reading and one for writing, because they move at different speeds:

```c file=filter.c
#include <stdio.h>

/* Copies the values from low to high. Hands back how many there were.
   to must have room for count elements. */
size_t keep_range(int to[], const int from[], size_t count, int low, int high)
{
    size_t used = 0;

    for (size_t i = 0; i < count; i++) {
        if (from[i] >= low && from[i] <= high) {
            to[used] = from[i];
            used++;
        }
    }
    return used;
}

int main(void)
{
    int measured[] = {21, 999, 22, 20, -300, 23};
    int good[6] = {0};
    size_t n = keep_range(good, measured, 6, -50, 60);

    printf("%zu good values:", n);
    for (size_t i = 0; i < n; i++) {
        printf(" %d", good[i]);
    }
    printf("\n");
    return 0;
}
```

```output for=filter.c
4 good values: 21 22 20 23
```

This is how the two indexes move. `i` goes through all six places of `from`. `used` goes one step further only when a value has been copied:

```layers alt="from holds 21, 999, 22, 20, minus 300, 23 at the indexes 0 to 5. 21 goes to place 0 of to, 999 is left out, 22 goes to place 1, 20 to place 2, minus 300 is left out, and 23 goes to place 3. At the end, used is 4."
`i` | 0 | 1 | 2 | 3 | 4 | 5
`from[i]` | 21 | 999 | 22 | 20 | -300 | 23
goes to | `to[0]` | - | `to[1]` | `to[2]` | - | `to[3]`
`used` after it | 1 | 1 | 2 | 3 | 3 | 4
```

::: in-firmware Buffer and length
The part of a program that talks to the hardware is called a *driver*. In every driver, you find this pair: `uart_send(const uint8_t data[], size_t length)`. It sends bytes over a wire. The first parameter says where the bytes begin, and the second one, how many there are.

If the length is too large, the function sends whatever lies behind the array, as in the [Heartbleed](05-02-arrays.md) story. If it is a function that *receives* bytes, it overwrites the memory behind the array. So a good driver function checks the length first, before it touches a single byte.
:::

## Mistakes everyone makes [Core]

::: mistake Giving up too early
```c file=early.c broken
#include <stdio.h>

int find(const int list[], int count, int wanted)
{
    for (int i = 0; i < count; i++) {
        if (list[i] == wanted) {
            return i;
        } else {
            return -1;
        }
    }
    return -1;
}

int main(void)
{
    int rooms[] = {101, 104, 109, 212};

    printf("%d\n", find(rooms, 4, 109));
    return 0;
}
```

```output for=early.c
-1
```

**What you see:** -1, although 109 is in the list.

**Why:** the `else` ends the function after the *first* element. One element that does not fit proves nothing about the others.

**Fixed:** remove the `else`. "Not found" is said only after the loop.

**How to avoid it:** you know "yes" as soon as you find it. You know "no" only at the end.
:::

::: mistake Handing back a local array
In this program, you see a `*` that you do not know yet. `int *` means "address of an `int`". You do not need more than that here.

```c file=return-array.c broken
#include <stdio.h>

int *make_list(void)
{
    int list[3] = {1, 2, 3};

    return list;
}

int main(void)
{
    int *numbers = make_list();

    if (numbers == NULL) {        /* NULL: "no address" */
        printf("no array arrived\n");
    }
    return 0;
}
```

```output for=return-array.c
no array arrived
```

```output for=return-array.c tool=compiler
return-array.c: In function ‘make_list’:
return-array.c:7:12: warning: function returns address of local variable [-Wreturn-local-addr]
    7 |     return list;
      |            ^~~~
```

**What you see:** a warning, and no array arrives. GCC hands back "no address" in this case. Other compilers hand back the old address, and that is even worse.

**Why:** the array lives only until the function ends. Its address would lead to a house that has been torn down.

**Fixed:** the *caller* creates the array and hands it over, and the function fills it, as `keep_range` does.

**How to avoid it:** a function cannot hand back an array in C. Remember "the caller brings the box, and the function fills it".
:::

Some shorter ones:

- **`f(numbers[0])` in place of `f(numbers)`.** This hands over a single `int` and not the array. GCC reports that the function expects an address and gets an `int`.
- **`f(int numbers[])` in the call.** The type and the brackets belong only in the declaration of the function.
- **The wrong length.** `total(week, sizeof week)` hands over the number of bytes, and so the function runs far beyond the end.
- **The largest value, beginning with 0.** For -7, -3 and -12, you get 0, a value that does not exist in the list.

::: wondering
**Why does `scanf("%d", &n)` need a `&`, but `clear_list(numbers, 3)` does not?** Because the name of an array already becomes the address of its beginning. For a single variable, you have to ask for the address with `&`. It is the same thing in both cases: the function gets a place, and can change it.

**Can I protect my array if the function has no `const`?** Not directly. Make a copy of the array first, with a loop, and hand over the copy.

**Why -1, and not simply 0, for "not found"?** Because 0 is a valid index: the first element. A value for "nothing" must be one that can never be a real answer.
:::

::: tip Write the empty case first
For each function with an array, ask: what should happen if `count` is 0? The sum is 0, the search says -1, and the largest value does not exist. If you decide this first, you write the loop correctly almost by itself. And write the `assert` for it at once.
:::

::: fun-fact C's biggest mistake?
If you ask experienced programmers for the greatest mistake in the design of C, you will hear different answers. Walter Bright, who has written C compilers himself and invented the language D, published his in 2009. It is not the missing check of the index. It is that an array *forgets its length* when it is handed to a function.

In `count_elements` above, you saw what he means: the function gets the address, and cannot find out how long the array is.

He suggested a tiny addition to the language, with which address and length would travel together as one thing. It never came into C. Many newer languages, among them D, Go and Rust, do exactly this. In C, you are the one who keeps the two together. Not everyone agrees with Bright that it is the *biggest* mistake. But nearly every C programmer has paid for it at some time.
:::

## Tables that never change [Deeper]

If a function needs a fixed table, for example the days of the months, it is normally created anew with each call. With `static const`, there is only one, and nobody can change it:

```c file=month.c
#include <assert.h>
#include <stdio.h>

int days_in_month(int month)
{
    static const int days[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};

    assert(month >= 1 && month <= 12);
    return days[month - 1];
}

int main(void)
{
    printf("%d %d\n", days_in_month(2), days_in_month(12));
    return 0;
}
```

```output for=month.c
28 31
```

This is called a **lookup table**. It replaces a long `switch`, and on a chip, a `const` table of this kind can stay in the large memory for the program, and does not use up the small memory for variables.

You already know `_Static_assert` from [the chapter on constants](04-11-values-and-constants.md). Here, it would be useful in the line below the table: `_Static_assert(sizeof days / sizeof days[0] == 12, "one entry per month");` Then the compiler itself checks that no month is missing.

## Where decay does not happen [Expert]

An array becomes the address of its first element in all expressions, with three exceptions:

- after `sizeof`: `sizeof a` is the size of the whole array
- after `&`: `&a` is the address of the *whole* array. It is the same place in memory, but its type says "address of 5 `int`s" and not "address of one `int`". That makes a difference when you calculate with it, in [Part 6](06-04-arrays-versus-pointers.md).
- a text in quotes with which you initialise an array of `char`: `char s[] = "abc";`. A text is an array of characters, too, and here, its letters are copied. (You will meet this soon, in [Strings](05-05-strings.md).)

A parameter `int list[]` is, by definition, the same as `int *list`. So `list` in the function is not an array, but a normal variable that holds an address. You could even store another address in it: `list = other;` is allowed there, and for a real array, it is an error.

There is a way to write into the parameter how many elements there must be *at least*: `int list[static 10]`. If the caller hands over fewer, the behaviour is undefined, and GCC can warn about it. It is a rare notation, but you may come across it in system code.

If `const int list[]` is a parameter, the *elements* are protected: `list[0] = 5;` is an error. The variable `list` itself is not protected: `list = other;` is still allowed. The precise rules for that come in [the chapter on const](06-05-const-correctness.md).

## Exercises [Core]

Save your answers in `my-work/05-03/`, and check them from there with
`python3 ../../tools/try.py 05-03 1`.

::: exercise 1 Predict, then change
What does this program print?

```c file=ex1-start.c
#include <stdio.h>

void mystery(int a[], int n, int x)
{
    for (int i = 0; i < n; i++) {
        a[i] += x;
    }
    x = 100;
}

int main(void)
{
    int a[4] = {1, 2, 3, 4};
    int x = 10;

    mystery(a, 3, x);
    printf("%d %d %d %d, %d\n", a[0], a[1], a[2], a[3], x);
    return 0;
}
```

```output for=ex1-start.c predict
11 12 13 4, 10
```

Save it as `ex1.c`, and change only the call, so that it prints `1 2 3 4, 10`. The call must stay in the program.

::: hint
Which changes in the function reach `main`, and which do not?
:::

::: hint
There are two ways: a length with which the loop never runs, or an `x` that changes nothing.
:::

::: solution
```c file=ex1.c
#include <stdio.h>

void mystery(int a[], int n, int x)
{
    for (int i = 0; i < n; i++) {
        a[i] += x;
    }
    x = 100;
}

int main(void)
{
    int a[4] = {1, 2, 3, 4};
    int x = 10;

    mystery(a, 0, x);
    printf("%d %d %d %d, %d\n", a[0], a[1], a[2], a[3], x);
    return 0;
}
```

```output for=ex1.c
1 2 3 4, 10
```
:::
:::

::: exercise 2 Complete two functions
Save this as `ex2.c`, and complete both functions, so that all tests pass. An empty array counts as sorted.

```c file=ex2-starter.c starter
#include <assert.h>
#include <stdbool.h>
#include <stdio.h>

/* How often does wanted occur? */
size_t count_value(const int list[], size_t count, int wanted)
{
    return 0;
}

/* Is no element smaller than the one before it? */
bool is_sorted(const int list[], size_t count)
{
    return false;
}

int main(void)
{
    int a[] = {1, 3, 3, 7};
    int b[] = {5, 4, 6};

    assert(count_value(a, 4, 3) == 2);
    assert(count_value(a, 4, 9) == 0);
    assert(count_value(a, 0, 1) == 0);
    assert(is_sorted(a, 4));
    assert(!is_sorted(b, 3));
    assert(is_sorted(b, 1));
    assert(is_sorted(b, 0));
    printf("All tests passed.\n");
    return 0;
}
```

::: hint
When do you know for certain that an array is *not* sorted? And when that it is?
:::

::: hint
For `is_sorted`, compare `list[i]` with `list[i - 1]`, beginning with `i = 1`. With this start, the cases 0 and 1 take care of themselves.
:::

::: solution
```c file=ex2.c
#include <assert.h>
#include <stdbool.h>
#include <stdio.h>

/* How often does wanted occur? */
size_t count_value(const int list[], size_t count, int wanted)
{
    size_t found = 0;

    for (size_t i = 0; i < count; i++) {
        if (list[i] == wanted) {
            found++;
        }
    }
    return found;
}

/* Is no element smaller than the one before it? */
bool is_sorted(const int list[], size_t count)
{
    for (size_t i = 1; i < count; i++) {
        if (list[i] < list[i - 1]) {
            return false;
        }
    }
    return true;
}

int main(void)
{
    int a[] = {1, 3, 3, 7};
    int b[] = {5, 4, 6};

    assert(count_value(a, 4, 3) == 2);
    assert(count_value(a, 4, 9) == 0);
    assert(count_value(a, 0, 1) == 0);
    assert(is_sorted(a, 4));
    assert(!is_sorted(b, 3));
    assert(is_sorted(b, 1));
    assert(is_sorted(b, 0));
    printf("All tests passed.\n");
    return 0;
}
```

```output for=ex2.c
All tests passed.
```
:::
:::

::: exercise 3 Repair the average
`average` should work out the average of all elements, and leave the array alone. The program should print `5.3`, and below it `8 4 4`. There are three mistakes. Save it as `ex3.c`.

```c file=ex3-starter.c starter
#include <stdio.h>

double average(int list[])
{
    int count = (int)(sizeof list / sizeof list[0]);

    for (int i = 1; i < count; i++) {
        list[0] += list[i];
    }
    return list[0] / count;
}

int main(void)
{
    int marks[] = {8, 4, 4};

    printf("%.1f\n", average(marks));
    printf("%d %d %d\n", marks[0], marks[1], marks[2]);
    return 0;
}
```

::: hint
The first mistake: GCC names it. The second one: a `const` would find it. The third one: think of the types in the division.
:::

::: hint
You need a parameter for the length, a local variable for the sum, and a `double` in the division. If the sum begins with 0, the loop has to begin with the first element.
:::

::: solution
```c file=ex3.c
#include <assert.h>
#include <stdio.h>

double average(const int list[], int count)
{
    int total = 0;

    assert(count > 0);
    for (int i = 0; i < count; i++) {
        total += list[i];
    }
    return (double)total / count;
}

int main(void)
{
    int marks[] = {8, 4, 4};

    printf("%.1f\n", average(marks, 3));
    printf("%d %d %d\n", marks[0], marks[1], marks[2]);
    return 0;
}
```

```output for=ex3.c
5.3
8 4 4
```
:::
:::

::: exercise 4 From an empty file
Write a program `ex4.c` with a function `void reverse(int list[], size_t count)`. It turns the order of the elements round, *in the same array*, without a second one. Test it with an even number, with an odd number, with one element and with none. (For "none", hand over any array and the length 0. Nothing may change then.) How do you test it? Next to each array, write a second one with the result that you expect. After `reverse`, compare the two with a function `bool equal(const int a[], const int b[], size_t count)`. At the end, print `All tests passed.`

::: hint
Exchange the first element with the last one, the second one with the last but one, and so on. When do you have to stop?
:::

::: hint
For exchanging, you need a third variable, as with two cups of drinks. And if you go on to the end in place of the middle, everything is turned round twice. If you use `count - 1`, think of a length of 0: a `size_t` cannot become -1.
:::

::: solution
```c file=ex4.c
#include <assert.h>
#include <stdbool.h>
#include <stdio.h>

void reverse(int list[], size_t count)
{
    for (size_t i = 0; i < count / 2; i++) {
        int kept = list[i];

        list[i] = list[count - 1 - i];
        list[count - 1 - i] = kept;
    }
}

bool equal(const int a[], const int b[], size_t count)
{
    for (size_t i = 0; i < count; i++) {
        if (a[i] != b[i]) {
            return false;
        }
    }
    return true;
}

int main(void)
{
    int even[] = {1, 2, 3, 4};
    int even_reversed[] = {4, 3, 2, 1};
    int odd[] = {1, 2, 3};
    int odd_reversed[] = {3, 2, 1};
    int one[] = {5};

    reverse(even, 4);
    assert(equal(even, even_reversed, 4));
    reverse(odd, 3);
    assert(equal(odd, odd_reversed, 3));
    reverse(one, 1);
    assert(one[0] == 5);
    reverse(one, 0);
    assert(one[0] == 5);
    printf("All tests passed.\n");
    return 0;
}
```

```output for=ex4.c
All tests passed.
```
:::
:::

::: challenge 5 The first step to sorting
Write a function `void sort(int list[], size_t count)` that sorts an array from the smallest to the largest value, with nothing but what you have in this chapter. The idea is called *selection sort*: look for the smallest element, and exchange it with the first one. Then look for the smallest among the *remaining* ones, and exchange it with the second one, and so on.

`main` reads up to 20 numbers, until the input ends or something comes that is not a number. Then it sorts them and prints them in one line, each followed by a space. Copy your function `is_sorted` from exercise 2 into the program, and check the result with an `assert`. Save it as `ex5.c`.

```
Numbers: 5 2 9 2 x
2 2 5 9 
```

::: hint
Write a helper first: `size_t index_of_smallest(const int list[], size_t from, size_t count)`. It begins its search at `from`.
:::

::: hint
Then `sort` is a loop with four lines in its body: find the index of the smallest one from `i` on, and exchange it with `list[i]`.
:::

::: solution
```c file=ex5.c input="5 2 9 2 x\n"
#include <assert.h>
#include <stdbool.h>
#include <stdio.h>

enum { MAX = 20 };

size_t index_of_smallest(const int list[], size_t from, size_t count)
{
    size_t best = from;

    assert(from < count);
    for (size_t i = from + 1; i < count; i++) {
        if (list[i] < list[best]) {
            best = i;
        }
    }
    return best;
}

void sort(int list[], size_t count)
{
    for (size_t i = 0; i < count; i++) {
        size_t smallest = index_of_smallest(list, i, count);
        int kept = list[i];

        list[i] = list[smallest];
        list[smallest] = kept;
    }
}

bool is_sorted(const int list[], size_t count)
{
    for (size_t i = 1; i < count; i++) {
        if (list[i] < list[i - 1]) {
            return false;
        }
    }
    return true;
}

int main(void)
{
    int numbers[MAX] = {0};
    size_t used = 0;

    printf("Numbers: ");
    while (used < MAX && scanf("%d", &numbers[used]) == 1) {
        used++;
    }

    sort(numbers, used);
    assert(is_sorted(numbers, used));

    for (size_t i = 0; i < used; i++) {
        printf("%d ", numbers[i]);
    }
    printf("\n");
    return 0;
}
```

```output for=ex5.c
Numbers: 5 2 9 2 x
2 2 5 9
```

```output for=ex5.c input="-1 -5 0 x\n"
Numbers: -1 -5 0 x
-5 -1 0
```

For 20 numbers, that is fine. For a million, there are much faster ways, and you will learn them in Part 14.
:::
:::

## Quiz [Core]

```quiz
Q: What does a function get if you hand it an array?
- [x] The address of the first element :: Yes. With it, the function reaches the original.
- [ ] A copy of all elements :: That would be slow for large arrays. C does not do it.
- [ ] The first element :: For that, you would have to write `list[0]`.
why: That is why a function can change an array, but not a single `int`.

Q: Why does each function with an array need a second parameter for the length?
- [x] Because the address contains no information about the length :: Yes. `sizeof` gives only the size of an address there.
- [ ] It is an old habit, and new programs no longer do it :: Everybody does it, also in new code.
- [ ] So that the compiler can check each index :: It does not do that even then.
why: Address and length always belong together, and you have to hand over both.

Q: `void show(const int a[], size_t n);` What does the `const` promise?
- [ ] The array of the caller must be `const` as well :: It may, but it need not be. Any array fits.
- [ ] `n` stays the same :: The `const` belongs only to `a`.
- [x] `show` does not change the elements :: Yes. If it tries, the compiler reports an error.
why: The caller can see it in the prototype, without reading the function.

Q: You are looking for the largest element. With which value do you begin?
- [ ] 0 :: Then the result is wrong if all values are negative.
- [ ] `INT_MAX` :: Nothing is larger than that, so it would never be replaced.
- [x] The first element :: Yes, and make sure that there is one.
why: A start value from the array itself can never be wrong.
```

## Summary [Core]

::: summary
- When you hand over an array, the function gets the address of the first element. It works on the original.
- The length is lost on the way. Always hand it over as well.
- `const` in front of the parameter: this function only reads.
- Search: "found" as soon as you see it, and "not found" only after the loop.
- A function cannot hand back an array. The caller brings it, and the function fills it.

| To do this | Write this |
|---|---|
| only read an array | `int f(const int list[], size_t count)` |
| fill or change an array | `void f(int list[], size_t count)` |
| call it | `f(a, sizeof a / sizeof a[0]);` |
| largest element | begin with index 0, and compare from 1 on |
| not found | `return -1;` after the loop |
| a fixed table in a function | `static const int days[] = {...};` |
:::

So far, an array was a line. But a chess board, a picture and a timetable have rows *and* columns. In the next chapter, arrays get a second dimension.
