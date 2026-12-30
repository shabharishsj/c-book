# Dynamic memory

A program should print a list of numbers in reverse order. The user says how many there will be. Until now, you had to write `int numbers[100]` and hope. With 5 numbers, 95 places are wasted, and with 101, it does not work at all. Here is the solution:

```c file=reverse.c input="4\n10 20 30 40\n"
#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    size_t count = 0;

    printf("How many? ");
    if (scanf("%zu", &count) != 1 || count == 0 || count > 1000000) {
        return 1;
    }

    int *numbers = malloc(count * sizeof *numbers);

    if (numbers == NULL) {
        printf("Not enough memory.\n");
        return 1;
    }
    for (size_t i = 0; i < count; i++) {
        if (scanf("%d", &numbers[i]) != 1) {
            free(numbers);
            return 1;
        }
    }
    for (size_t i = count; i > 0; i--) {
        printf("%d ", numbers[i - 1]);
    }
    printf("\n");

    free(numbers);
    return 0;
}
```

```output for=reverse.c
How many? 4
10 20 30 40
40 30 20 10
```

(The limit of 1,000,000 is there so that nobody can ask for absurdly much by a typing mistake.) Two functions are new here. `malloc` asks for memory: "I need so many bytes." And `free` gives it back. That is nearly the whole vocabulary. The two calls are easy. What is difficult is to follow a few strict rules everywhere in between.

::: goals
- Ask for memory with `malloc` and `calloc`, and check whether it worked
- Give it back exactly once with `free`
- Say in which state a piece of memory is, and what you may do with it
- Choose the right size, also for texts
:::

## malloc: a piece from the heap [Core]

`malloc` ("memory allocation") comes from `stdlib.h`. It gets a number of **bytes** and hands back the address of a piece of memory of this size, on the [heap](07-01-how-memory-behaves.md). It does not know what you want to do with it, and so the address is a [`void *`](06-09-void-pointers.md).

This line has a form that you should learn by heart:

```c
int *numbers = malloc(count * sizeof *numbers);
```

Read it from right to left: the size of *one* element, multiplied by the number of elements. `sizeof *numbers` is "the size of that to which `numbers` points", so of an `int`. (`sizeof` does not follow the pointer. It only looks at the type.) The advantage over `sizeof(int)`: if you change the type to `double` one day, the size changes by itself.

From then on, you use `numbers` like an array: `numbers[i]`. There is no difference in the notation.

## It can fail [Core]

If there is not enough memory, `malloc` hands back `NULL`. So behind *every* `malloc` stands a check. (`SIZE_MAX` from `stdint.h` is the largest possible `size_t`.)

```c file=fail.c sanitize-off="the sanitizer stops at such a large request"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    size_t huge = SIZE_MAX / 4;
    int *p = malloc(huge);

    if (p == NULL) {
        printf("No memory for %zu bytes\n", huge);
        return 1;
    }
    printf("A remarkable computer: %p\n", (void *)p);
    free(p);
    return 0;
}
```

```output for=fail.c exit=1
No memory for 4611686018427387903 bytes
```

Whoever forgets the check follows a `NULL` pointer when it goes wrong. On a PC, this happens rarely, and that is exactly why it is forgotten. On a chip with 20 KB, it happens all the time.

What do you do if it fails? That depends on the program. A small tool prints a message and ends. A text editor refuses the action, but keeps the text of the user. A device must go on running in some way. What you must never do is to go on as if nothing had happened.

## What is in it? [Core]

The memory from `malloc` is **not cleared**. It contains whatever its last user left there. You must write to it before you read from it. If you want zeros, there is `calloc`:

```c file=calloc.c
#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    int *counters = calloc(5, sizeof *counters);

    if (counters == NULL) {
        return 1;
    }
    counters[2]++;
    for (int i = 0; i < 5; i++) {
        printf("%d ", counters[i]);
    }
    printf("\n");
    free(counters);
    return 0;
}
```

