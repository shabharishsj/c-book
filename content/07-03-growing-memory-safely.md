# Growing memory safely

This function makes a list larger if there is no more room. It is short, it compiles without a warning, and you will find it in this or a similar form in countless programs:

```c
list = realloc(list, new_size);
if (list == NULL) {
    return false;
}
```

`realloc` changes the size of a piece of memory. The result is checked. So everything has been done right?

No. There is a mistake in the first line, and it shows only on the day on which the memory runs out: then the program loses *all the data that it already had*. In this chapter, you see why. And you build a list that grows by itself, without this mistake. Later in the chapter, you meet a second one, which is even better hidden: a size that is so large that it becomes small.

::: goals
- Make memory larger with `realloc`, and keep the old data if it fails
- Write a list that grows when it is needed
- Recognise when the calculation of a size overflows, and prevent it
- Explain why one doubles, and does not add one
:::

## realloc: a new size [Core]

`realloc(old, new_size)` gets two things: the address of a piece that you already have (from `malloc`, `calloc` or an earlier `realloc`), and the new size in bytes. It hands back the address of a piece with the new size. The old content is kept. (If the new size is smaller, only as much of it as still fits.)

What happens inside? There are three cases:

1. **There is room behind it.** The piece simply becomes longer. The address stays the same.
2. **There is no room behind it.** A new piece is found somewhere else, everything is copied there, and the old one is given back. The address is a *different* one.
3. **There is not enough memory.** The result is `NULL`. And now comes the important part: **the old piece stays as it is.** It is still yours, with all its data.

Now look at the line from the beginning again: `list = realloc(list, new_size);`. In case 3, `NULL` is written into `list`. The old piece still exists, but its address was *only* in `list`. It has been overwritten:

```memory-diagram title="realloc fails, and list = realloc(list, ...) loses the data"
# Before the call: list leads to the data
[main]
list | 1000 | 5000 -> heap.a
[heap]
a | 5000 | 10
b | 5004 | 20
# After it: the data are still there, but no pointer leads to them
[main]
list | 1000 | NULL
[heap]
a | 5000 | 10
b | 5004 | 20
```

The data are lost, and nobody can ever give the memory back.

So the right way uses a second variable:

```c file=grow-once.c
#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    int *list = malloc(2 * sizeof *list);

    if (list == NULL) {
        return 1;
    }
    list[0] = 10;
    list[1] = 20;

    int *larger = realloc(list, 4 * sizeof *larger);

    if (larger == NULL) {
        printf("No room for more, but %d and %d are safe.\n", list[0], list[1]);
        free(list);
        return 1;
    }
    list = larger;
    list[2] = 30;
    list[3] = 40;

    for (int i = 0; i < 4; i++) {
        printf("%d ", list[i]);
    }
    printf("\n");
    free(list);
    return 0;
}
```

```output for=grow-once.c
10 20 30 40
```

Learn these three steps like a sentence: **into a new variable, check, only then take it over.**

```flow alt="Call realloc and store the result in a new variable. Is it NULL? Then the old piece is still valid: report the error, and go on with the old one or free it. If not, take over the new address. The old one must not be used any more."
`larger = realloc(list, size);` -> Is `larger` equal to `NULL`? -no-> `list = larger;` From now on, only the new address is valid [good]
Is `larger` equal to `NULL`? -yes-> Nothing has changed: `list` still has all its data. Report the error [bad]
```

After success, use only the address that `realloc` has handed back. The old one is no longer valid. In case 1, both are the same number, but you cannot rely on that. And all other pointers that point somewhere into the old piece, for example to `list[1]`, are dangling as well. So if you want to remember an element of a growing list, remember its index, and not its address.

Two special cases: `realloc(NULL, size)` is the same as `malloc(size)`. This is practical, because one can begin with an empty list. And `realloc(p, 0)` is a trap. In C17, each library may decide for itself what it does, and since C23, the behaviour is undefined. If you want to give memory back, use `free`.

