# Memory functions

In a list, a new number is to be put in at the front. For that, all others must move one place to the right. So this program copies the elements 0 to 4 to the places 1 to 5:

```c file=shift.c broken
#include <stdio.h>

void copy(int *to, const int *from, size_t count)
{
    for (size_t i = 0; i < count; i++) {
        to[i] = from[i];
    }
}

int main(void)
{
    int list[6] = {1, 2, 3, 4, 5, 0};

    copy(list + 1, list, 5);
    list[0] = 99;
    for (int i = 0; i < 6; i++) {
        printf("%d ", list[i]);
    }
    printf("\n");
    return 0;
}
```

```output for=shift.c
99 1 1 1 1 1
```

It should be `99 1 2 3 4 5`. The function `copy` has no mistake: it does exactly what it says. And yet, everything has become a 1. Go through it, step by step:

```layers alt="The list after each step. At the start 1 2 3 4 5 0. After step 1, place 0 to place 1: 1 1 3 4 5 0. After step 2, place 1 to place 2: 1 1 1 4 5 0. After step 5: 1 1 1 1 1 1."
Place | 0 | 1 | 2 | 3 | 4 | 5
At the start | 1 | 2 | 3 | 4 | 5 | 0
Place 0 copied to place 1 | 1 | 1 | 3 | 4 | 5 | 0
Place 1 copied to place 2 | 1 | 1 | 1 | 4 | 5 | 0
After all five steps | 1 | 1 | 1 | 1 | 1 | 1
```

In the first step, the 1 overwrites the 2. In the second one, the 2 should be copied to place 2, but it is already gone. (At the very end, `main` puts the 99 at the front.)

Source and target *overlap*. The library has two functions for copying memory. One of them deals with this case, and the other one does not. They are called `memmove` and `memcpy`, and if you take the wrong one, it often seems to work. For a while.

::: goals
- Copy, fill and compare blocks of memory with the library
- Choose between `memcpy` and `memmove`
- Avoid the traps of `memset` and `memcmp`
- Read the word `restrict` in a prototype
:::

## The family with mem [Core]

These functions stand in `string.h`, too. But they know nothing of strings. They get an address and a *number of bytes*, and a 0 means nothing special to them:

| Function | Does |
|---|---|
| `memcpy(to, from, n)` | copies `n` bytes. The two areas must **not** overlap. |
| `memmove(to, from, n)` | copies `n` bytes. The areas **may** overlap. |
| `memset(to, value, n)` | sets `n` bytes to the same value |
| `memcmp(a, b, n)` | compares `n` bytes, and hands back 0 if all are equal |
| `memchr(s, value, n)` | looks for a byte with this value, and hands back its address, or `NULL` |

The parameters are `void *`, so they take an address of any type. You wrote such functions yourself in [Void pointers](06-09-void-pointers.md). The functions of the library are faster, because they work on many bytes at once.

```c file=family.c
#include <stdio.h>
#include <string.h>

int main(void)
{
    double source[3] = {1.5, 2.5, 3.5};
    double target[3];
    char line[11];

    memcpy(target, source, sizeof target);
    printf("%.1f %.1f\n", target[0], target[2]);
    printf("equal: %d\n", memcmp(target, source, sizeof target) == 0);

    memset(line, '=', 10);
    line[10] = '\0';
    printf("%s\n", line);
    return 0;
}
```

```output for=family.c
1.5 3.5
equal: 1
==========
```

`memchr` works like `strchr`, only with a number of bytes in place of an end mark: `memchr(data, 0, n)` finds the first 0 in `n` bytes.

With `memcpy`, you copy a whole array in one line, and if the target is an array, then with `sizeof target` as the number, you can never write too far. (But make sure that the source is at least as large.)

`memset` with a character is a quick way to draw a line. It does *not* set an end mark. That is your job.

## memcpy or memmove? [Core]

The rule is simple:

- Two **different** arrays or variables: `memcpy`.
- Two places in the **same** array: `memmove`. (Only if you are certain that the two areas do not overlap, `memcpy` is allowed here as well.)

How does `memmove` do it? It compares the two addresses:

- The target lies *behind* the source, as in our list: it begins with the last byte and copies *from the back to the front*.
- The target lies *in front of* the source, for example because you have deleted the first element: it copies from the front to the back. In this direction, that is right. Place 1 goes to place 0, then place 2 goes to place 1, and each place has already been read when it is overwritten.

In both cases, nothing is overwritten before it has been read:

```c file=insert.c
#include <stdio.h>
#include <string.h>

int main(void)
{
    int list[6] = {1, 2, 3, 4, 5, 0};

    memmove(list + 1, list, 5 * sizeof list[0]);
    list[0] = 99;
    for (int i = 0; i < 6; i++) {
        printf("%d ", list[i]);
    }
    printf("\n");
    return 0;
}
```

```output for=insert.c
99 1 2 3 4 5
```

Here is how it works, with a smaller array of four elements, of which three are moved:

```memory-diagram title="Moving three elements to the right"
# Before
[main]
a[0] | 1000 | 1
a[1] | 1004 | 2
a[2] | 1008 | 3
a[3] | 1012 | 0
# memmove begins at the back: 3 goes to place 3
[main]
a[0] | 1000 | 1
a[1] | 1004 | 2
a[2] | 1008 | 3
a[3] | 1012 | 3
# Then 2 goes to place 2
[main]
a[0] | 1000 | 1
a[1] | 1004 | 2
a[2] | 1008 | 2
a[3] | 1012 | 3
# Then 1 goes to place 1
[main]
a[0] | 1000 | 1
a[1] | 1004 | 1
a[2] | 1008 | 2
a[3] | 1012 | 3
```

What happens if you use `memcpy` with areas that overlap? The behaviour is undefined. The dangerous thing is that, on many computers, it works. AddressSanitizer notices it. It shows first the target and then the source, each as `[first address, address behind the end)`, and says that they overlap:

```c file=overlap.c broken
#include <stdio.h>
#include <string.h>

int main(void)
{
    char text[16] = "abcdef";
    size_t length = strlen(text) + 1;

    memcpy(text + 2, text, length);
    printf("something has been copied\n");
    return 0;
}
```

```output for=overlap.c tool=sanitizer match="memcpy-param-overlap" lines=2-2
[...]
==142669==ERROR: AddressSanitizer: memcpy-param-overlap: memory ranges [0x71fe19af0022,0x71fe19af0029) and [0x71fe19af0020, 0x71fe19af0027) overlap
[...]
```

Is `memmove` slower? It only has to compare the two addresses at the beginning. You will never notice that. So **if you are not sure, take `memmove`**.

```flow alt="Copy a block of memory. Can source and target overlap, for example because both lie in the same array? If yes or perhaps, memmove. If certainly not, memcpy."
You want to copy a block of memory -> Can the two areas overlap, for example in the same array? -yes, or perhaps-> `memmove`
Can the two areas overlap, for example in the same array? -certainly not-> `memcpy`
```

::: mental-model Moving books on a shelf
All the books on a shelf are to move one place to the right. If you begin on the left and push the first one into the second place, you must first take the second one away. If you begin on the right, there is always a free place. `memmove` looks first and then begins at the right end. `memcpy` simply starts, at any end it likes, and perhaps with several hands at once.

**Where this breaks down:** a book cannot be in two places. When memory is "moved", the old place keeps its content until something new is written there.
:::

```quiz
Q: You delete the first element of an array and move all others one place to the left. Which function do you use?
- [x] `memmove` :: Yes. Both areas lie in the same array and overlap.
- [ ] `memcpy`, because one copies from the back to the front here :: Source and target overlap, so the behaviour is undefined.
- [ ] `strcpy` :: It is only for strings, and it does not allow overlapping either.
why: The same array means `memmove`.
```

