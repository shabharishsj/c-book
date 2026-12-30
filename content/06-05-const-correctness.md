# Const correctness

Can one variable have two values at the same time?

```c file=two-values.c broken
#include <stdio.h>

int main(void)
{
    const int limit = 5;
    int *p = (int *)&limit;

    *p = 6;
    printf("limit = %d, *p = %d\n", limit, *p);
    printf("same place: %d\n", &limit == p);
    return 0;
}
```

Compiled with `-O2`, the program prints this:

```output for=two-values.c tool=O2
limit = 5, *p = 6
same place: 1
```

It is one and the same place in memory, and the program prints two values for it, 5 and 6. What has happened?

1. The program promised with `const` that `limit` never changes.
2. The compiler believed it. In the `printf`, it did not read `limit` from memory. It put a 5 there directly, while it was compiling.
3. The program broke its promise, with a cast. When it runs, `*p = 6` writes a 6 into the place of `limit`.
4. The `printf` prints the 5 that was put in beforehand, and for `*p`, the 6.

Step 3 is the forbidden one: writing to a variable that was declared with `const` is undefined behaviour. And this is what it can look like.

`const` is a promise to the compiler, and also to every person who reads your code. In this chapter, you learn how to say precisely *what* you promise. With pointers, there are two different things that can stay constant.

::: goals
- Read and write the four combinations of a pointer and `const`
- Put `const` in the right places in your functions
- Explain why you can add a `const`, but should never take it away
- Read an error message about `const`, and find the real cause
:::

## Two things can be constant [Core]

With a pointer, there are always two objects: the pointer itself, and the thing at the end of the arrow. Each of them can be constant or not:

```c file=four.c
#include <stdio.h>

int main(void)
{
    int n = 1;
    int m = 2;

    int *a = &n;                /* everything may change */
    const int *b = &n;          /* *b must not change */
    int *const c = &n;          /* c must not change */
    const int *const d = &n;    /* neither may change */

    *a = 10;
    a = &m;
    b = &m;
    *c = 30;

    printf("%d %d %d %d\n", *a, *b, *c, *d);
    return 0;
}
```

```output for=four.c
2 2 30 30
```

| Declaration | `*p = 5` | `p = &m` | In words |
|---|---|---|---|
| `int *p` | yes | yes | pointer to `int` |
| `const int *p` | **no** | yes | pointer to a constant `int` |
| `int *const p` | yes | **no** | constant pointer to `int` |
| `const int *const p` | **no** | **no** | constant pointer to a constant `int` |

How can you remember this? **Read from right to left, beginning at the name:**

- `const int *p`: *p is a pointer to an int that is const.*
- `int *const p`: *p is a const pointer to an int.*

Or remember what the `const` stands next to: if it stands in front of the star, it protects the *target*. If it stands behind the star, directly at the name, it protects the *pointer*.

(`int const *p` means the same as `const int *p`. What counts is only on which side of the star it stands.)

If you break the promise by accident, the compiler tells you:

```c file=broken-promise.c should-fail
#include <stdio.h>

int main(void)
{
    int n = 1;
    int m = 2;
    const int *b = &n;
    int *const c = &n;

    *b = 5;
    c = &m;
    printf("%d %d\n", *b, *c);
    return 0;
}
```

```output for=broken-promise.c tool=compiler
broken-promise.c: In function ‘main’:
broken-promise.c:10:8: error: assignment of read-only location ‘*b’
   10 |     *b = 5;
      |        ^
broken-promise.c:11:7: error: assignment of read-only variable ‘c’
   11 |     c = &m;
      |       ^
```

"read-only location '*b'": the target is protected. "read-only variable 'c'": the pointer itself is protected. The two messages say exactly which of the two it is.

::: mental-model A museum guide
`const int *p` is like a visitor in a museum. The visitor walks from one picture to the next, but must not touch any of them. `int *const p` is like the painter who repairs one certain picture. This person may paint on it, but is not allowed to go to another one.

**Where this breaks down:** the visitor must not touch the picture, but it can still change, because the painter works on it. `const int *p` does not say "this value never changes". It only says "it is not changed *through p*".
:::

The last sentence is important. In `four.c`, `d` points to `n`, and through `d`, nobody may change `n`. But `*c = 30` changes `n` all the same, by another way. That is why `*d` is 30 at the end. So the target need not be constant itself. `const int *` is a promise about the *path*, and not about the variable.