::: mental-model Moving to a larger flat
You need one more room. If you are lucky, the flat next door is free, and somebody breaks through the wall: the address stays the same. If not, you get a flat somewhere else, and a removal firm carries everything there: the address is new, and whoever still has the old one stands in front of a stranger's door. And if there is no larger flat in the whole town, you stay where you are.

**Where this breaks down:** nobody would forget where the old flat is while they are still looking for a new one. The line `list = realloc(list, ...)` does exactly this: it writes the answer over the only note with the old address.
:::

## A list that grows [Core]

Three numbers belong together:

- `list`: where the elements are
- `count`: how many are in it
- `capacity`: how many would have room

If `count == capacity`, there must be more room *before* the next one goes in. A function for this has to change all three variables of its caller. So it gets three addresses. For `list`, which is a pointer itself, these are [two stars](06-06-pointers-to-pointers.md):

```c file=append.c
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

/* Puts value at the end of the list. Hands back false if there is no memory.
   In that case, nothing has changed. */
bool append(int **list, size_t *count, size_t *capacity, int value)
{
    if (*count == *capacity) {
        size_t new_capacity = *capacity == 0 ? 4 : *capacity * 2;

        if (new_capacity > SIZE_MAX / sizeof **list) {
            return false;
        }

        int *larger = realloc(*list, new_capacity * sizeof *larger);

        if (larger == NULL) {
            return false;
        }
        *list = larger;
        *capacity = new_capacity;
    }
    (*list)[*count] = value;
    *count += 1;
    return true;
}

int main(void)
{
    int *list = NULL;
    size_t count = 0;
    size_t capacity = 0;

    for (int i = 1; i <= 10; i++) {
        if (!append(&list, &count, &capacity, i * i)) {
            free(list);
            return 1;
        }
        printf("%zu of %zu\n", count, capacity);
    }
    printf("the last one is %d\n", list[count - 1]);
    free(list);
    return 0;
}
```

```output for=append.c
1 of 4
2 of 4
3 of 4
4 of 4
5 of 8
6 of 8
7 of 8
8 of 8
9 of 16
10 of 16
the last one is 100
```

The list begins empty, with `NULL`. The first call creates it. The caller does not have to think about anything except the check and the `free` at the end.

(`(*list)[*count]` needs the round brackets: first follow the star to the list of the caller, and then take the element. And `sizeof **list` is allowed although `*list` is `NULL` at the beginning, because `sizeof` only looks at the type, and does not follow anything.)

(Three variables that always belong together are a nuisance. In [Part 8](08-01-structs.md), you learn how to put them into one, and the call becomes `append(&numbers, 5)`.)

### Why double?

It would also be possible to ask for exactly one more place each time. Let us count how many elements have to be *copied*, if the piece has to move each time:

| Elements | one more each time | doubled each time (4, 8, 16, ...) |
|---|---|---|
| 10 | 45 | 12 |
| 1,000 | 499,500 | 1,020 |
| 1,000,000 | 499,999,500,000 | 1,048,572 |

With doubling, about one copy per element remains, no matter how long the list becomes. "One more" is like carrying all your belongings to a new flat every time you buy a book. The price of doubling: up to half of the memory is unused.

```quiz
Q: Why does `append` get `int **list`, and not `int *list`?
- [ ] Because it is a list with two dimensions :: There is only one dimension.
- [ ] Because `realloc` demands two stars :: `realloc` gets a simple address.
- [x] Because `realloc` can give a new address, and the caller's pointer must then be changed :: Yes. To change a pointer of the caller, the function needs its address.
why: Without the second star, the caller would go on using the old address, which is dead.
```

## When the size overflows [Core]

In `append`, there is an `if` that does not look necessary: `new_capacity > SIZE_MAX / sizeof **list`. What is it good for?

`malloc` and `realloc` get a number of *bytes*. It is the result of a multiplication, and for `size_t`, as for all [unsigned types](04-07-how-integers-are-stored.md), this can wrap around. Then a small number comes out:

```c file=overflow.c
#include <stdint.h>
#include <stdio.h>

int main(void)
{
    size_t count = SIZE_MAX / 4 + 2;
    size_t bytes = count * sizeof(int);

    printf("%zu elements\n", count);
    printf("%zu bytes\n", bytes);
    return 0;
}
```