## memset: only bytes [Core]

`memset` sets every single *byte* to a value. For 0, this is exactly what you want: if all bytes are 0, an `int` is 0 as well. With other numbers, you get a surprise:

```c file=memset-one.c broken
#include <stdio.h>
#include <string.h>

int main(void)
{
    int counters[4];

    memset(counters, 1, sizeof counters);
    printf("%d\n", counters[0]);
    printf("%x\n", (unsigned int)counters[0]);
    return 0;
}
```

```output for=memset-one.c
16843009
1010101
```

The value should be 1. It became 16843009. In hex, you see why. With its leading zero, it is `01 01 01 01`: each of the four bytes contains a 1.

So use `memset` for:

- **setting to zero**: `memset(list, 0, sizeof list);`
- arrays of **bytes or characters**: `memset(line, '-', 40);`

For everything else, write a loop.

And there is a second trap: the order of the arguments. `memset(list, 0, sizeof list)`: *where, what, how much*. If you exchange the last two, 0 bytes are set. Nothing happens. With `memset(line, 40, '-')`, on the other hand, 45 bytes get the value 40, because `'-'` is the number 45. GCC warns only in the first case, when the number of bytes is a constant 0.

For a *new* array, by the way, you do not need `memset` at all: `int list[100] = {0};` does the same and cannot be written wrongly.

## memcmp: equal bytes [Core]

`memcmp(a, b, n) == 0` means: all `n` bytes are equal. For arrays of whole numbers or bytes, that is a good way to compare. But two warnings are necessary.

**It is not suitable for `double`.** You know the two special cases from [the chapter on floating point](04-13-how-floating-point-works.md). 0.0 and -0.0 are equal, but their bytes are different. And NaN ("not a number", in C `NAN` from `math.h`) is not even equal to itself, although the bytes are the same:

```c file=memcmp-double.c
#include <math.h>
#include <stdio.h>
#include <string.h>

int main(void)
{
    double a = 0.0;
    double b = -0.0;
    double n = NAN;

    printf("0.0 == -0.0: %d, same bytes: %d\n", a == b, memcmp(&a, &b, sizeof a) == 0);
    printf("NaN == NaN:  %d, same bytes: %d\n", n == n, memcmp(&n, &n, sizeof n) == 0);
    return 0;
}
```

```output for=memcmp-double.c
0.0 == -0.0: 1, same bytes: 0
NaN == NaN:  0, same bytes: 1
```

**The order is that of the bytes**, and not that of the numbers. If the bytes are not all equal, `memcmp` looks at the *first* place where they are different. If the byte of `a` is smaller there, the result is below 0, and otherwise above 0. For whole numbers, that is misleading. On a PC, 256 lies in memory as `00 01 00 00`, and 1 as `01 00 00 00`. The first bytes are already different, 0 and 1, so for `memcmp`, 256 is "smaller" than 1. Use `memcmp` for whole numbers only for the question "equal or not?".

::: in-firmware Data over a wire
A sensor sends its measurements as a packet of bytes: 2 bytes of temperature, 2 bytes of humidity, and 1 byte for checking whether all has arrived correctly. In the program, they lie in `uint8_t packet[5]`. To get the temperature out, one could be tempted to write `*(uint16_t *)&packet[0]`. You know from [Void pointers](06-09-void-pointers.md) why this is dangerous. The safe way is:

`uint16_t raw; memcpy(&raw, &packet[0], sizeof raw);`

That looks slow, but it is not: the compiler knows `memcpy`, and makes a single instruction out of it. (If the sensor sends the *highest* byte first, one puts the number together with [shifts](04-12-bitwise-basics.md): `packet[0] << 8 | packet[1]`.)
:::

## Mistakes everyone makes [Core]