```quiz
Q: `const char *text = "Mia";` Which line is allowed?
- [x] `text = "Pia";` :: Yes. The pointer itself is not protected. It now leads to another text.
- [ ] `text[0] = 'P';` :: The letters are protected. The `const` stands in front of the star.
- [ ] Neither of them :: This would be so for `const char *const text`.
why: In front of the star, the target is protected. The pointer may move.
```

## const in your functions [Core]

In practice, you need mainly *one* of the four: `const type *` as a parameter. It is the sign for "I only look":

```c file=functions.c
#include <stdio.h>

int count_above(const int *list, size_t count, int limit)
{
    int found = 0;

    for (size_t i = 0; i < count; i++) {
        if (list[i] > limit) {
            found++;
        }
    }
    return found;
}

void cut_to(int *list, size_t count, int limit)
{
    for (size_t i = 0; i < count; i++) {
        if (list[i] > limit) {
            list[i] = limit;
        }
    }
}

int main(void)
{
    const int fixed[3] = {5, 50, 500};
    int changing[3] = {5, 50, 500};

    printf("%d\n", count_above(fixed, 3, 10));
    printf("%d\n", count_above(changing, 3, 10));
    cut_to(changing, 3, 100);
    printf("%d\n", changing[2]);
    return 0;
}
```

```output for=functions.c
2
2
100
```

This is what may be handed to which parameter:

```layers alt="An array that may change can be handed to both kinds of parameters. A const array can be handed only to a parameter with const."
The array | to `const int *list` | to `int *list`
`int changing[3]` | allowed | allowed
`const int fixed[3]` | allowed | warning: the promise would be lost
```

`count_above` accepts both arrays. `cut_to` accepts only the one that may be changed. With `cut_to(fixed, 3, 100)`, the compiler would warn.

This has a consequence that surprises many people: one missing `const` causes trouble in many places. Suppose `count_above` had no `const`, although it changes nothing. Then the compiler would warn each time you hand over a constant table such as `fixed`. And think of a function `report(const int *list, size_t count)` that wants to call `count_above(list, count, 10)`. It has promised not to change the list, and now it would hand it to a function that has not promised it. So there would be a warning here, too. So put the `const` in **from the beginning**, in every function that only reads. Adding it later to a large program is hard work, because one function after the other is affected.

This habit, `const` everywhere where nothing is changed, is called **const correctness**.

| Parameter | When |
|---|---|
| `const int *list` | the function only reads |
| `int *list` | the function changes the target, or fills it |
| `int n` | a normal value. It is copied, so a `const` tells the caller nothing. |

### What to hand back

If a function hands back a pointer to something that the caller must not change, the *result* should be `const` as well:

`const char *weekday(int number);`

You wrote this function in [the last chapter](06-04-arrays-versus-pointers.md). It hands back the address of a text in quotes, and such texts must not be changed. If the caller then writes `char *day = weekday(3);`, the compiler warns. Without the `const`, somebody would sooner or later try to change the text in place, and the program would crash.

## Adding is allowed, removing is not [Core]

An `int *` may be stored in a `const int *` without any cast. You only promise more than you have to. In the opposite direction, it is dangerous:

```c file=remove.c broken
#include <stdio.h>

int main(void)
{
    const int table[3] = {1, 2, 3};
    int *p = table;

    printf("%d\n", p[0]);
    return 0;
}
```

```output for=remove.c tool=compiler
remove.c: In function ‘main’:
remove.c:6:14: warning: initialization discards ‘const’ qualifier from pointer target type [-Wdiscarded-qualifiers]
    6 |     int *p = table;
      |              ^~~~~
```

"discards 'const' qualifier": *qualifier* is the general name for words such as `const` that are added to a type, and "discards" means "throws away". So the promise gets lost here. Through `p`, one could now change the table, and nobody would notice.

What do you do with such a warning? There are three good answers, and mostly it is the first one:

1. **The new pointer needs a `const`, too.** `const int *p = table;`
2. **The original should not be `const`**, because it is really supposed to change.
3. **You need a copy.** The original must stay as it is, and you want a changed version. Then copy it into an array of your own, and change that.

And there is a bad answer: a cast, `(int *)table`. This only silences the warning. If somebody writes through `p`, you get the program from the beginning of this chapter.

```flow alt="The compiler says: discards const. Is something to be changed through the new pointer? If no, write const in front of it as well. If yes: may the original be changed at all? If yes, remove the const there. If no, make a copy and change that."
GCC says `discards 'const' qualifier` -> Do you want to write through the new pointer? -no-> Give the new pointer a `const`, too [good]
Do you want to write through the new pointer? -yes-> May the original be changed? -yes-> Remove the `const` from the original
May the original be changed? -no-> Make a copy, and change the copy
```

