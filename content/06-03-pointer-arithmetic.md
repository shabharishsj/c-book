# Pointer arithmetic

In February 2017, a security researcher at Google found strange things in the results of the search engine: passwords, private messages and keys, in the middle of quite harmless web pages. They came from Cloudflare. The pages of millions of websites run through the servers of this company, on their way to the reader. On this way, its servers can change a page a little, for example so that it loads faster. For that, a pointer went through the text of the page from the beginning to the end.

The question "am I at the end?" was asked like this: is the pointer *equal* to the end? In one rare case, the pointer moved forward by two characters at once. Here is what happened then, with a text of 6 characters:

```layers alt="The pointer takes the places 3, 4 and 5, one by one. From 5, it makes a step of two and lands on 7. The end is 6. So the question, is it equal to 6, gets the answer no at each place, also at 7, 8 and all later ones."
The pointer is at | 3 | 4 | 5 | 7 | 8 | 9 | ...
Equal to the end, 6? | no | no | no | no | no | no | no
```

It had jumped over the end. From then on, it was never *equal* to the end again. It went on, through the memory of the server, and copied what it found there into the page. One server works for many websites. So in its memory lay the messages and passwords of completely different people. Google's search engine then stored such pages like all others. When somebody noticed it, more than a million pages with such foreign data had been sent out.

With the question "is the pointer *at or behind* the end?", so `>=` in place of `==`, the walk would have stopped there. But the real mistake was the step before: the pointer should never have got behind the end. In this chapter, you learn how one walks through an array with a pointer, and how one does it without jumping over the end.

::: goals
- Say what `p + 1` means, and why it is not "one byte further"
- Go through an array with a pointer from the first to the last element
- Use the place directly behind the end correctly
- Subtract and compare two pointers, and say when that is allowed
:::

## p + 1 is the next element [Core]

If a pointer points into an array, you can add a whole number to it:

```c file=steps.c
#include <stdio.h>

int main(void)
{
    int a[4] = {10, 20, 30, 40};
    int *p = &a[0];

    printf("%d\n", *p);
    printf("%d\n", *(p + 1));
    printf("%d\n", *(p + 3));

    p = p + 2;
    printf("%d\n", *p);
    printf("%d\n", *(p - 1));
    return 0;
}
```

```output for=steps.c
10
20
40
30
20
```

`p + 1` is the address of the *next element*, and not of the next byte. The compiler knows from the type how large an element is, and it does the multiplication for you. For an `int`, `p + 1` is 4 bytes further, for a `double` 8, and for a `char` 1. You never have to think about bytes.

```memory-diagram for=steps.c title="p moves through the array"
# At the start | 8
[main]
a[0] | 0x7fffffffe530 | 10
a[1] | 0x7fffffffe534 | 20
a[2] | 0x7fffffffe538 | 30
a[3] | 0x7fffffffe53c | 40
p | 0x7fffffffe528 | 0x7fffffffe530 -> a[0]
# After p = p + 2 | 13
[main]
a[0] | 0x7fffffffe530 | 10
a[1] | 0x7fffffffe534 | 20
a[2] | 0x7fffffffe538 | 30
a[3] | 0x7fffffffe53c | 40
p | 0x7fffffffe528 | 0x7fffffffe538 -> a[2]
```

Compare the addresses of `a[0]` and `a[2]`: the difference is 8, two elements of 4 bytes each.

Why the round brackets in `*(p + 1)`? Because the star is stronger than the `+`. First the address must be calculated, and only then can one go there.

### The square brackets are only an abbreviation

`a[i]` and `*(a + i)` mean exactly the same. The standard defines the square brackets in this way: go `i` elements further from the start, and take what is there. Because of that, you can also use brackets with a pointer:

| With square brackets | With a star |
|---|---|
| `p[0]` | `*p` |
| `p[3]` | `*(p + 3)` |
| `&p[3]` | `p + 3` |

`p[1]` means "one element after the place to which `p` points". If `p` points to `a[2]`, `p[1]` is `a[3]`. Use the form that is easier to read. If you want one certain element, that is nearly always the one with the square brackets.

::: mental-model A walk along the houses
An array is a [street of houses](05-02-arrays.md), all of the same width. A pointer is a person who stands in front of one of them. `p + 1` says "one house further". It does not matter whether the houses are 4 or 8 metres wide: the person counts houses, and not metres.

**Where this breaks down:** a person sees where the street ends. A pointer can walk on into the fields, and C does not stop it.
:::

## Walking with a pointer [Core]