::: mistake Elements in place of bytes
```c file=count.c broken
#include <stdio.h>
#include <string.h>

int main(void)
{
    int from[5] = {1, 2, 3, 4, 5};
    int to[5] = {0};

    memcpy(to, from, 5);
    printf("%d %d %d\n", to[0], to[1], to[2]);
    return 0;
}
```

```output for=count.c
1 2 0
```

**What you see:** only the first two numbers have arrived. And the second one is right only by luck. Only its first byte was copied, the 2. Its other three bytes were zeros before, because of `= {0}`, and they should be zeros.

**Why:** 5 *bytes* are one `int` and a quarter.

**Fixed:** `memcpy(to, from, sizeof to);`

**How to avoid it:** as the number, always write something with `sizeof` in it: `sizeof to`, or `count * sizeof to[0]`.
:::

::: mistake sizeof of a parameter
```c file=parameter.c broken
#include <stdio.h>
#include <string.h>

void reset(int *list, size_t count)
{
    (void)count;    /* not used. This line only stops a warning */
    memset(list, 0, sizeof list);
}

int main(void)
{
    int a[5] = {1, 2, 3, 4, 5};

    reset(a, 5);
    printf("%d %d %d %d %d\n", a[0], a[1], a[2], a[3], a[4]);
    return 0;
}
```

```output for=parameter.c
0 0 3 4 5
```

```output for=parameter.c tool=compiler
parameter.c: In function ‘reset’:
parameter.c:7:28: warning: argument to ‘sizeof’ in ‘memset’ call is the same expression as the destination; did you mean to dereference it? [-Wsizeof-pointer-memaccess]
    7 |     memset(list, 0, sizeof list);
      |                            ^~~~
```

**What you see:** two zeros, and the rest is still there.

**Why:** you know this one: `list` is a pointer, and it has 8 bytes. 8 bytes are two `int`s, so two of them become 0. GCC even suspects what you wanted.

**Fixed:** `memset(list, 0, count * sizeof *list);`

**How to avoid it:** in functions, always calculate with `count`.
:::

Some shorter ones:

- **`memcpy` for strings, without the end mark.** `memcpy(to, s, strlen(s))` copies everything except the most important byte. Add 1.
- **`memcmp` on strings with the size of the array.** Behind the end mark, there may be different garbage. For strings, `strcmp`.
- **Handing over `NULL` to one of these functions.** This is undefined, even if the number of bytes is 0. (The next standard after C23 will allow it.)
- **`memcpy(&a, &b, sizeof a)` for two `int`s.** Simply write `a = b;`.

::: wondering
**When `=`, and when `memcpy`?** For single variables, `=`. For arrays, which one cannot assign, `memcpy`.

**Are these functions faster than my loop?** For large blocks, clearly. But GCC recognises many simple loops with `-O2`, and replaces them by `memcpy` or `memset` itself.

**What do `memcpy`, `memmove` and `memset` hand back?** The address of the target, so exactly what you have handed over. One can ignore it.
:::

::: tip where, from where, how much
For the three functions that write, the *target* stands at the front, as in an assignment: `memcpy(to, from, n)` is like `to = from`. And the number of bytes is always the last one, in all five functions. If you say "where, from where, how much" or "where, what, how much" when writing, you will not mix them up.
:::

::: bug-story The day the music crackled
In autumn 2010, users of a new version of Linux noticed that the sound of videos on the web crackled and squeaked. After a long search, Linus Torvalds himself found out what was behind it:

1. The program for playing videos, Adobe Flash, used `memcpy` for areas that overlap. That had been wrong for years.
2. But the old `memcpy` happened to copy from the front to the back. Flash moved its data towards the front, and you have seen above that this is safe in this direction. So it had always worked.
3. Together with the new version of Linux came a new version of the C library, with a faster `memcpy`. On certain processors, it copied from the back to the front.
4. Now some of the sound data was overwritten before it had been read, and in the loudspeaker, that sounded like crackling.