::: in-firmware Read-only registers
On a chip, there are registers that the hardware writes and that the program may only read, for example the value of a sensor. For these, you find in the header files of the manufacturers:

`const volatile uint32_t *sensor;`

`volatile` is a word that you do not know yet. It tells the compiler: "this value can change at any time without you. So read it from memory each time." Together, the two look like a contradiction. `const`: *you* must not change it. `volatile`: the hardware can change it. Both are true. If somebody writes to this register by accident, the compiler stops them.
:::

## Mistakes everyone makes [Core]

::: mistake const in the wrong place
```c file=wrong-side.c should-fail
#include <stdio.h>

void show_all(const char *const text)
{
    while (*text != '\0') {
        printf("%c-", *text);
        text++;
    }
    printf("\n");
}

int main(void)
{
    show_all("abc");
    return 0;
}
```

```output for=wrong-side.c tool=compiler
wrong-side.c: In function ‘show_all’:
wrong-side.c:7:13: error: increment of read-only parameter ‘text’
    7 |         text++;
      |             ^~
```

**What you see:** an error for `text++`, although the letters are not being changed.

**Why:** the second `const` protects the pointer, and it is supposed to walk.

**Fixed:** `const char *text`

**How to avoid it:** ask what should stay as it is: the letters, or the place to which you are pointing? For parameters, it is nearly always the letters.
:::

::: mistake A const that promises too much
```c file=still-changes.c broken
#include <stdio.h>

int main(void)
{
    int level = 20;
    const int *view = &level;
    int before = *view;

    level = 90;
    printf("before %d, now %d\n", before, *view);
    return 0;
}
```

```output for=still-changes.c
before 20, now 90
```

**What you see:** the value behind a `const int *` has changed.

**Why:** the `const` only forbids to write *through `view`*, so `*view = 90` would be an error. `level` is a normal variable, and everybody who knows its name can change it.

**Fixed:** if you need the old value, copy it, as `before` does.

**How to avoid it:** read `const int *p` as "read-only access", and not as "constant value".
:::

Some shorter ones:

- **Leaving `const` out because "it works without it".** It works until somebody hands over a constant table.
- **`const` in front of simple parameters.** `int f(const int n)` is allowed, but it interests only the author of `f`. It is of no use to the caller, who only hands over a copy anyway.
- **Casting `const` away without a reason.** There is only one good reason: you must call an old function whose author has forgotten the `const`, and you know for certain that it does not write. Then write a comment that says so.
- **`const int *p, q;`.** The `const int` holds for both, and the star only for `p`. So `q` is a constant without a value, and useless. One declaration per line, as always.

::: wondering
**Does `const` make a program faster?** With a variable such as `const int limit = 5;`, sometimes a little: at the beginning of the chapter, the compiler did not have to read it from memory. With `const int *` as a parameter, practically never, because the target may change in other ways. The gain is that people make fewer mistakes.

**Does the library keep to these rules?** Mostly. One exception is `strchr`, which looks for a character in a text and hands back its address, like your `find_char`. It gets a `const char *`, but hands back a `char *`. So after `char *p = strchr("abc", 'b');`, one can write to the text through `p`, and GCC does not warn. This is a known weakness from the early days. C23 repairs it.

**Must I initialise a constant pointer at once?** Yes. Without a first value, it contains a random address, and because of the `const`, you can never store a better one.
:::

::: tip Start with const, and remove it if necessary
Get used to writing each pointer parameter with `const` first. If the compiler then complains because your function really has to write, delete the `const`. In this way, you have never forgotten one, and each parameter *without* `const` has a meaning: here, something is changed.
:::

::: fun-fact "Noalias must go"
When C was standardised in the 1980s, the committee took over the word `const` from C++, and in the last phase, it wanted to add a third word next to `const` and `volatile`: `noalias`. It was to help the compiler with optimising.

Dennis Ritchie, who had invented C, normally kept out of the committee's work. But in March 1988, he wrote the committee a long and unusually sharp comment. One sentence of his from those days became famous: "Noalias must go." His argument was this. If you forget a `const`, the program still works. But `noalias` was a promise that two pointers never lead to the same place. With it, the compiler may keep values in registers for longer, and the program becomes faster. If a programmer gave this promise by mistake, though, the program would calculate wrongly, and nobody could see why. The word disappeared from the draft.