```output for=overflow.c
4611686018427387905 elements
4 bytes
```

The real product is 4 larger than the number at which a `size_t` starts again at 0, so only the 4 remains. Now imagine a program that goes on with `malloc(bytes)`. It gets its 4 bytes, and the check for `NULL` says that all is well. Then it writes its many elements, and already the second one lies beyond the end.

With numbers from your own program, this hardly ever happens. But if the number comes *from outside*, from a file or a network, somebody can choose it on purpose. So:

**If a size is calculated from a number that comes from outside, check before the multiplication: `if (count > SIZE_MAX / size) { return false; }`.**

`SIZE_MAX / size` is the largest number of elements whose bytes still fit into a `size_t`. A division can never overflow, so this check itself is safe. (An example with small numbers: if the largest number were 100 and an element had 4 bytes, then at most 100 / 4 = 25 elements would be possible.)

Two functions of the library do this check for you:

| Call | Checks the overflow | In standard C |
|---|---|---|
| `malloc(count * size)` | no | yes |
| `calloc(count, size)` | yes | yes |
| `reallocarray(p, count, size)` | yes | no, but Linux and some other systems have it |

That is why `calloc` has two parameters. `reallocarray` is `realloc` with the same protection. It does not belong to standard C, so you must compile with `-std=gnu17` in place of `-std=c17`:

```c file=reallocarray.c std=gnu17
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    volatile size_t from_outside = SIZE_MAX / 4 + 2;
    int *list = reallocarray(NULL, from_outside, sizeof *list);

    if (list == NULL) {
        printf("refused\n");
        return 0;
    }
    printf("accepted?! %p\n", (void *)list);
    free(list);
    return 0;
}
```

```output for=reallocarray.c
refused
```

(Here, the number is written directly into the program, so the compiler would warn already when compiling. The word `volatile` prevents that: it tells the compiler to treat the variable as if it could change from outside. In a real program, the number *does* come from outside, and you do not need the word.)

Better still is a *sensible upper limit*. A list of names for a club never has ten billion entries. If a file claims that, it is broken, and you can refuse it before you ask for anything at all.

::: in-firmware Growing? Better plan
In a device with little memory, growing by doubling is dangerous: for a moment, the old *and* the new piece exist at the same time. For a list of 8 KB, you need 24 KB during the move: 8 for the old piece and 16 for the new one. And the many pieces of different sizes leave gaps in the heap that are too small for the next piece. So one asks: what is the largest number that can ever occur? Then one takes a fixed array of this size, and decides what happens if it is full. The answer "it grows" is replaced by the answer "it was planned".
:::

## Mistakes everyone makes [Core]

::: mistake Using the old address
```c file=old-address.c broken
#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    int *list = malloc(4 * sizeof *list);

    if (list == NULL) {
        return 1;
    }
    list[0] = 42;

    int *first = &list[0];
    int *larger = realloc(list, 100000 * sizeof *larger);

    if (larger == NULL) {
        free(list);
        return 1;
    }
    printf("%s\n", *first == 42 ? "still 42" : "something else");
    free(larger);
    return 0;
}
```

```output for=old-address.c tool=compiler
old-address.c: In function ‘main’:
old-address.c:20:20: warning: pointer ‘first’ may be used after ‘realloc’ [-Wuse-after-free]
   20 |     printf("%s\n", *first == 42 ? "still 42" : "something else");
      |                    ^~~~~~
old-address.c:14:19: note: call to ‘realloc’ here
   14 |     int *larger = realloc(list, 100000 * sizeof *larger);
      |                   ^~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
```

```output for=old-address.c tool=sanitizer match="heap-use-after-free" lines=2-3
[...]
==149579==ERROR: AddressSanitizer: heap-use-after-free on address 0x7241393e0010 at pc 0x5fffd0ffa3f6 bp 0x7ffce67fb900 sp 0x7ffce67fb8f0
READ of size 4 at 0x7241393e0010 thread T0
[...]
```

**What you see:** without the tools, perhaps "still 42", and perhaps not.