You can go through an array without any index. The pointer itself moves:

```c file=walk.c
#include <stdio.h>

int total(const int *first, const int *end)
{
    int sum = 0;

    for (const int *p = first; p < end; p++) {
        sum += *p;
    }
    return sum;
}

int main(void)
{
    int a[5] = {3, 1, 4, 1, 5};

    printf("%d\n", total(a, a + 5));
    printf("%d\n", total(a + 1, a + 3));
    printf("%d\n", total(a, a));
    return 0;
}
```

```output for=walk.c
14
5
0
```

(You may write `a` for `&a[0]`, because the name of an array turns into the address of its first element. And why may `p` change, although there is a `const` in front of it? In `const int *p`, the `const` protects the `int`s: `*p = 5` is forbidden. The pointer itself may move.)

Three things in it are important:

- `p++` moves the pointer to the next element.
- `end` is **not** the last element, but the place *directly behind it*. In an array with 5 elements, that is `a + 5`.
- The loop runs as long as `p` is before `end`. So the last element is still included.

This is the same idea as in `for (i = 0; i < 5; i++)`: the end itself does not belong to it. The number of elements is `end - first`, without any plus or minus 1. (Subtracting two pointers says how many steps it is from one to the other. More about it below.) And the empty range is simply `first == end`, as in the third call.

### The place behind the end

`a + 5` is an address at which no element lies. May one even form it? Yes. C has a special rule for this: the address **directly behind the last element** may be calculated, stored and compared. Only following it is forbidden:

| Expression, for `int a[5]` | Allowed? |
|---|---|
| `a + 4`, `*(a + 4)` | yes, the last element |
| `a + 5` | yes, as an address |
| `*(a + 5)` | **no**, undefined |
| `a + 6` | **no**, not even without the star |
| `a - 1` | **no**, not even without the star |

So there is exactly one place behind the end, and none in front of the beginning.

```quiz
Q: `double d[10]; double *p = d + 10;` What about this?
- [ ] An error, since `d[10]` does not exist :: The address behind the end may be formed. Only following it is forbidden.
- [ ] `p` points 10 bytes behind the start :: It is 10 *elements*, so 80 bytes.
- [x] It is allowed, as long as nobody follows `p` with a star, not even for reading :: Yes. `p` marks the end.
why: The place directly behind the last element is a valid address, but there is nothing to read.
```

## Strings with a pointer [Core]

For strings, you do not know the end beforehand. You walk until you see the end mark:

```c file=strings.c
#include <stdio.h>

size_t text_length(const char *text)
{
    const char *p = text;

    while (*p != '\0') {
        p++;
    }
    return (size_t)(p - text);
}

const char *skip_spaces(const char *text)
{
    while (*text == ' ') {
        text++;
    }
    return text;
}

int main(void)
{
    const char *line = "   hello world";

    printf("%zu\n", text_length(line));
    printf("[%s]\n", skip_spaces(line));
    printf("[%s]\n", line + 9);
    return 0;
}
```

```output for=strings.c
14
[hello world]
[world]
```

`skip_spaces` copies nothing. It hands back an address *in the middle* of the text. From there on, it is a perfectly normal string, because it still ends at the same end mark. That is why `line + 9` can be printed with `%s`, too. This is fast, and you will see it very often.

## Subtracting and comparing [Core]

If two pointers point into the *same* array, you can subtract them. The result says how many elements it is from one to the other. From `a[2]` to `a[7]`, that is 5 steps:

```c file=difference.c
#include <stddef.h>
#include <stdio.h>

int main(void)
{
    int a[8] = {0};
    int *p = &a[2];
    int *q = &a[7];
    ptrdiff_t distance = q - p;

    printf("%td\n", distance);
    printf("%td\n", p - q);
    printf("%d %d\n", p < q, p + 5 == q);
    return 0;
}
```

```output for=difference.c
5
-5
1 1
```

Again, elements are counted and not bytes. The type of the result is called `ptrdiff_t`. It comes from `stddef.h`, it is signed, and it is printed with `%td`.

What makes sense, and what does not?

| Expression | Meaning |
|---|---|
| `p + 3`, `p - 3` | an address, 3 elements further or back |
| `q - p` | a number of elements |
| `p < q`, `p == q` | which one comes first? Is it the same place? |
| `p + q` | an error. The sum of two house numbers means nothing. |

And one condition holds for `-`, `<`, `>`, `<=` and `>=`: both must belong to **the same array** (the place behind the end counts as well). For pointers to different variables, these operations are undefined. Only `==` and `!=` are allowed for any two pointers of the same type.