Eleven years later, the idea came back, more carefully worked out, under the name `restrict`. You will meet it in [the chapter on memory functions](06-11-memory-functions.md).
:::

## const and typedef, const and arrays [Deeper]

For an array, `const int a[5]` protects all elements. There is nothing else to protect, because the array itself cannot be moved anyway. (As a parameter, `const int a[]` is a pointer, and it means `const int *a`. So the pointer may move there.)

In C, you can give a type a name of your own. `typedef int *IntPtr;` makes `IntPtr` a second name for the type `int *`. (More about it in [two chapters](06-07-reading-declarations.md).) There is a trap in this. With this name, then `const IntPtr p` is a *constant pointer*, so `int *const p`, and not `const int *p`. The `const` belongs to the whole type and is not simply put in front as text. This is one of the reasons why one should not hide stars behind such names.

## Pointers to pointers and const [Expert]

This section uses two stars. Read it after [the next chapter](06-06-pointers-to-pointers.md).

With one star, you can always add a `const`: `int *` becomes `const int *`. With two stars, that does not work: `int **` does *not* become `const int **`. Newer versions of GCC report an error, and with good reason. Otherwise, one could remove a `const` without any cast:

```c
const int fixed = 1;
int *p;
const int **pp = &p;    /* suppose that this were allowed */
*pp = &fixed;           /* *pp is p. So now p points to fixed */
*p = 2;                 /* and fixed would be changed */
```

With one more `const`, `const int *const *pp = &p;`, the third line would be forbidden, and so nothing could go wrong. C++ allows this. C17 does not, so GCC reports an error here as well. If you need it, for example to hand a list of texts to a function that only reads, write a cast. This is one of the rare cases in which it does no harm.

Further details:

- Writing through a pointer from which `const` was cast away is only undefined if the *original variable* was declared with `const`. If it is a normal variable, it is allowed.
- With `-Wcast-qual`, GCC warns also about casts that remove a `const`.
- The `const` of a parameter itself (`int *const p`) does not interest the caller, so it does not count when the compiler compares a prototype with the definition. One of them may have it, and the other one not.
- String literals have the type `char []` in C, although they must not be changed. With `-Wwrite-strings`, they become `const char []`.

## Exercises [Core]

Save your answers in `my-work/06-05/`, and check them from there with
`python3 ../../tools/try.py 06-05 1`.

::: exercise 1 Predict, then change
What does this program print?

```c file=ex1-start.c
#include <stdio.h>

int main(void)
{
    int x = 3;
    int y = 4;
    const int *p = &x;
    int *const q = &y;

    x = 5;
    *q = *p + 1;
    p = q;
    y = y + 10;
    printf("%d %d %d %d\n", x, y, *p, *q);
    return 0;
}
```

```output for=ex1-start.c predict
5 16 16 16
```

Save it as `ex1.c`, and change only the line `p = q;`, so that it prints `5 16 5 16`.

::: hint
Where does `p` have to point at the end?
:::

::: hint
Which address does it already contain before this line?
:::

::: solution
```c file=ex1.c
#include <stdio.h>

int main(void)
{
    int x = 3;
    int y = 4;
    const int *p = &x;
    int *const q = &y;

    x = 5;
    *q = *p + 1;
    p = &x;
    y = y + 10;
    printf("%d %d %d %d\n", x, y, *p, *q);
    return 0;
}
```

```output for=ex1.c
5 16 5 16
```

You could also delete the line, because `p` already points to `x`.
:::
:::

::: exercise 2 Complete the functions
Four functions, and the first line of each one should say what it changes. Look only at the pointers: add `const` in front of the star wherever nothing is written through it, and nowhere else. Then complete `copy_list`: it copies `count` elements from `from` to `to`. Save the program as `ex2.c`. It must compile without warnings.

```c file=ex2-starter.c starter
#include <assert.h>
#include <stdio.h>

int sum(int *list, size_t count)
{
    int total = 0;

    for (size_t i = 0; i < count; i++) {
        total += list[i];
    }
    return total;
}

void add_to_all(int *list, size_t count, int amount)
{
    for (size_t i = 0; i < count; i++) {
        list[i] += amount;
    }
}

void copy_list(int *to, int *from, size_t count)
{
}

char *unit(void)
{
    return "litres";
}

int main(void)
{
    const int fixed[3] = {1, 2, 3};
    int work[3] = {0};

    copy_list(work, fixed, 3);
    add_to_all(work, 3, 10);
    assert(sum(fixed, 3) == 6);
    assert(sum(work, 3) == 36);
    printf("%d %s\n", sum(work, 3), unit());
    return 0;
}
```