**Why:** the list has moved. `first` points to the old place.

**Fixed:** remember the *index*: `size_t first = 0;`, and then `larger[first]`.

**How to avoid it:** after each call that can make a list grow, all addresses into the list are invalid. This also applies to `append`.
:::

::: mistake Forgetting the new part
```c file=new-part.c broken
#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    int *counters = calloc(2, sizeof *counters);

    if (counters == NULL) {
        return 1;
    }

    int *larger = realloc(counters, 4 * sizeof *larger);

    if (larger == NULL) {
        free(counters);
        return 1;
    }
    larger[3]++;
    printf("%s\n", larger[3] == 1 ? "one" : "not one");
    free(larger);
    return 0;
}
```

```output for=new-part.c tool=valgrind match="Conditional jump or move depends on uninitialised value" lines=6-7
[...]
==149558== Conditional jump or move depends on uninitialised value(s)
==149558==    at 0x4001221: main (new-part.c:19)
[...]
```

**What you see:** mostly "one". But Valgrind complains.

**Why:** `realloc` keeps the old content. The *new* part contains anything at all, also if the old piece came from `calloc`.

**Fixed:** directly after the check, set the new part to zero yourself: `memset(larger + 2, 0, 2 * sizeof *larger);` (with `#include <string.h>`).

**How to avoid it:** think of `realloc` as "`malloc` and copy". What comes from `malloc` has no value.
:::

Some shorter ones:

- **`list = realloc(list, ...)`.** The famous one. Always use a second variable.
- **Making the capacity larger before the call.** If `realloc` fails, `capacity` promises places that do not exist.
- **`realloc` with an address in the middle.** As with `free`, only the beginning is allowed.
- **Never making it smaller.** After a peak, a list may keep a gigantic piece. Usually, that does no harm. If it does, `realloc` can also shrink.

::: wondering
**Can shrinking fail?** In theory, yes. So the rule with the second variable holds here, too. If it fails, simply keep the old piece.

**Why begin with 4 and not with 1?** Because the first steps 1, 2, 4 would need three calls for nearly nothing. Some take 8 or 16.

**Must it be exactly twice as much?** No. Factors between 1.5 and 2 are common. It is only important that one *multiplies* and does not add.
:::

::: tip Test the failure
The path "no memory" is hardly ever run, and so it is nearly always wrong. Write a function `void *test_realloc(void *old, size_t size)` that normally calls `realloc`, but hands back `NULL` at the n-th call. Then run your program many times: first, the first call fails, then the second one, and so on. Each time, look with Valgrind whether everything is given back. In challenge 5, you do this.
:::

::: bug-story A billion answers
OpenSSH is the program with which administrators all over the world log in to their servers. It was written by people who take security very seriously. In June 2002, a hole was found in it.

1. During the login, the server asked a question. The other side sent the *number* of its answers first, and then the answers.
2. Each answer was a text, and the server kept a list with the addresses of these texts. So for the list, it asked for memory: number of answers times size of an address.
3. On most computers of that time, a size had 32 bits, and an address had 4 bytes. So the largest size was 4,294,967,295. Suppose that somebody sent the number 1,073,741,825. The product is 4,294,967,300, which does not fit. It wraps around, and 4 remains.
4. So the server got a piece of memory with room for one single address.
5. Then it wrote one address after the other into it, far beyond the end, over other data of the server. With carefully chosen answers, a stranger could make the server run code of theirs, *before* having logged in.

The new version refused more than 100 answers. One line with a sensible upper limit would have prevented the hole from the beginning.
:::

## Reading a line of any length [Deeper]

With this, you can write what was missing in [Safe input](06-13-safe-input.md): a function that reads a line, however long it is.