```output for=calloc.c
0 0 1 0 0
```

`calloc(number, size)` gets two arguments, the number of elements and the size of one of them. It sets all bytes to 0. And it has a second advantage. With `malloc(n * size)`, *you* multiply, and with a gigantic `n`, the result does not fit into a `size_t`. Then it starts again at 0, and you get far too little memory without noticing it. `calloc` multiplies itself, sees that the result does not fit, and hands back `NULL`. (More about it in [the next chapter](07-03-growing-memory-safely.md).)

| | `malloc(n * size)` | `calloc(n, size)` |
|---|---|---|
| content | anything | all bytes 0 |
| overflow of the multiplication | is not noticed | gives `NULL` |
| good for | memory that you fill at once anyway | counters, tables |

If you are not sure, take `calloc`.

## free: giving it back [Core]

`free(p)` gives the memory back, and the heap can use it for the next request. The rules are short:

1. **Each piece from `malloc` or `calloc` gets exactly one `free`.** Not zero, and not two.
2. **Only addresses that you got from there.** Not `p + 1`, not the address of a local variable.
3. **After `free`, the memory is gone.** Do not read, do not write.
4. `free(NULL)` is allowed and does nothing.

`free` changes nothing in the *variable* `p`. It still contains the old number, but this is now a dangling pointer. Many people therefore set it to `NULL` immediately:

```c
free(p);
p = NULL;
```

Then a second `free(p)` does no harm. And if somebody uses `*p` by mistake, the program crashes at once, in place of doing damage secretly.

::: mental-model The store room
`malloc` is the request at the counter: "I need a shelf, 40 centimetres wide." You get a slip with the number of a shelf. What is on it from the last customer, nobody has cleared away. `free` means: "I do not need number 17 any more."

Whoever loses the slip without giving the shelf back blocks it for ever. Whoever still puts something on it after giving it back spoils the things of the next customer.

**Where this breaks down:** in a real store room, somebody would check whether the shelf is yours. The heap believes everything you say. If you give back a number that you have never got, it notes it down, and everything gets mixed up.
:::

```quiz
Q: What does `p` contain directly after `free(p);`?
- [ ] `NULL` :: `free` gets a copy of the address, so it cannot change `p`.
- [x] The same address as before, but it must not be used any more :: Yes. That is why one often sets `p = NULL` in the next line.
- [ ] Something random :: The number stays the same. What lies behind it is no longer yours.
why: C copies every argument, as always.
```

## The states of a piece of memory [Core]

With this, each piece goes through a life with clear stations. Nearly all mistakes consist of doing something that is not allowed in the present state:

```flow alt="Memory is free. malloc makes it yours, but without a value. Writing gives it a value, and then it may be read. free gives it back, and it belongs to the heap again."
The memory belongs to the heap -> You call `malloc` -> It is yours, but it has no value yet: you may only write -> You write to it -> It is yours, with a value: you may read and write [good] -> You call `free` -> The memory belongs to the heap
```

| State | Read | Write | `free` |
|---|---|---|---|
| belongs to the heap | **no** | **no** | **no** |
| yours, without a value (after `malloc`) | **no** | yes | yes |
| yours, with a value (after `calloc`, or after writing) | yes | yes | yes |

The tools know these states, too. AddressSanitizer reports an access in the first one. For the second one, there is Valgrind, which you know from [Find your crash](05-01-find-your-crash.md). (Compile with `-g`, but *without* the sanitizers, and then type `valgrind ./prog`.) It allows that a value without a meaning is copied, and it reports it as soon as the program uses it for a decision or prints it. The report is called "Conditional jump depends on uninitialised value". Behind it stands the line. And under it, you see that GCC suspects the mistake already when compiling. It says "may be used", because it is not always certain:

```c file=no-value.c broken
#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    int *p = malloc(sizeof *p);

    if (p == NULL) {
        return 1;
    }
    printf("%s\n", *p == 12345 ? "what a coincidence" : "something else");
    free(p);
    return 0;
}
```

```output for=no-value.c tool=valgrind match="Conditional jump or move depends on uninitialised value" lines=6-7
[...]
==149274== Conditional jump or move depends on uninitialised value(s)
==149274==    at 0x40011BC: main (no-value.c:11)
[...]
```

```output for=no-value.c tool=compiler
no-value.c: In function ‘main’:
no-value.c:11:20: warning: ‘*p’ may be used uninitialized [-Wmaybe-uninitialized]
   11 |     printf("%s\n", *p == 12345 ? "what a coincidence" : "something else");
      |                    ^~
```

## Memory for a text [Core]

The most frequent case in practice: a copy of a text whose length nobody knows in advance. Do not forget the place for the end mark:

```c file=copy-text.c
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Hands back a copy of text in new memory, or NULL.
   The caller must give it back with free. */
char *copy_of(const char *text)
{
    size_t size = strlen(text) + 1;
    char *copy = malloc(size);

    if (copy != NULL) {
        memcpy(copy, text, size);
    }
    return copy;
}

int main(void)
{
    char *name = copy_of("Ada");

    if (name == NULL) {
        return 1;
    }
    name[0] = 'I';
    printf("%s\n", name);
    free(name);
    return 0;
}
```

```output for=copy-text.c
Ida
```

Here, for the first time, a function hands back the address of something that it has created itself. With a local array, that was forbidden. The heap makes it possible, because this memory does not end with the function.

But look at the comment. A new duty is connected with it: **the caller must call `free`.** This is not visible in the prototype `char *copy_of(const char *text)`. It has to be written down. (This function is called `strdup` in POSIX, and since C23 also in the standard.)

::: in-firmware Better not, or only at the start
Many devices do without `malloc` altogether. The reasons: with little memory, it fails sooner or later, and what does a pacemaker do then? How long a call takes cannot be said exactly. And after months of operation, the heap can be so full of holes that no large piece fits any more. So one often works with fixed arrays, or asks for everything once at the start and never gives it back. More about it in [How a heap works](07-06-how-a-heap-works.md).
:::

## Mistakes everyone makes [Core]

::: mistake Counting elements in place of bytes
```c file=few-bytes.c broken
#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    int *list = malloc(10);

    if (list == NULL) {
        return 1;
    }
    for (int i = 0; i < 10; i++) {
        list[i] = i;
    }
    printf("filled\n");
    free(list);
    return 0;
}
```

```output for=few-bytes.c tool=sanitizer match="heap-buffer-overflow" lines=2-3
[...]
==148666==ERROR: AddressSanitizer: heap-buffer-overflow on address 0x6c5dea1e0018 at pc 0x5768b20af360 bp 0x7ffe73559a60 sp 0x7ffe73559a50
WRITE of size 4 at 0x6c5dea1e0018 thread T0
[...]
```

**What you see:** perhaps nothing, perhaps a crash much later in a completely different place.

**Why:** 10 bytes are only two and a half `int`s. The rest is written into memory that does not belong to you. Often, the heap keeps its own notes there, for example how large each piece is, and then they are destroyed.

**Fixed:** `malloc(10 * sizeof *list)`

**How to avoid it:** never write a `malloc` without `sizeof *pointer` in it. (For texts, `strlen + 1` is enough, because a `char` has the size 1.)
:::

::: mistake Losing the address
```c file=lost.c broken
#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    int *list = malloc(3 * sizeof *list);

    if (list == NULL) {
        return 1;
    }
    for (int i = 0; i < 3; i++) {
        *list = i;
        list++;
    }
    printf("filled\n");
    free(list - 2);
    return 0;
}
```