::: hint
For each parameter with a star: does the function write to `*parameter` or `parameter[i]`?
:::

::: hint
Three places need a `const`. One of them is not a parameter.
:::

::: solution
```c file=ex2.c
#include <assert.h>
#include <stdio.h>

int sum(const int *list, size_t count)
{
    int total = 0;

    for (size_t i = 0; i < count; i++) {
        total += list[i];
    }
    return total;
}

void add_to_all(int *list, size_t count, int amount)
{
    for (size_t i = 0; i < count; i++) {
        list[i] += amount;
    }
}

void copy_list(int *to, const int *from, size_t count)
{
    for (size_t i = 0; i < count; i++) {
        to[i] = from[i];
    }
}

const char *unit(void)
{
    return "litres";
}

int main(void)
{
    const int fixed[3] = {1, 2, 3};
    int work[3] = {0};

    copy_list(work, fixed, 3);
    add_to_all(work, 3, 10);
    assert(sum(fixed, 3) == 6);
    assert(sum(work, 3) == 36);
    printf("%d %s\n", sum(work, 3), unit());
    return 0;
}
```

```output for=ex2.c
36 litres
```
:::
:::

::: exercise 3 Repair the title
This program should print a title with a line of `=` below it, and after that, the same title again, unchanged. Somebody has distributed `const` and casts at random until the compiler was silent. It crashes. Repair it without a single cast. Save it as `ex3.c`.

```
Report
======
Report
```

```c file=ex3-starter.c starter
#include <stdio.h>

void underline(const char *const text)
{
    char *p = (char *)text;

    while (*p != '\0') {
        *p = '=';
        p++;
    }
    printf("%s\n", text);
}

int main(void)
{
    const char *title = "Report";

    printf("%s\n", title);
    underline(title);
    printf("%s\n", title);
    return 0;
}
```

::: hint
Does `underline` have to write anything into the text at all?
:::

::: hint
Walk through the text, and print a `=` for each letter. For that, `const char *text` is enough.
:::

::: solution
```c file=ex3.c
#include <stdio.h>

void underline(const char *text)
{
    while (*text != '\0') {
        printf("=");
        text++;
    }
    printf("\n");
}

int main(void)
{
    const char *title = "Report";

    printf("%s\n", title);
    underline(title);
    printf("%s\n", title);
    return 0;
}
```

```output for=ex3.c
Report
======
Report
```

The `const` in the parameter was right from the beginning. It only said something that the function did not keep.
:::
:::

::: exercise 4 From an empty file
Write a program `ex4.c` with two functions:

- `const int *find_largest(const int *list, size_t count)` hands back the *address* of the largest element, or `NULL` for an empty list.
- `void swap(int *x, int *y)`, as you know it.

`main` has the numbers 4, 8, 15, 16, 2 in a normal array. It looks for the largest one, prints its value and its index (`largest: 16 at index 3`), and exchanges it with the last element. Then it prints the array: `4 8 15 2 16`.

The result of `find_largest` is a `const int *`, and `swap` needs an `int *`. How do you solve this without a cast that removes the `const`?

::: hint
From the address, you get an index by subtraction. (For that, it does not matter that only one of the two pointers has a `const`.) What can you do with an index in your own array?
:::

::: hint
`size_t where = (size_t)(largest - list);`, and then `&list[where]` is a normal `int *`, because `list` belongs to you and is not `const`.
:::

::: solution
```c file=ex4.c
#include <assert.h>
#include <stdio.h>

const int *find_largest(const int *list, size_t count)
{
    const int *best = list;

    if (count == 0) {
        return NULL;
    }
    for (const int *p = list + 1; p < list + count; p++) {
        if (*p > *best) {
            best = p;
        }
    }
    return best;
}

void swap(int *x, int *y)
{
    int temp = *x;

    *x = *y;
    *y = temp;
}

int main(void)
{
    int list[] = {4, 8, 15, 16, 2};
    size_t count = sizeof list / sizeof list[0];
    const int *largest = find_largest(list, count);

    assert(find_largest(list, 0) == NULL);
    assert(largest != NULL);

    size_t where = (size_t)(largest - list);

    printf("largest: %d at index %zu\n", *largest, where);
    swap(&list[where], &list[count - 1]);
    for (size_t i = 0; i < count; i++) {
        printf("%d ", list[i]);
    }
    printf("\n");
    return 0;
}
```