```c file=any-line.c input="A line that is certainly longer than sixteen characters\nshort\n"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Reads a line of any length, without its new line. The caller must free it.
   NULL at the end of the input, or if there is no memory. */
char *read_long_line(void)
{
    size_t capacity = 16;
    size_t used = 0;
    char *line = malloc(capacity);

    if (line == NULL) {
        return NULL;
    }
    while (fgets(line + used, (int)(capacity - used), stdin) != NULL) {
        used += strlen(line + used);
        if (used > 0 && line[used - 1] == '\n') {
            line[used - 1] = '\0';
            return line;
        }

        char *larger = capacity > 100000000 ? NULL : realloc(line, capacity * 2);

        if (larger == NULL) {
            free(line);
            return NULL;
        }
        line = larger;
        capacity *= 2;
    }
    if (used > 0) {
        return line;    /* the last line had no new line */
    }
    free(line);
    return NULL;
}

int main(void)
{
    char *line = read_long_line();

    while (line != NULL) {
        printf("%zu characters\n", strlen(line));
        free(line);
        line = read_long_line();
    }
    return 0;
}
```

```output for=any-line.c
A line that is certainly longer than sixteen characters
55 characters
short
5 characters
```

Look at the limit: above 100 million, the memory is not made larger any more, and the function hands back `NULL`, as in the case without memory. Without it, a stranger could send a line that never ends, until your computer has no more memory. "Any length" always needs a "but at most".

## Details [Expert]

- With `realloc(p, 0)`, there were three different behaviours in the C libraries: free and hand back `NULL`, free and hand back a small piece, or do nothing. In C17, it is therefore marked as something that may disappear, and in C23 as undefined behaviour.
- `reallocarray` comes from OpenBSD, where people replaced hundreds of multiplications in `malloc` calls with it. It is in glibc since version 2.26.
- C23 has the header `stdckdint.h` with `ckd_mul(&result, a, b)`. It multiplies and says whether it overflowed. GCC has had `__builtin_mul_overflow` for a long time.
- For very large pieces, glibc uses `mremap` on Linux. Then nothing is copied. The system only changes the map of the memory, and moving a gigabyte takes hardly any time.
- The factor 1.5 has an advantage: the pieces that were given back often lie next to each other in the heap and are joined to one larger piece. After some steps, this piece is large enough for the next request, so the memory is used again. With factor 2, that never happens, because the new piece is always larger than all the previous ones together.
- With "doubling", *one* call can be slow, although the average is fast. One says that the *amortised* cost is constant: spread over all calls, each one costs about the same, however long the list is. For programs that have to react within a fixed time, it is the slowest call that counts.

## Exercises [Core]

Save your answers in `my-work/07-03/`, and check them from there with
`python3 ../../tools/try.py 07-03 1`.

::: exercise 1 Predict, then change
This program does not ask for any memory. It only calculates when `append` would call `realloc`. How does the capacity develop? What is printed?

```c file=ex1-start.c
#include <stdio.h>

int main(void)
{
    size_t capacity = 0;
    int moves = 0;

    for (size_t count = 0; count < 20; count++) {
        if (count == capacity) {
            capacity = capacity == 0 ? 4 : capacity * 2;
            moves++;
        }
    }
    printf("capacity %zu, %d calls of realloc\n", capacity, moves);
    return 0;
}
```

```output for=ex1-start.c predict
capacity 32, 4 calls of realloc
```

Save it as `ex1.c`, and change the calculation of the capacity, so that it grows by 5 each time in place of doubling. How many calls are there now? (Do not be surprised by the answer. 20 elements are too few to see a difference.) And how many would there be for 1000 elements?

::: hint
Write down for which values of `count` the condition is true.
:::

::: hint
`capacity += 5;` is enough, also for the start.
:::

::: solution
```c file=ex1.c
#include <stdio.h>

int main(void)
{
    size_t capacity = 0;
    int moves = 0;

    for (size_t count = 0; count < 20; count++) {
        if (count == capacity) {
            capacity += 5;
            moves++;
        }
    }
    printf("capacity %zu, %d calls of realloc\n", capacity, moves);
    return 0;
}
```

```output for=ex1.c
capacity 20, 4 calls of realloc
```

For 20 elements, there is hardly any difference. For 1000, it would be 200 calls in place of 9.
:::
:::

::: exercise 2 Complete the growing text
`add_text` should append a text to another one, which lies on the heap and becomes larger when necessary. `*text` may be `NULL` at the beginning. If there is no memory, the function hands back `false`, and the old text stays valid. Save the program as `ex2.c`, and complete the function. It should print `[growing memory]`.