Then there was a big argument. Is it the fault of the program, which breaks the rule? Or of the library, which breaks something that has worked for years? By the standard, the answer is clear: the program was wrong. "It has always worked" is not a proof with undefined behaviour. It is only a description of the past.
:::

## The word restrict [Deeper]

In the manual, you find these two prototypes:

```c
void *memcpy(void *restrict to, const void *restrict from, size_t n);
void *memmove(void *to, const void *from, size_t n);
```

The only difference is `restrict`. It is a **promise of the caller**: "what I reach through this pointer, I do not reach through any other one at the same time." In short: these areas do not overlap, not even partly.

For the compiler, that is valuable. Look at this function:

```c file=restrict.c
#include <stdio.h>

void add_to_all(int count, int *restrict list, const int *restrict amount)
{
    for (int i = 0; i < count; i++) {
        list[i] += *amount;
    }
}

int main(void)
{
    int a[3] = {1, 2, 3};
    int ten = 10;

    add_to_all(3, a, &ten);
    printf("%d %d %d\n", a[0], a[1], a[2]);
    return 0;
}
```

```output for=restrict.c
11 12 13
```

Without `restrict`, it would be possible that `amount` points to an element of `list`, and the compiler must be prepared for that. Then `*amount` could change in the middle of the loop, and it has to read it again each time. With `restrict`, it may read it once.

If you break the promise, for example with `add_to_all(3, a, &a[0])`, the behaviour is undefined. GCC can warn in simple cases (`-Wrestrict`, contained in `-Wall`). In your own functions, you hardly need the word. But you should be able to read it: in a prototype, it means "the areas that you hand over must not overlap". [Part 13](13-08-restrict-and-inline-rules.md) goes into the details.

## Details for the curious [Expert]

- With the optimiser, a `memset` can disappear. If you overwrite a password in memory and nobody reads the array afterwards, the compiler sees a useless action and removes it. For secrets, C23 has the function `memset_explicit`, which must not be removed. The C library of Linux offers `explicit_bzero`.
- `memccpy(to, from, c, n)` copies until the byte `c` has been copied, at most `n` bytes. It hands back the address behind this byte in the target, or `NULL` if there was no `c`. It has been part of standard C since C23, and with it, one can build a good function for copying strings.
- `memcmp` compares as `unsigned char`. How long it takes depends on where the first difference is. So it is not suitable for passwords and signatures, for the reason that you know from [Strings by hand](05-06-strings-by-hand.md).
- A program that runs without an operating system may do without the standard library. But even there, GCC may generate calls to `memcpy`, `memmove`, `memset` and `memcmp` by itself. So these four must always exist, and in such a program, you have to write or bring them yourself. You will notice that in Part 16.
- For structures, which you will meet in Part 8, `memcmp` is not suitable either, because there can be unused bytes in them. More about it in [Struct layout](08-06-struct-layout.md).

## Exercises [Core]

Save your answers in `my-work/06-11/`, and check them from there with
`python3 ../../tools/try.py 06-11 1`.

::: exercise 1 Predict, then change
What does this program print?

```c file=ex1-start.c
#include <stdio.h>
#include <string.h>

int main(void)
{
    char s[12] = "0123456789";

    memmove(s + 2, s, 4);
    printf("%s\n", s);
    memset(s + 7, '*', 2);
    printf("%s\n", s);
    memcpy(s, "AB\0CD", 5);
    printf("%s\n", s);
    printf("%s\n", s + 3);
    return 0;
}
```

```output for=ex1-start.c predict
0101236789
0101236**9
AB
CD36**9
```

Save it as `ex1.c`, and change one number in the first call, so that the first line is `0101234789`.

::: hint
`memmove` copies as if the source had been put aside completely first. Which 4 characters are at the start?
:::

::: hint
In the new first line, `01234` stands at place 2. How many characters are that?
:::