```output for=lost.c tool=sanitizer match="attempting free on address which was not malloc" lines=2-3
[...]
=================================================================
==148668==ERROR: AddressSanitizer: attempting free on address which was not malloc()-ed: 0x70a40bde0014 in thread T0
[...]
```

**What you see:** without the sanitizer, "free(): invalid pointer" or something similar, and the program is stopped.

**Why:** `list` was moved three times, and nobody remembers the beginning any more. The author wanted to calculate it, and was wrong by one. (`free(list - 3)` would have worked. But whoever has to calculate here has already lost.)

**Fixed:** walk with a second pointer or with an index, and leave the original alone.

**How to avoid it:** a pointer that you need for `free` is never moved. Declare it as `int *const list`, and the compiler watches over it.
:::

::: mistake Forgetting free
```c file=leak.c broken
#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    int *list = malloc(5 * sizeof *list);

    if (list == NULL) {
        return 1;
    }
    list[0] = 1;
    printf("%d\n", list[0]);
    return 0;
}
```

```output for=leak.c tool=valgrind match="definitely lost: 20 bytes in 1 blocks" lines=12-13
[...]
==544== LEAK SUMMARY:
==544==    definitely lost: 20 bytes in 1 blocks
[...]
```

**What you see:** without a tool, nothing at all. Valgrind says at the end that 20 bytes in one block are "definitely lost": nobody has given them back, and no pointer leads to them any more. If everything is right, it says "All heap blocks were freed -- no leaks are possible".

**Why:** there is a `malloc` without a `free`.

**Fixed:** `free(list);` before the `return 0;`

**How to avoid it:** run your program with Valgrind once before you call it finished.
:::

Some shorter ones:

- **No check for `NULL`.** It works for years, and then it crashes at the customer with little memory.
- **`malloc(strlen(s))`.** One byte is missing.
- **`sizeof list` for the size.** `list` is a pointer: 8. There is *no* way to ask a pointer how large its memory is. You have to remember it.
- **`int *p = (int *)malloc(...)`.** The cast is unnecessary in C, because a `void *` turns into every other data pointer by itself. (In C++, it is necessary. That is why you see it so often.)

::: wondering
**What happens if I never call `free`?** When the program ends, the system takes everything back. For a short tool, it is therefore not a disaster. For a program that runs for days, the memory fills up more and more. This is called a leak, and it has a place in [Ownership and memory bugs](07-04-ownership-and-memory-bugs.md).

**How does `free` know how large the piece is?** The heap has noted it down, usually directly in front of the address that you got. That is also why writing beyond the edges is so destructive.

**What does `malloc(0)` give?** Either `NULL` or an address that you must not follow. The standard leaves it open. So treat the case "nothing" separately, as in the first program.
:::

::: tip Write free at once
If you write a `malloc`, write the matching `free` immediately, before you fill in anything in between. It is like brackets: first both, then the content. If a function has several ways out, for example because of errors, go through each `return` with your finger, and ask: what have I not yet given back here?
:::

::: bug-story The rover that kept starting again
On 21 January 2004, the rover *Spirit*, which had landed on Mars less than three weeks before, suddenly stopped answering. For two days, hardly anything came from it. Then the team on Earth understood: the computer started, crashed, started again, crashed again, about once an hour. It did so at night as well, when it should have been switched off to save power. So the batteries were running down.

The cause was not a broken part:

1. In the permanent memory of the rover (flash, which keeps its content without power), a very large number of files had been created.
2. When the computer started, the software built up a list of all files in the working memory. For this, it asked for memory from the heap. The more files there were, the more it needed, and there was no limit.
3. One day, the heap was used up. A request for memory failed.
4. The system was set in such a way that it then simply stopped the part of the program that had asked. But another part watched over all of them. When it saw that one had stopped, it did the only thing it could: start the computer again.
5. After the start, the list was built up anew. The files were still there, so the memory was too small again. And so on, without an end.