```c file=ex2-starter.c starter
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

bool add_text(char **text, const char *more)
{
    return false;
}

int main(void)
{
    char *line = NULL;
    const char *parts[] = {"grow", "", "ing ", "memory"};
    bool ok = true;

    for (int i = 0; i < 4 && ok; i++) {
        ok = add_text(&line, parts[i]);
    }
    if (ok) {
        printf("[%s]\n", line);
    }
    free(line);
    return 0;
}
```

::: hint
How long is the old text? Watch out for `NULL`: `strlen(NULL)` is not allowed.
:::

::: hint
The new size for `realloc` is the length of the old text, plus the length of the additional one, plus 1 for the end mark. Then copy the new text, including its end mark, to the place of the old end.
:::

::: solution
```c file=ex2.c
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

bool add_text(char **text, const char *more)
{
    size_t old_length = *text == NULL ? 0 : strlen(*text);
    size_t more_length = strlen(more);
    char *larger = realloc(*text, old_length + more_length + 1);

    if (larger == NULL) {
        return false;
    }
    memcpy(larger + old_length, more, more_length + 1);
    *text = larger;
    return true;
}

int main(void)
{
    char *line = NULL;
    const char *parts[] = {"grow", "", "ing ", "memory"};
    bool ok = true;

    for (int i = 0; i < 4 && ok; i++) {
        ok = add_text(&line, parts[i]);
    }
    if (ok) {
        printf("[%s]\n", line);
    }
    free(line);
    return 0;
}
```

```output for=ex2.c
[growing memory]
```

For many small parts, one would remember a capacity here as well, and the length, too. Otherwise, one counts the whole text again and again.
:::
:::

::: exercise 3 Repair the reading
The program reads any number of whole numbers until the end of the input, and prints how many there were and the largest one. For the input `3 1 4 1 5 9 2 6`, it should print `8 numbers, the largest is 9`. It has four mistakes. Save it as `ex3.c`.

```c file=ex3-starter.c starter input="3 1 4 1 5 9 2 6\n"
#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    size_t count = 0;
    size_t capacity = 2;
    int *numbers = malloc(capacity);
    int *largest = numbers;
    int value = 0;

    if (numbers == NULL) {
        return 1;
    }
    while (scanf("%d", &value) == 1) {
        if (count > capacity) {
            capacity *= 2;
            numbers = realloc(numbers, capacity * sizeof *numbers);
        }
        numbers[count] = value;
        if (value > *largest) {
            largest = &numbers[count];
        }
        count++;
    }
    if (count > 0) {
        printf("%zu numbers, the largest is %d\n", count, *largest);
    }
    free(numbers);
    return 0;
}
```

::: hint
Look at the first `malloc`: how many bytes? And for which value of `count` is the array full?
:::

::: hint
`largest` is an address into a list that moves. What could you remember in its place? And what happens to `numbers` if `realloc` fails?
:::

::: solution
```c file=ex3.c input="3 1 4 1 5 9 2 6\n"
#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    size_t count = 0;
    size_t capacity = 2;
    int *numbers = malloc(capacity * sizeof *numbers);
    size_t largest = 0;
    int value = 0;

    if (numbers == NULL) {
        return 1;
    }
    while (scanf("%d", &value) == 1) {
        if (count == capacity) {
            int *larger = realloc(numbers, 2 * capacity * sizeof *larger);

            if (larger == NULL) {
                free(numbers);
                return 1;
            }
            numbers = larger;
            capacity *= 2;
        }
        numbers[count] = value;
        if (value > numbers[largest]) {
            largest = count;
        }
        count++;
    }
    if (count > 0) {
        printf("%zu numbers, the largest is %d\n", count, numbers[largest]);
    }
    free(numbers);
    return 0;
}
```

```output for=ex3.c
3 1 4 1 5 9 2 6
8 numbers, the largest is 9
```

```output for=ex3.c input="-5 -2 -9\n"
-5 -2 -9
3 numbers, the largest is -2
```