```flow alt="May I calculate with this pointer? The new address must lie between the first element and the place behind the last one. Then the address is allowed. If it is not the place behind the last one, the star is allowed as well."
You calculate a new address, `p + n` -> Where is it? -in the array-> You may follow it with a star [good]
Where is it? -just behind the end-> You may store and compare it, but not follow it
Where is it? -anywhere else-> Undefined, even without a star [bad]
```

::: in-firmware Walking over the registers
A program controls a chip by reading and writing numbers at certain addresses, its *registers*. In the manual, you find sentences such as: "The eight data registers begin at address 0x4001204C, 4 bytes apart." For C, that is an array of eight `uint32_t`. With a pointer to the first one, `p[3]` is the fourth register, and nobody has to calculate an address by hand. And when a block of measurements is copied from one array to another, that is often a loop with two pointers, one for reading and one for writing.
:::

## Mistakes everyone makes [Core]

::: mistake Jumping over the end
```c file=jump.c broken
#include <stdio.h>

int main(void)
{
    int a[5] = {1, 2, 3, 4, 5};
    int count = 0;

    for (int *p = a; p != a + 5; p += 2) {
        count++;
        if (count > 100) {
            printf("Emergency stop\n");
            break;
        }
    }
    return 0;
}
```

```output for=jump.c
Emergency stop
```

**What you see:** the loop does not stop at the end. The emergency stop had to end it. (The program has left the array long before that, so its behaviour is undefined. On another computer, something else may happen.)

**Why:** `p` takes the places 0, 2, 4 and 6. The place 5 is jumped over, so `!=` never becomes false. That is exactly the mistake from the beginning of this chapter. 

**Fixed:** with an index: `for (int i = 0; i < 5; i += 2)`. An index may be too large without any harm, as long as you do not use it.

**How to avoid it:** for steps larger than 1, always use an index. A pointer would have to go to `a + 6`, and even this address is not allowed. For steps of 1, use a pointer with `<` and not with `!=`. Then a mistake at least does not make the loop run on.
:::

::: mistake Forgetting the round brackets
```c file=brackets.c broken
#include <stdio.h>

int main(void)
{
    int a[3] = {10, 20, 30};
    int *p = a;

    printf("%d\n", *p + 1);
    printf("%d\n", *(p + 1));
    return 0;
}
```

```output for=brackets.c
11
20
```

**What you see:** 11 in place of 20.

**Why:** the star binds more tightly than the `+`. So `*p + 1` means "the value, plus 1".

**Fixed:** `*(p + 1)`, or better `p[1]`.

**How to avoid it:** write `p[1]` if you want an element. Then you need no round brackets at all.
:::

Some shorter ones:

- **Multiplying by the size yourself.** `p + i * sizeof(int)` goes four times too far. The compiler already does it.
- **Changing the start.** After `text++` in a loop, you no longer know where the text began. If you need the start again, use a second pointer.
- **Backwards with `p >= a`.** To make this condition false, `p` would have to become `a - 1`, and this address is not allowed. Begin with `p` at the place behind the last element, and test *before* you go back: `while (p > a) { p--; ... }`.
- **`sizeof p` for the length.** This is the size of the pointer, always 8 on a 64-bit PC.

::: wondering
**Is walking with a pointer faster than an index?** It once was. Today, compilers make the same machine code out of both. So choose what is easier to read. For arrays with a known length, that is mostly the index. For strings, it is often the pointer.

**What does `*p++` mean?** Take the value at `p`, and then move `p` on by one. The `++` belongs to `p`, because `++` binds more tightly than the star. But `p++` hands back the *old* address, and the star follows this one. It is very common in C code. If `to` and `from` are pointers and `n` is the number of elements, `while (n-- > 0) { *to++ = *from++; }` copies `n` elements. Learn to read it. In your own code, two lines are fine.

**Why does C allow the place behind the end, but not the one in front of the start?** Because walking forward ends there with each normal loop. For the front, the makers of the standard saw no comparable need. On some old machines, the address before the start could not even be formed.
:::

::: tip Think in half-open ranges
Get used to describing a part of an array by two addresses: the first element, and the place *behind* the last one. In mathematics, one writes it as [first, end): the square bracket means that `first` belongs to it, and the round one that `end` does not. Then `end - first` is the number, two neighbouring parts fit together without a gap, and an empty part needs no special case. C++, Python and many other languages count in the same way.
:::