::: solution
```c file=ex1.c
#include <stdio.h>
#include <string.h>

int main(void)
{
    char s[12] = "0123456789";

    memmove(s + 2, s, 5);
    printf("%s\n", s);
    memset(s + 7, '*', 2);
    printf("%s\n", s);
    memcpy(s, "AB\0CD", 5);
    printf("%s\n", s);
    printf("%s\n", s + 3);
    return 0;
}
```

```output for=ex1.c
0101234789
0101234**9
AB
CD34**9
```

`memcpy` copied the 0 in the middle like any other byte. For `printf`, the text ends there.
:::
:::

::: exercise 2 Complete the deletion
`remove_at` should delete the element with the index `where` and move all elements behind it one place to the left. It hands back the new number of elements. Save the program as `ex2.c`, and complete the function without a loop.

```c file=ex2-starter.c starter
#include <assert.h>
#include <stdio.h>
#include <string.h>

size_t remove_at(int list[], size_t count, size_t where)
{
    assert(where < count);
    return count;
}

int main(void)
{
    int list[] = {10, 20, 30, 40, 50};
    const int expected[] = {20, 40};
    size_t count = 5;

    count = remove_at(list, count, 4);
    count = remove_at(list, count, 0);
    count = remove_at(list, count, 1);
    assert(count == 2);
    assert(memcmp(list, expected, sizeof expected) == 0);
    printf("All tests passed.\n");
    return 0;
}
```

::: hint
How many elements lie *behind* the one that is deleted? They have to go one place to the left.
:::

::: hint
Target: `&list[where]`. Source: `&list[where + 1]`. Number: `count - where - 1` elements, but in bytes.
:::

::: solution
```c file=ex2.c
#include <assert.h>
#include <stdio.h>
#include <string.h>

size_t remove_at(int list[], size_t count, size_t where)
{
    assert(where < count);
    memmove(&list[where], &list[where + 1], (count - where - 1) * sizeof list[0]);
    return count - 1;
}

int main(void)
{
    int list[] = {10, 20, 30, 40, 50};
    const int expected[] = {20, 40};
    size_t count = 5;

    count = remove_at(list, count, 4);
    count = remove_at(list, count, 0);
    count = remove_at(list, count, 1);
    assert(count == 2);
    assert(memcmp(list, expected, sizeof expected) == 0);
    printf("All tests passed.\n");
    return 0;
}
```

```output for=ex2.c
All tests passed.
```

For the last element, 0 bytes are moved. The address `&list[5]` is then the place behind the end, and that may be formed.
:::
:::

::: exercise 3 Repair the frame
The program should print a frame around a text:

```
+-------+
| hello |
+-------+
```

There are four things to repair. Save it as `ex3.c`.

```c file=ex3-starter.c starter
#include <stdio.h>
#include <string.h>

int main(void)
{
    const char *text = "hello";
    char line[40] = "";
    size_t length = strlen(text) + 2;

    line[0] = '+';
    memset(line + 1, length, '-');
    line[length] = '+';
    line[length + 1] = '\0';

    printf("%s\n", line);
    memset(line, ' ', length + 2);
    line[0] = '|';
    line[length + 1] = '|';
    memcpy(line + 2, text, sizeof text);
    printf("%s\n", line);
    return 0;
}
```

::: hint
Look at the order of the arguments in the first `memset`. And count on paper at which index the second `+` stands.
:::

::: hint
In the last `memcpy`: `sizeof text` is the size of a pointer. How many bytes should be copied, so that the `|` on the right survives? And the frame has three lines, but this program prints only two.
:::

::: solution
```c file=ex3.c
#include <stdio.h>
#include <string.h>

int main(void)
{
    const char *text = "hello";
    char edge[40] = "";
    char line[40] = "";
    size_t length = strlen(text) + 2;

    edge[0] = '+';
    memset(edge + 1, '-', length);
    edge[length + 1] = '+';
    edge[length + 2] = '\0';

    memset(line, ' ', length + 2);
    line[0] = '|';
    line[length + 1] = '|';
    line[length + 2] = '\0';
    memcpy(line + 2, text, strlen(text));

    printf("%s\n%s\n%s\n", edge, line, edge);
    return 0;
}
```