The four: bytes in place of elements, `>` in place of `==`, the address into the moving list, and the unchecked `realloc`.
:::
:::

::: exercise 4 From an empty file
Write a program `ex4.c` that reads any number of words (at most 30 letters each) and prints them in *reverse* order in one line, separated by spaces. The number of words is not known in advance, and your program sets no limit for it.

`one two three` becomes `three two one`.

Write a function `bool append_word(char ***words, size_t *count, size_t *capacity, const char *word)`. It stores a copy of the word. If something fails, the function hands back `false`. The words stored so far must then still be there, and nothing must be lost. In this case, `main` gives everything back and returns 1. (Read the words with `scanf("%30s", buffer)`.)

::: hint
Three stars! `words` is a list of texts, so a `char **`. To change it in the function, you need its address.
:::

::: hint
Two things can fail: making the list larger, and copying the word. Do both *before* you count.
:::

::: solution
```c file=ex4.c input="one two three\n"
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

bool append_word(char ***words, size_t *count, size_t *capacity, const char *word)
{
    if (*count == *capacity) {
        size_t new_capacity = *capacity == 0 ? 4 : *capacity * 2;

        if (new_capacity > SIZE_MAX / sizeof **words) {
            return false;
        }

        char **larger = realloc(*words, new_capacity * sizeof *larger);

        if (larger == NULL) {
            return false;
        }
        *words = larger;
        *capacity = new_capacity;
    }

    size_t size = strlen(word) + 1;
    char *copy = malloc(size);

    if (copy == NULL) {
        return false;
    }
    memcpy(copy, word, size);
    (*words)[*count] = copy;
    *count += 1;
    return true;
}

int main(void)
{
    char **words = NULL;
    size_t count = 0;
    size_t capacity = 0;
    char buffer[31] = "";
    bool ok = true;

    while (ok && scanf("%30s", buffer) == 1) {
        ok = append_word(&words, &count, &capacity, buffer);
    }
    for (size_t i = count; i > 0; i--) {
        if (ok) {
            printf("%s%s", words[i - 1], i > 1 ? " " : "\n");
        }
        free(words[i - 1]);
    }
    free(words);
    return ok ? 0 : 1;
}
```

```output for=ex4.c
one two three
three two one
```

```output for=ex4.c input="a b c d e f g h i j\n"
a b c d e f g h i j
j i h g f e d c b a
```
:::
:::

::: challenge 5 Failing on purpose
How do you test what happens if there is no memory? You write a `realloc` that fails when you want it to.

1. Write `void *test_realloc(void *old, size_t size)`. At the top of the file, there are two `static int` variables: `calls` counts the calls of this function, and `fail_at` says which call should fail. If the number of the call is equal to `fail_at`, the function hands back `NULL`. Otherwise, it calls `realloc`.
2. Use the function `append` from this chapter, but let it call `test_realloc`.
3. Write a function `bool scenario(void)`, which tries to append the numbers 0 to 19. If `append` fails, it checks with `assert` that all the numbers *stored so far* are still there, gives everything back, and hands back `false`. If all 20 numbers could be appended, it checks them in the same way, gives everything back, and hands back `true`.
4. `main` first sets `fail_at = 0` (no call has the number 0, so none fails), runs the scenario, and remembers the value of `calls`. Then it runs the scenario again for each `fail_at` from 1 to this number. Each time, it must hand back `false`, and that counts as one failure survived.

At the end, the program prints how many failures were survived. Run it with Valgrind as well, and check that nothing is left over.

```
4 failures survived
```

::: hint
For 20 elements, the capacities are 4, 8, 16 and 32. So there are four calls that can fail.
:::

::: hint
Before each run, set the counter back to 0. After a failure, `count` elements must still be right: `list[i] == i` for all `i < count`.
:::