::: fun-fact Why 5[a] is allowed
`a[5]` means `*(a + 5)`. In an addition, the order does not matter, so it is the same as `*(5 + a)`. And that can be written as `5[a]`. It is real C, every compiler accepts it, and even `2["cat"]` works: it is the letter `t`.

This is not a hidden feature that somebody wanted. It simply follows from the definition. The language B, the predecessor of C, already had it. Nobody uses it, except for puzzles.
:::

## Pointers into a grid [Deeper]

A pointer to `int` that walks through `int g[3][4]` may only move within *one row*, if you take the standard literally. In memory, the rows lie one behind the other without a gap, and with most compilers, a walk through the whole grid works. But the first row is an array of its own with 4 elements. So strictly speaking, `&g[0][0] + 5` is already undefined. To be on the safe side, use two loops. Or use an array with only one dimension, and calculate the index yourself: row x number of columns + column.

A pointer to a *whole row* is also possible: `int (*row)[4] = g;`. Here, `row + 1` is a complete row further, 16 bytes. How to read such declarations is the topic of [Reading declarations](06-07-reading-declarations.md).

## The exact rules [Expert]

- For pointer arithmetic, a single variable counts as an array with one element. So for `int n;`, the address `&n + 1` may be formed, but not followed.
- The operation `p + n` is undefined as soon as the *result* lies outside, even if you go back again at once. `p + 10 - 10` can be undefined, although "nothing remains of it". The sanitizer `undefined` finds a part of these cases.
- Suppose that `n` comes from outside, and you want to know whether `n` elements still fit between `p` and `end`. Do not write `if (p + n > end)`: if `n` is too large, `p + n` is already undefined, and the compiler may draw wrong conclusions. Compare the numbers: `if (n > end - p)`. (If `n` is a `size_t`, convert the difference: `(size_t)(end - p)`.)
- `ptrdiff_t` could be too small for the difference in an array that takes more than half of all possible addresses. Then the subtraction is undefined. GCC does not allow objects that large.
- Adding 0 to a null pointer is undefined in C17, although it is harmless on all common machines. C++ allows it, and there are plans to allow it in C as well.
- Pointers to different arrays can only be compared with `==` and `!=`. And even there is a trap: the address behind the end of one array can be equal to the start of another one, if they happen to lie next to each other.

## Exercises [Core]

Save your answers in `my-work/06-03/`, and check them from there with
`python3 ../../tools/try.py 06-03 1`.

::: exercise 1 Predict, then change
What does this program print? Draw the array, and move your finger.

```c file=ex1-start.c
#include <stdio.h>

int main(void)
{
    int a[6] = {5, 10, 15, 20, 25, 30};
    int *p = a + 1;
    int *q = &a[4];

    printf("%d\n", *p + *q);
    printf("%d\n", p[2]);
    printf("%td\n", q - p);
    p += 3;
    printf("%d\n", p == q);
    return 0;
}
```

```output for=ex1-start.c predict
35
20
3
1
```

Save it as `ex1.c`, and change only the line `int *p = a + 1;`, so that the second line of the output is `30`. The last line will then be 0.

::: hint
`p[2]` is two elements behind `p`. The 30 has the index 5.
:::

::: hint
So `p` must begin at `a + 3`. After that, `p += 3` leads exactly to the place behind the end, and that is just allowed.
:::

::: solution
```c file=ex1.c
#include <stdio.h>

int main(void)
{
    int a[6] = {5, 10, 15, 20, 25, 30};
    int *p = a + 3;
    int *q = &a[4];

    printf("%d\n", *p + *q);
    printf("%d\n", p[2]);
    printf("%td\n", q - p);
    p += 3;
    printf("%d\n", p == q);
    return 0;
}
```

```output for=ex1.c
45
30
1
0
```
:::
:::

::: exercise 2 Complete the search
`find_char` should hand back the address of the first place where a character occurs in a text, or `NULL` if it does not occur. Save the program as `ex2.c`, and complete it without any index.

```c file=ex2-starter.c starter
#include <assert.h>
#include <stdio.h>

const char *find_char(const char *text, char wanted)
{
    return NULL;
}

int main(void)
{
    const char *mail = "ada@example.org";
    const char *at = find_char(mail, '@');

    assert(find_char(mail, '#') == NULL);
    assert(find_char("", 'x') == NULL);
    assert(at != NULL);
    printf("%td characters in front, then %s\n", at - mail, at + 1);
    return 0;
}
```

::: hint
Walk with `text` itself. It is a copy, so the caller does not notice.
:::