```output for=ex4.c
largest: 16 at index 3
4 8 15 2 16
```

The cast to `size_t` is a conversion of a number. It has nothing to do with `const`.
:::
:::

::: challenge 5 The longest word
Write a function that finds the longest word in a text, without copying and without changing anything. It has two results: where the word begins, and how long it is. So:

`const char *longest_word(const char *text, size_t *length)`

Words are separated by spaces. If several are equally long, the first one counts. If there is no word, it hands back `NULL`, and `*length` becomes 0. Test it with `assert`, and then print for the text `"to be or not to be that is the question"`:

```
question (8)
```

`length` has no `const`, and `text` has one. Say aloud why.

::: hint
In [Pointer arithmetic](06-03-pointer-arithmetic.md), you have counted words with three loops. Here, you also need to remember where the word began, and how far it went.
:::

::: hint
For printing, you need `%.*s` from [the last chapter](06-04-arrays-versus-pointers.md), with the length as an `int`.
:::

::: solution
```c file=ex5.c
#include <assert.h>
#include <stdio.h>

const char *longest_word(const char *text, size_t *length)
{
    const char *best = NULL;

    *length = 0;
    while (*text != '\0') {
        while (*text == ' ') {
            text++;
        }

        const char *start = text;

        while (*text != ' ' && *text != '\0') {
            text++;
        }
        if ((size_t)(text - start) > *length) {
            best = start;
            *length = (size_t)(text - start);
        }
    }
    return best;
}

int main(void)
{
    const char *line = "to be or not to be that is the question";
    size_t length = 99;
    const char *word = longest_word("   ", &length);

    assert(word == NULL && length == 0);

    word = longest_word("ab cd", &length);
    assert(word != NULL && word[0] == 'a' && length == 2);

    word = longest_word(line, &length);
    if (word != NULL) {
        printf("%.*s (%zu)\n", (int)length, word, length);
    }
    return 0;
}
```

```output for=ex5.c
question (8)
```

`text` is only read. `length` is an out parameter, and the function writes to it.
:::
:::

## Quiz [Core]

```quiz
Q: What does `int *const p = &n;` protect?
- [ ] The value of `n` :: It can be changed with `*p = 5`.
- [x] The address in `p` :: Yes. `p` always points to `n`, and `*p` may be written.
- [ ] Both :: For that, there would have to be a `const` on both sides of the star.
why: The `const` stands directly at the name, so it belongs to the pointer.

Q: A function only reads a list. Why should the parameter be a `const int *`?
- [ ] Because the program becomes much faster :: Mostly, it makes no difference to the speed.
- [ ] Because otherwise the list is copied :: A list is never copied when you hand it over.
- [x] Because the caller then sees that nothing is changed, and can also hand over constant tables :: Yes. And if you write by accident, the compiler tells you.
why: `const` is information for people, checked by the compiler.

Q: GCC says "initialization discards 'const' qualifier". What is usually the right answer?
- [ ] A cast :: It silences the warning, and the danger stays.
- [x] Write `const` in front of the new pointer as well :: Yes, if nothing is to be changed through it.
- [ ] Switch off the warning :: Then you will not notice the next one, which may be serious.
why: The promise has to be passed on.

Q: `const int *p = &n;` Can the value of `*p` change?
- [ ] No, `const` means constant :: The variable `n` has made no such promise.
- [ ] Only with a cast :: No cast is needed for `n = 7`.
- [x] Yes, for example by `n = 7;` :: Yes. Only the way through `p` is blocked.
why: `const int *` is a read-only view of something that others may change.
```

## Summary [Core]

::: summary
- In front of the star, `const` protects the target. Behind the star, it protects the pointer.
- Read declarations from right to left, beginning at the name.
- Every pointer parameter through which nothing is written gets a `const`.
- An `int *` may be stored in a `const int *` at any time. Removing a `const` with a cast is dangerous.
- `const int *p` is a read-only view. The variable behind it can still change.

| To do this | Write this |
|---|---|
| only read a list | `const int *list` |
| fill a list | `int *list` |
| a pointer that never moves | `int *const p = &n;` |
| hand back a fixed text | `const char *name(void)` |
| let GCC find casts that remove a `const` | `-Wcast-qual` |
:::

You have now seen one star in a hundred different places. What about two? `char **argv` stands in the first line of countless programs, and it frightens many people. The next chapter shows that it is only a slip of paper on which the number of another slip is written.