The engineers managed to start it in a mode that did not touch the files at all. Then they deleted what was not needed, and after two weeks, the rover worked normally again. Spirit was supposed to work for 90 days. It worked for more than six years.

What does your program do if `malloc` fails? The failure had been noticed here. But the reaction, "start again and try the same thing", could not help, because nothing was different after the start.
:::

## Two dimensions on the heap [Deeper]

A grid whose size is known only when the program is running can be stored in *one* piece. You calculate the index yourself:

```c file=grid.c
#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    size_t rows = 3;
    size_t cols = 4;
    int *grid = calloc(rows * cols, sizeof *grid);

    if (grid == NULL) {
        return 1;
    }
    for (size_t r = 0; r < rows; r++) {
        for (size_t c = 0; c < cols; c++) {
            grid[r * cols + c] = (int)(r * 10 + c);
        }
    }
    printf("%d %d\n", grid[1 * cols + 2], grid[2 * cols + 3]);
    free(grid);
    return 0;
}
```

```output for=grid.c
12 23
```

One `calloc`, one `free`, and everything lies next to each other. (But here, you multiply `rows * cols` yourself, and `calloc` cannot check this part. If the numbers come from a user, limit them first.) (If you have read the Expert section about sizes that are variables in [Reading declarations](06-07-reading-declarations.md): with `int (*grid)[cols] = calloc(rows, sizeof *grid);`, you can even write `grid[r][c]`.)

You often see another way: an array of pointers, and for each row a `malloc` of its own. It needs many calls, each of which can fail, and as many `free`s, in the right order. It is worth it only if the rows have different lengths.

## The exact rules [Expert]

- The address from `malloc` is suitable for every normal type, so it is sufficiently [aligned](07-07-alignment.md).
- Memory from `malloc` has no type of its own. If you write an `int` into it, it counts as an `int` from then on. More in [Strict aliasing](13-04-strict-aliasing.md).
- `calloc` sets all *bits* to 0. For whole numbers, that is guaranteed to be the number 0. For `double` and for pointers, it is 0.0 and `NULL` on all common systems, but the standard does not promise it.
- Linux often promises more memory than it has (*overcommit*). Then `malloc` succeeds, and only when you really use the memory, the system may stop a running program to make room. So on such a system, the check for `NULL` does not catch everything. It remains necessary all the same: a single gigantic request does fail there, too, and other systems do not promise what they do not have.
- The compiler knows `malloc` and `free`. If a program asks for memory, does nothing important with it and gives it back, GCC may leave out both calls with `-O2`. Then even an impossible request "succeeds". So a test of your error handling must really use the memory.
- In practice, `p` still contains the old number after `free(p)`. By the text of the standard, though, even looking at this number is no longer allowed. So strictly speaking, you must not even compare it with another pointer, as in `if (p == q)`.
- C23 has added `free_sized(p, size)`. You tell the heap how large the piece was. Then it need not look it up, and it can notice if the size does not match its notes. It is not yet available everywhere.

## Exercises [Core]

Save your answers in `my-work/07-02/`, and check them from there with
`python3 ../../tools/try.py 07-02 1`.

::: exercise 1 Predict, then change
What does this program print?

```c file=ex1-start.c
#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    int *a = calloc(4, sizeof *a);
    int *b = a;

    if (a == NULL) {
        return 1;
    }
    a[1] = 5;
    b[2] = a[1] + 1;
    b++;
    *b += 10;
    printf("%d %d %d %d\n", a[0], a[1], a[2], a[3]);
    printf("%d\n", b[1]);
    free(a);
    return 0;
}
```

```output for=ex1-start.c predict
0 15 6 0
6
```

Save it as `ex1.c`, and change the line `free(a);` so that it uses `b`, and is still right.

::: hint
There is only one piece of memory, and two pointers to it.
:::

::: hint
`free` needs the address of the *beginning*. `b` has moved by one.
:::