::: solution
```c file=ex5.c
#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

static int calls = 0;
static int fail_at = 0;

static void *test_realloc(void *old, size_t size)
{
    calls++;
    return calls == fail_at ? NULL : realloc(old, size);
}

static bool append(int **list, size_t *count, size_t *capacity, int value)
{
    if (*count == *capacity) {
        size_t new_capacity = *capacity == 0 ? 4 : *capacity * 2;

        if (new_capacity > SIZE_MAX / sizeof **list) {
            return false;
        }

        int *larger = test_realloc(*list, new_capacity * sizeof *larger);

        if (larger == NULL) {
            return false;
        }
        *list = larger;
        *capacity = new_capacity;
    }
    (*list)[*count] = value;
    *count += 1;
    return true;
}

static bool scenario(void)
{
    int *list = NULL;
    size_t count = 0;
    size_t capacity = 0;
    bool ok = true;

    calls = 0;
    for (int i = 0; i < 20 && ok; i++) {
        ok = append(&list, &count, &capacity, i);
    }
    assert(count <= capacity);
    for (size_t i = 0; i < count; i++) {
        assert(list[i] == (int)i);
    }
    free(list);
    return ok;
}

int main(void)
{
    int survived = 0;

    fail_at = 0;
    bool ok = scenario();
    int all_calls = calls;

    assert(ok);
    for (int n = 1; n <= all_calls; n++) {
        fail_at = n;
        ok = scenario();
        assert(!ok);
        survived++;
    }
    printf("%d failures survived\n", survived);
    return 0;
}
```

```output for=ex5.c
4 failures survived
```

SQLite, one of the most widely used databases in the world, is tested in this way: its tests let every single request for memory fail once.
:::
:::

## Quiz [Core]

```quiz
Q: What is wrong with `p = realloc(p, 200);`?
- [ ] The size must be larger than before :: `realloc` can also make something smaller.
- [ ] `realloc` hands back no address :: It does, and it is often a new one.
- [x] If it fails, the only address of the old piece is overwritten with `NULL` :: Yes. The data are lost, and the memory can no longer be given back.
why: Into a new variable, check, only then take it over.

Q: `realloc` was successful. What about a pointer that pointed into the middle of the old piece?
- [x] It must not be used any more :: Yes, not even if the piece has not moved by accident.
- [ ] It is adjusted by itself :: Nobody knows about it.
- [ ] It stays valid, as long as the piece has become larger :: The piece may have moved.
why: Remember indexes, not addresses.

Q: Why does a list double its capacity in place of adding 1?
- [ ] Because `realloc` accepts only powers of two :: It accepts every size.
- [x] Because then, on average, each element is copied only about once :: Yes. With "plus 1", the work grows with the square of the length.
- [ ] Because it saves memory :: It even needs more, up to twice as much.
why: A little more memory for much less copying.

Q: A file says: "4,611,686,018,427,387,905 elements of 4 bytes follow". What does `malloc(count * 4)` do on a 64-bit system?
- [ ] It fails, because it is too much :: It never learns the real number.
- [x] It hands back a piece of only 4 bytes, because the product wraps around :: Yes. That is the dangerous thing about it.
- [ ] The compiler reports an error :: The number is known only while the program is running.
why: Check before the multiplication, or use `calloc`.
```

## Summary [Core]

::: summary
- `realloc` makes a piece larger or smaller and keeps the content. The address can change.
- If it fails, the old piece stays valid. So store the result in a second variable first.
- A growing list has a pointer, a count and a capacity. If it is full, it is doubled.
- After growing, all addresses into the list are invalid. Remember indexes.
- For numbers from outside, check `count > SIZE_MAX / size` before the multiplication, and set a sensible upper limit.

| To do this | Write this |
|---|---|
| make it larger | `int *larger = realloc(p, n * sizeof *p);` |
| check, then take over | `if (larger == NULL) { ... } p = larger;` |
| start empty | `int *list = NULL;`, since `realloc(NULL, n)` is `malloc(n)` |
| next capacity | `capacity == 0 ? 4 : capacity * 2` |
| avoid the overflow | `if (count > SIZE_MAX / sizeof *p) { ... }` |
:::

You can now ask for memory, make it larger and give it back. In small programs, it is easy to keep track of it. In large ones, a piece wanders through ten functions, and at the end, nobody knows who has to call `free`. The next chapter is about this question, and about the tools that find out what you have forgotten.