::: hint
As long as `*text` is not the end mark: if it is the wanted one, hand back `text`. Otherwise, go on by one.
:::

::: solution
```c file=ex2.c
#include <assert.h>
#include <stdio.h>

const char *find_char(const char *text, char wanted)
{
    while (*text != '\0') {
        if (*text == wanted) {
            return text;
        }
        text++;
    }
    return NULL;
}

int main(void)
{
    const char *mail = "ada@example.org";
    const char *at = find_char(mail, '@');

    assert(find_char(mail, '#') == NULL);
    assert(find_char("", 'x') == NULL);
    assert(at != NULL);
    printf("%td characters in front, then %s\n", at - mail, at + 1);
    return 0;
}
```

```output for=ex2.c
3 characters in front, then example.org
```

The library has this function as `strchr`.
:::
:::

::: exercise 3 Repair the mirror
`reverse` should turn an array round with two pointers that move towards each other. The program should print `5 4 3 2 1`. An empty array does not have to work here. (For it, there is no last element.) One mistake shows as soon as you compile and run it. Two others are hidden: the name `end` promises something that is not true here, and with 4 elements, the program would never end. Repair all three. Save it as `ex3.c`.

```c file=ex3-starter.c starter
#include <stdio.h>

void reverse(int *first, int *end)
{
    int *left = first;
    int *right = end;

    while (left != right) {
        int kept = *left;

        *left = *right;
        *right = kept;
        left++;
        right--;
    }
}

int main(void)
{
    int a[5] = {1, 2, 3, 4, 5};

    reverse(a, a + 4);
    for (int i = 0; i < 5; i++) {
        printf("%d ", *a + i);
    }
    printf("\n");
    return 0;
}
```

::: hint
`end` should be the place behind the last element, as everywhere. So the call is not right, and inside of the function, `right` has to begin somewhere else.
:::

::: hint
Look at the `printf`, too: does the star or the `+` come first? And try the loop with 4 elements: do `left` and `right` ever become equal?
:::

::: solution
```c file=ex3.c
#include <stdio.h>

void reverse(int *first, int *end)
{
    while (first < end) {
        int kept = *first;

        end--;
        *first = *end;
        *end = kept;
        first++;
    }
}

int main(void)
{
    int a[5] = {1, 2, 3, 4, 5};

    reverse(a, a + 5);
    for (int i = 0; i < 5; i++) {
        printf("%d ", a[i]);
    }
    printf("\n");
    return 0;
}
```

```output for=ex3.c
5 4 3 2 1
```

Because `end` first moves back and is then used, it is always on a real element when the star is applied. With `<`, it also works for an even number, and for an empty array.
:::
:::

::: exercise 4 From an empty file
Write a function `int count_words(const char *text)` that counts the words in a text with a moving pointer. Words are separated by one or more spaces. At the start and at the end, there may also be spaces. Test it with `assert` for `""`, `"   "`, `"one"`, `"  two words "` and `"a b c"`. Then print `All tests passed.` Save the program as `ex4.c`.

::: hint
Repeat two steps: skip all spaces, then skip a word. If there is still something after the spaces, that is one more word.
:::

::: hint
Three loops: the outer one runs as long as the text is not at its end. In it, there is one for spaces and one for all characters that are neither a space nor the end mark.
:::

::: solution
```c file=ex4.c
#include <assert.h>
#include <stdio.h>

int count_words(const char *text)
{
    int count = 0;

    while (*text != '\0') {
        while (*text == ' ') {
            text++;
        }
        if (*text != '\0') {
            count++;
        }
        while (*text != ' ' && *text != '\0') {
            text++;
        }
    }
    return count;
}

int main(void)
{
    assert(count_words("") == 0);
    assert(count_words("   ") == 0);
    assert(count_words("one") == 1);
    assert(count_words("  two words ") == 2);
    assert(count_words("a b c") == 3);
    printf("All tests passed.\n");
    return 0;
}
```

```output for=ex4.c
All tests passed.
```
:::
:::

::: challenge 5 Two sorted lists
Two arrays are already sorted. Write a function that merges them into a third one, which is sorted, too:

`int *merge(int *to, const int *a, const int *a_end, const int *b, const int *b_end)`

It goes through each array only once, from the front to the back, and it does *not* sort. It walks with one pointer through each array and always takes the smaller of the two values. It hands back the place behind the last value that it has written, so that the caller knows how many there are.