::: solution
```c file=ex1.c
#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    int *a = calloc(4, sizeof *a);
    int *b = a;

    if (a == NULL) {
        return 1;
    }
    a[1] = 5;
    b[2] = a[1] + 1;
    b++;
    *b += 10;
    printf("%d %d %d %d\n", a[0], a[1], a[2], a[3]);
    printf("%d\n", b[1]);
    free(b - 1);
    return 0;
}
```

```output for=ex1.c
0 15 6 0
6
```

It works, but nobody should have to write it. `free(a)` is better.
:::
:::

::: exercise 2 Complete the joining of texts
`join` should hand back a *new* text that consists of both texts, or `NULL` if there is no memory. Save the program as `ex2.c`, and complete the function.

```c file=ex2-starter.c starter
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* The caller must give the result back with free. */
char *join(const char *a, const char *b)
{
    return NULL;
}

int main(void)
{
    char *word = join("thermo", "stat");
    char *empty = join("", "");

    if (word == NULL || empty == NULL) {
        printf("no memory\n");
    } else {
        printf("%s [%s]\n", word, empty);
    }
    free(word);
    free(empty);
    return 0;
}
```

::: hint
How many bytes are needed for both texts together? There is only *one* end mark.
:::

::: hint
Copy the first one with `memcpy`, without its end mark, and the second one behind it, with its end mark.
:::

::: solution
```c file=ex2.c
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* The caller must give the result back with free. */
char *join(const char *a, const char *b)
{
    size_t length_a = strlen(a);
    size_t length_b = strlen(b);
    char *result = malloc(length_a + length_b + 1);

    if (result == NULL) {
        return NULL;
    }
    memcpy(result, a, length_a);
    memcpy(result + length_a, b, length_b + 1);
    return result;
}

int main(void)
{
    char *word = join("thermo", "stat");
    char *empty = join("", "");

    if (word == NULL || empty == NULL) {
        printf("no memory\n");
    } else {
        printf("%s [%s]\n", word, empty);
    }
    free(word);
    free(empty);
    return 0;
}
```

```output for=ex2.c
thermostat []
```

Because `free(NULL)` is allowed, the end of `main` is right in all cases, also if only one of the two has failed.
:::
:::

::: exercise 3 Repair the squares
The program should create an array with the first `n` square numbers, print it, and give it back: `0 1 4 9 16`. It has four mistakes. (`free` in the wrong function counts as one.) The sanitizers and Valgrind help. (A forgotten `free` shows up as "definitely lost" in Valgrind.) Save it as `ex3.c`.

```c file=ex3-starter.c starter
#include <stdio.h>
#include <stdlib.h>

int *make_squares(int n)
{
    int *list = malloc((size_t)n);

    for (int i = 0; i <= n; i++) {
        list[i] = i * i;
    }
    free(list);
    return list;
}

int main(void)
{
    int n = 5;
    int *squares = make_squares(n);

    for (int i = 0; i < n; i++) {
        printf("%d ", squares[i]);
    }
    printf("\n");
    return 0;
}
```

::: hint
Count: how many bytes are requested, and how many are used?
:::

::: hint
Who should give the memory back: the function that creates it, or the one that uses it last? And what must happen if `malloc` hands back `NULL`?
:::

::: solution
```c file=ex3.c
#include <stdio.h>
#include <stdlib.h>

/* The caller must give the result back with free. NULL if there is no memory. */
int *make_squares(int n)
{
    int *list = malloc((size_t)n * sizeof *list);

    if (list == NULL) {
        return NULL;
    }
    for (int i = 0; i < n; i++) {
        list[i] = i * i;
    }
    return list;
}

int main(void)
{
    int n = 5;
    int *squares = make_squares(n);

    if (squares == NULL) {
        return 1;
    }
    for (int i = 0; i < n; i++) {
        printf("%d ", squares[i]);
    }
    printf("\n");
    free(squares);
    return 0;
}
```