```output for=ex3.c
+-------+
| hello |
+-------+
```

This is one of the rare cases in which a text is copied *without* its end mark on purpose.
:::
:::

::: exercise 4 From an empty file
Write a program `ex4.c` that keeps a sorted list. It reads up to 10 whole numbers, until the input ends or something else comes, and puts each one *immediately* in the right place: find the place, make room with `memmove`, and put it in. At the end, it prints the list. (`Numbers: ` is printed by the program, and the user types the rest of the line.)

```
Numbers: 5 2 9 1 x
1 2 5 9 
```

Write a function `size_t insert_sorted(int list[], size_t count, int value)`, which hands back the new number of elements. Test it with `assert` for an empty list, at the front, at the end, and for equal values.

::: hint
The right place is the first one at which the element is larger than the new value. If there is none, it is the end.
:::

::: hint
Behind this place lie `count - where` elements. They all move one place to the *right*. The array must have room for one more.
:::

::: solution
```c file=ex4.c input="5 2 9 1 x\n"
#include <assert.h>
#include <stdio.h>
#include <string.h>

enum { MAX = 10 };

/* list must have room for count + 1 elements. */
size_t insert_sorted(int list[], size_t count, int value)
{
    size_t where = 0;

    while (where < count && list[where] <= value) {
        where++;
    }
    memmove(&list[where + 1], &list[where], (count - where) * sizeof list[0]);
    list[where] = value;
    return count + 1;
}

static void test_insert(void)
{
    int list[5] = {0};
    const int expected[] = {1, 3, 3, 7};
    size_t count = 0;

    count = insert_sorted(list, count, 3);
    count = insert_sorted(list, count, 7);
    count = insert_sorted(list, count, 1);
    count = insert_sorted(list, count, 3);
    assert(count == 4);
    assert(memcmp(list, expected, sizeof expected) == 0);
}

int main(void)
{
    int list[MAX] = {0};
    size_t count = 0;
    int value = 0;

    test_insert();

    printf("Numbers: ");
    while (count < MAX && scanf("%d", &value) == 1) {
        count = insert_sorted(list, count, value);
    }
    for (size_t i = 0; i < count; i++) {
        printf("%d ", list[i]);
    }
    printf("\n");
    return 0;
}
```

```output for=ex4.c
Numbers: 5 2 9 1 x
1 2 5 9
```

```output for=ex4.c input="1 1 0 -5 1 x\n"
Numbers: 1 1 0 -5 1 x
-5 0 1 1 1
```

This method is called *insertion sort*. It is what you do with playing cards in your hand.
:::
:::

::: challenge 5 Your own memmove
Write `void move_bytes(void *to, const void *from, size_t n)`, which behaves like `memmove`, without using it. It must decide whether to copy from the front or from the back.

Strictly speaking, you must not compare two pointers with `<` if they belong to different arrays. So convert both to `uintptr_t` from `stdint.h`, which you know from [Void pointers](06-09-void-pointers.md), and compare the numbers.

Test it by comparing it with the real one: for an array of 10 bytes, try *all* combinations of source, target and number that lie inside of the array. Source and target always lie in the *same* array. For each combination, create two arrays with the same content, `"0123456789"`, so that every byte is different. Call `memmove` in one and `move_bytes` in the other, and compare the two arrays with `memcmp`. Print how many combinations were tested.

::: hint
If the target lies *behind* the source, copy from the back to the front. Otherwise from the front to the back.
:::

::: hint
Three nested loops: `from` from 0 to 10, `to` from 0 to 10, and `n` from 0, as long as `from + n <= 10` and `to + n <= 10`.
:::