Test it with `{1, 4, 9}` and `{2, 3, 10, 12}`, with an empty first list, with an empty second list, and with equal values. (For an empty list, hand over the same address twice: `merge(to, a, a, b, b + 4)`.) Then print the first result in one line:

```
7 values: 1 2 3 4 9 10 12
```

::: hint
Imagine two stacks of numbered cards. You see only the top one of each. Which one do you take? And what do you do when one of the stacks is empty?
:::

::: hint
First a loop as long as *both* have something left. After that, two loops that copy the rest. At most one of the two has anything to do.
:::

::: solution
```c file=ex5.c
#include <assert.h>
#include <stdio.h>

/* to must have room for all values. Hands back the place behind the last one. */
int *merge(int *to, const int *a, const int *a_end, const int *b, const int *b_end)
{
    while (a < a_end && b < b_end) {
        if (*a <= *b) {
            *to = *a;
            a++;
        } else {
            *to = *b;
            b++;
        }
        to++;
    }
    while (a < a_end) {
        *to = *a;
        to++;
        a++;
    }
    while (b < b_end) {
        *to = *b;
        to++;
        b++;
    }
    return to;
}

int main(void)
{
    const int x[3] = {1, 4, 9};
    const int y[4] = {2, 3, 10, 12};
    int result[8] = {0};

    assert(merge(result, x, x, y, y) == result);
    assert(merge(result, x, x + 3, y, y) == result + 3);
    assert(result[2] == 9);
    assert(merge(result, x, x, y, y + 4) == result + 4);
    assert(result[3] == 12);
    assert(merge(result, x, x + 3, x, x + 3) == result + 6);
    assert(result[0] == 1 && result[1] == 1 && result[5] == 9);

    int *end = merge(result, x, x + 3, y, y + 4);

    printf("%td values:", end - result);
    for (const int *p = result; p < end; p++) {
        printf(" %d", *p);
    }
    printf("\n");
    return 0;
}
```

```output for=ex5.c
7 values: 1 2 3 4 9 10 12
```

This is the heart of *merge sort*, one of the fast methods for sorting. In [Part 14](14-11-sorting.md), you will build it completely.
:::
:::

## Quiz [Core]

```quiz
Q: `int *p` contains the address 1000, and an `int` has 4 bytes. What is `p + 3`?
- [ ] 1003 :: This would be so for a `char *`.
- [ ] An error. One cannot calculate with addresses :: Adding a whole number is allowed.
- [x] 1012 :: Yes. 3 elements of 4 bytes each.
why: The compiler counts in elements, and it knows their size from the type.

Q: How do you write `*(p + i)` more simply?
- [ ] `*p + i` :: This is the value at `p`, plus `i`.
- [x] `p[i]` :: Yes. It is defined in exactly this way.
- [ ] `&p[i]` :: This is the address `p + i`, without the star.
why: The brackets are an abbreviation, and they also work for pointers.

Q: `p` and `q` point into the same array of `double`s. What does `q - p` give?
- [x] The number of elements from `p` to `q` :: Yes, as a `ptrdiff_t`.
- [ ] The number of bytes between them :: Then you would have to divide by 8. The compiler has already done that.
- [ ] The difference of the two values :: For that, you need `*q - *p`.
why: Subtraction is the opposite of `p + n`, and so it also counts elements.

Q: Which condition is the safest for a loop that walks to `end`?
- [ ] `p != end` :: If the pointer ever jumps over the end, it never stops.
- [ ] `p <= end` :: Then `end` itself is still read, and nothing lies there.
- [x] `p < end` :: Yes. It also stops if the pointer has gone too far.
why: The end is the first place that does not belong to it any more.
```

## Summary [Core]

::: summary
- `p + n` is the address `n` elements further. The compiler takes care of the size.
- `p[i]` is an abbreviation for `*(p + i)`.
- The address directly behind the last element is allowed, but not the star in front of it. Everything further out is not allowed at all.
- `q - p` counts elements. Subtraction and `<` make sense only within one array.
- Describe parts of an array by `first` and `end`, with `end` behind the last element.

| To do this | Write this |
|---|---|
| walk through an array | `for (int *p = a; p < a + n; p++) { ... *p ... }` |
| walk through a string | `while (*p != '\0') { ... p++; }` |
| number of elements | `end - first` |
| type and format of a difference | `ptrdiff_t`, `%td` |
| the rest of a text from place 9 on | `text + 9` |
:::

After this chapter, one could think that arrays and pointers are the same thing. You can even read it in some books. It is wrong, and the next chapter shows with a small experiment how wrong it can be.