```output for=ex3.c
0 1 4 9 16
```

The four mistakes: bytes in place of elements, `<=`, no check, and `free` in the wrong place.
:::
:::

::: exercise 4 From an empty file
Write a program `ex4.c` that reads how many words will come (1 to 100), and then reads the words, each at most 30 letters long. It stores each word in a piece of memory that is *exactly* large enough. Then it prints them in reverse order, each on its own line, and gives everything back.

```
How many? 3
one two three
three
two
one
```

For a wrong number, or if there are fewer words than announced, it returns 1. In that case, too, everything must have been given back.

::: hint
You need a list of pointers, `char **words = calloc(count, sizeof *words);`. For each word, there is then a `copy_of(buffer)`.
:::

::: hint
Write a function `void free_words(char **words, size_t count)`. If the list was created with `calloc`, the places that have not been filled yet are `NULL`, and `free(NULL)` does no harm. So this one function is right for every way out.
:::

::: solution
```c file=ex4.c input="3\none two three\n"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

char *copy_of(const char *text)
{
    size_t size = strlen(text) + 1;
    char *copy = malloc(size);

    if (copy != NULL) {
        memcpy(copy, text, size);
    }
    return copy;
}

void free_words(char **words, size_t count)
{
    for (size_t i = 0; i < count; i++) {
        free(words[i]);
    }
    free(words);
}

int main(void)
{
    size_t count = 0;

    printf("How many? ");
    if (scanf("%zu", &count) != 1 || count < 1 || count > 100) {
        return 1;
    }

    char **words = calloc(count, sizeof *words);

    if (words == NULL) {
        return 1;
    }
    for (size_t i = 0; i < count; i++) {
        char buffer[31] = "";

        if (scanf("%30s", buffer) == 1) {
            words[i] = copy_of(buffer);
        }
        if (words[i] == NULL) {
            free_words(words, count);
            return 1;
        }
    }
    for (size_t i = count; i > 0; i--) {
        printf("%s\n", words[i - 1]);
    }
    free_words(words, count);
    return 0;
}
```

```output for=ex4.c
How many? 3
one two three
three
two
one
```

```output for=ex4.c input="3\none two" exit=1
How many? 3
one two
```

First the words, and then the list. The other way round, you would have lost the addresses of the words.
:::
:::

::: challenge 5 Sorting by merging
Write a function `int *merge_new(const int *a, size_t na, const int *b, size_t nb)`, which merges two sorted lists into a *new* sorted list. (You wrote the merging itself in [Pointer arithmetic](06-03-pointer-arithmetic.md).) If both lists are empty, it hands back `NULL`, and also if there is no memory. (The caller knows whether the lists were empty, so it can tell the two cases apart.)

With this function, build a sorting method: divide the list into two halves, sort each half (recursively), and merge the results. A list with one element is already sorted.

`int *sorted_copy(const int *list, size_t count)` hands back a new, sorted list, and leaves the original as it is. All temporary lists must be given back. Test it with 10 numbers, print them in one line, each followed by a space, and check with Valgrind that nothing is left over: `valgrind ./ex5`.

Use the numbers `5 3 9 1 7 7 0 -4 12 2`.

::: hint
`sorted_copy` creates three new lists: the left half, the right half and the result. Which of them does it give back itself, and which one does it hand on?
:::

::: hint
For `count == 1`, hand back a copy with one element. This also works with `merge_new(list, 1, NULL, 0)`, if the function is written carefully.
:::