::: solution
```c file=ex5.c
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

enum { SIZE = 10 };

void move_bytes(void *to, const void *from, size_t n)
{
    unsigned char *t = to;
    const unsigned char *f = from;

    if ((uintptr_t)t < (uintptr_t)f) {
        for (size_t i = 0; i < n; i++) {
            t[i] = f[i];
        }
    } else {
        for (size_t i = n; i > 0; i--) {
            t[i - 1] = f[i - 1];
        }
    }
}

int main(void)
{
    int tests = 0;

    for (size_t from = 0; from <= SIZE; from++) {
        for (size_t to = 0; to <= SIZE; to++) {
            for (size_t n = 0; from + n <= SIZE && to + n <= SIZE; n++) {
                char a[SIZE + 1] = "0123456789";
                char b[SIZE + 1] = "0123456789";

                memmove(a + to, a + from, n);
                move_bytes(b + to, b + from, n);
                assert(memcmp(a, b, sizeof a) == 0);
                tests++;
            }
        }
    }
    printf("%d combinations tested\n", tests);
    return 0;
}
```

```output for=ex5.c
506 combinations tested
```

You have compared your function with one that is known to be right, for *all* small cases. This is one of the strongest methods of testing that there is.
:::
:::

## Quiz [Core]

```quiz
Q: What is the difference between `memcpy` and `memmove`?
- [ ] `memmove` deletes the source :: The name suggests it, but both copy.
- [ ] `memcpy` stops at the first 0 :: Neither of them pays attention to zeros.
- [x] `memmove` is also right if source and target overlap :: Yes. With `memcpy`, this is undefined.
why: In case of doubt, `memmove`.

Q: `int a[4]; memset(a, 5, sizeof a);` What does `a[0]` contain?
- [x] A large number, with 5 in each of its four bytes :: Yes, 0x05050505.
- [ ] 5 :: Each single *byte* becomes 5, and an `int` has four of them.
- [ ] 0 :: This would be so for `memset(a, 0, sizeof a)`.
why: `memset` works byte by byte. For numbers, only 0 makes sense.

Q: You want to copy 10 `double`s. What is the last argument of `memcpy`?
- [x] `10 * sizeof(double)` :: Yes, or `sizeof to` if `to` is an array with 10 elements.
- [ ] `10` :: This is a single `double` and a quarter.
- [ ] `sizeof(double *)` :: This is the size of an address.
why: The number is always in bytes.

Q: A program uses `memcpy` with overlapping areas, and it has worked for years. Is it right?
- [ ] Yes, otherwise somebody would have noticed :: This is exactly what one thought about Flash.
- [ ] Yes, as long as one does not change the computer :: An update of the library is enough.
- [x] No. The behaviour is undefined, and it can change at any time :: Yes.
why: Tests show what happens today. The standard says what you may rely on.
```

## Summary [Core]

::: summary
- The `mem` functions work with addresses and a number of bytes. They know neither types nor end marks.
- `memcpy` for separate areas, and `memmove` if they can overlap.
- `memset` sets bytes. For numbers, it is only suitable for 0.
- `memcmp` answers "are the bytes equal?". It is not suitable for `double`, or for the order of numbers.
- Write the number with `sizeof`: `sizeof to`, or `count * sizeof to[0]`.

| To do this | Write this |
|---|---|
| copy an array | `memcpy(to, from, sizeof to);` |
| make room at the front, for `n` elements (the array needs one more place) | `memmove(a + 1, a, n * sizeof a[0]);` |
| delete element i | `memmove(&a[i], &a[i + 1], (n - i - 1) * sizeof a[0]);` |
| set to zero | `memset(a, 0, sizeof a);` |
| equal? | `memcmp(a, b, sizeof a) == 0` |
:::

You can now copy, search and compare. What is missing is the way from numbers to texts and back, safely and with a limit: "Room 20.5" out of a text and a number, and the number out of a line that somebody has typed. The next chapter puts texts together and takes them apart.