::: solution
```c file=ex5.c
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

/* The caller must give the result back with free. */
int *merge_new(const int *a, size_t na, const int *b, size_t nb)
{
    if (na + nb == 0) {
        return NULL;
    }

    int *result = malloc((na + nb) * sizeof *result);
    size_t i = 0;
    size_t k = 0;

    if (result == NULL) {
        return NULL;
    }
    while (i < na || k < nb) {
        if (k == nb || (i < na && a[i] <= b[k])) {
            result[i + k] = a[i];
            i++;
        } else {
            result[i + k] = b[k];
            k++;
        }
    }
    return result;
}

/* The caller must give the result back with free. */
int *sorted_copy(const int *list, size_t count)
{
    if (count <= 1) {
        return merge_new(list, count, NULL, 0);
    }

    size_t half = count / 2;
    int *left = sorted_copy(list, half);
    int *right = sorted_copy(list + half, count - half);
    int *result = NULL;

    if (left != NULL && right != NULL) {
        result = merge_new(left, half, right, count - half);
    }
    free(left);
    free(right);
    return result;
}

int main(void)
{
    const int list[] = {5, 3, 9, 1, 7, 7, 0, -4, 12, 2};
    size_t count = sizeof list / sizeof list[0];
    int *sorted = sorted_copy(list, count);

    if (sorted == NULL) {
        return 1;
    }
    for (size_t i = 0; i < count; i++) {
        assert(i == 0 || sorted[i - 1] <= sorted[i]);
        printf("%d ", sorted[i]);
    }
    printf("\n");
    free(sorted);
    return 0;
}
```

```output for=ex5.c
-4 0 1 2 3 5 7 7 9 12
```

This is *merge sort*. For a million numbers, it needs about 20 million steps, and selection sort needs 500 *billion*. A better version does not create so many lists, but uses a single second one.
:::
:::

## Quiz [Core]

```quiz
Q: Which line is right for 20 `double`s?
- [x] `double *d = malloc(20 * sizeof *d);` :: Yes. Number times the size of one element.
- [ ] `double *d = malloc(20);` :: These are 20 bytes, so two and a half `double`s.
- [ ] `double *d = malloc(20 * sizeof d);` :: `sizeof d` is the size of the pointer. Here, it is 8 by accident, too, but for other types, it would be wrong.
why: With the star: the size of what it points to.

Q: What does `malloc` hand back if there is not enough memory?
- [x] `NULL` :: Yes, and that is why there is a check behind each call.
- [ ] Less memory than requested :: It is all or nothing.
- [ ] Nothing, the program is ended :: C does not do that by itself.
why: All or nothing, and "nothing" is called `NULL`.

Q: A function hands back an address from `malloc`. What belongs in its comment?
- [ ] The size of the address :: Every address is equally large.
- [x] That the caller must give it back with `free` :: Yes. The prototype does not show it.
- [ ] The number of the shelf :: The address itself says that.
why: Somebody has to be responsible, and everybody must know who.

Q: What is the difference between `malloc` and `calloc`?
- [ ] `calloc` needs no `free` :: It does, just like `malloc`.
- [x] `calloc` sets all bytes to 0, and takes the number and the size separately :: Yes.
- [ ] `calloc` can never fail :: It can also hand back `NULL`.
why: The rest is the same.
```

## Summary [Core]

::: summary
- `malloc` gives you memory on the heap, for as long as you want. It is not cleared. `calloc` clears it.
- Behind each call, there is a check for `NULL`.
- Each piece gets exactly one `free`, with exactly the address that you got.
- After `free`, neither read nor write. Best set the pointer to `NULL`.
- A pointer does not know how large its memory is. Remember the size.

| To do this | Write this |
|---|---|
| memory for n elements | `int *p = malloc(n * sizeof *p);` |
| the same, all 0 | `int *p = calloc(n, sizeof *p);` |
| check | `if (p == NULL) { ... }` |
| copy a text | `malloc(strlen(s) + 1)`, then `memcpy` |
| give back | `free(p); p = NULL;` |
| are all given back? | `valgrind ./program` |
:::

In the first program, the user had to say in advance how many numbers would come. But who counts beforehand? It would be better if the memory *grew along* while the numbers are coming in. There is a function for that, and with it one of the most famous lines in C that look right and are wrong.
