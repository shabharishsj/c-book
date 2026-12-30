# Flexible members and container_of

A message consists of a length and a text. Look closely at the last member:

```c file=message.c
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

struct message {
    size_t length;
    char text[];
};

int main(void)
{
    const char *words = "Come home, dinner is ready.";
    size_t length = strlen(words);
    struct message *m = malloc(sizeof *m + length + 1);

    if (m == NULL) {
        return 1;
    }
    m->length = length;
    memcpy(m->text, words, length + 1);
    printf("%zu: %s\n", m->length, m->text);
    printf("sizeof: %zu\n", sizeof *m);
    free(m);
    return 0;
}
```

```output for=message.c
27: Come home, dinner is ready.
sizeof: 8
```

`char text[];`, an array *without a size*. `sizeof` says that the structure has 8 bytes, so only `length`. And yet, `m->text` contains 27 characters. They lie directly behind the 8 bytes, in the same piece of memory, because the program has requested so much more. (The `+ 1` is for the end mark.)

This is not a trick with an overflow, but a part of the standard. It is the first of two techniques in this chapter. The second one goes from a member back to the structure in which it lies. Both are used in the Linux kernel at thousands of places.

::: goals
- Write a structure whose last member has any length
- Request the right amount of memory for it
- Get from a member back to the structure in which it lies
- Build a list that works with any structure
:::

## An array of any length at the end [Core]

A **flexible array member** is an array without a size as the last member of a structure. It says: "Here, behind the other members, more elements of this type may follow. How many is up to whoever requests the memory."

Three rules belong to it:

1. It must be the *last* member, and there must be at least one other one before it.
2. `sizeof` does not count it.
3. So one always requests `sizeof *m` **plus** the elements. For an array `int items[];` with `count` elements, this is `malloc(sizeof *m + count * sizeof m->items[0])`. For a text, do not forget the end mark: `malloc(sizeof *m + length + 1)`.

The structure has to remember itself how many elements there are. Hence the member `length`, `count` or `size` that is in front of nearly every flexible array.

What is it good for? With `char *text`, you could do the same thing:

| | `char *text;` | `char text[];` |
|---|---|---|
| pieces of memory | two: structure and text | one |
| `malloc` and `free` | two each, in the right order | one each |
| in memory | in two places | one behind the other, good for the cache |
| changing the length | `realloc` only for the text | `realloc` for everything, and the address of the structure can change |
| as a normal variable, or as the element of an array | possible | no: there would be no room for the text |
| copy with `=` | copies the address | copies *nothing* of the text |

So a flexible member is good for things that are created once with a fixed length, and are then handed around as a whole: messages, lines of a file, or packets for a network.

```memory-diagram title="One piece with everything in it"
# struct message with a flexible array
[heap]
length | 5000 | 27
text | 5008 | "Come home, dinner is ready."
```

As a function, with a check against overflow in the calculation. (`sizeof *n` while `n` is still `NULL` is not a mistake: `sizeof` looks only at the type, and nothing is read.)

```c file=numbers.c
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

struct numbers {
    size_t count;
    int items[];
};

/* The caller frees the result with free. NULL if there is no memory. */
static struct numbers *numbers_new(size_t count)
{
    struct numbers *n = NULL;

    if (count > (SIZE_MAX - sizeof *n) / sizeof n->items[0]) {
        return NULL;
    }
    n = calloc(1, sizeof *n + count * sizeof n->items[0]);
    if (n != NULL) {
        n->count = count;
    }
    return n;
}

int main(void)
{
    struct numbers *squares = numbers_new(5);

    if (squares == NULL) {
        return 1;
    }
    for (size_t i = 0; i < squares->count; i++) {
        squares->items[i] = (int)(i * i);
    }
    for (size_t i = 0; i < squares->count; i++) {
        printf("%d ", squares->items[i]);
    }
    printf("\n");
    free(squares);
    return 0;
}
```

```output for=numbers.c
0 1 4 9 16
```

::: mental-model A trailer
A structure is a car, and the flexible array is a trailer behind it. The description of the car says only: "a trailer goes here, at the back". When you rent the car, you say how long the trailer should be, and get both together.

The papers of the car (`sizeof`) only state the length of the car. Whoever looks for a parking space must add the trailer.

**Where this breaks down:** a trailer can be uncoupled. Here, the two can only be fetched and given back together.
:::

```quiz
Q: `struct packet { int size; unsigned char data[]; };` How much memory do you request for 100 bytes of data?
- [x] `sizeof(struct packet) + 100` :: Yes.
- [ ] `sizeof(struct packet)` :: This is only the part before the array.
- [ ] `sizeof(struct packet) * 100` :: This would be a hundred packets without data.
why: The papers of the car do not count the trailer.
```

## From the member back to the whole [Core]

And now the opposite direction. You have the address of a *member*, and want to have the structure in which it lies. How can one get into this situation?

Imagine a list. In [the last chapter](08-08-hiding-the-details.md), each element had an `int` as its value, and a `next`. For a list of persons, one of rooms and one of messages, the type of the value is different each time. So you would have to write all the functions three times. (With a `void *` as the value, one would be enough. But then each element needs a `malloc` of its own, in addition to the person.) The kernel solves it differently: it puts a tiny structure that consists of only a `next` *into* each person. Let us call it the **hook**, because the person hangs on it in the list:

```c part
struct link {
    struct link *next;
};

struct person {
    const char *name;
    int age;
    struct link link;       /* the hook on which the person hangs in a list */
};
```

(In `struct link link;`, the first `link` is the name of the type, and the second one that of the member. The compiler keeps the tags and the members apart, so the same word may be used for both. In `offsetof(struct person, link)`, the *member* is meant.)

The functions of the list know only `struct link`. They do not care where it is built in. But if you go through the list, you get the addresses of *hooks*, and want to have *persons*.

You know everything that you need for the solution. The hook lies at a fixed distance behind the beginning of the person, and `offsetof` knows it. So simply go back by this distance:

```layers alt="A person at address 1000. The name lies at 1000, the age at 1008, the hook link at 1016. The hook lies 16 bytes behind the beginning. So 1016 minus 16 is 1000, the address of the person."
Member | `name` | `age` | `link`
Address | 1000 | 1008 | 1016
Distance from the beginning | 0 | 8 | 16
You have | | | the address of the hook, 1016
You want | the address of the person: 1016 - 16 = 1000 | |
```

So: address of the person = address of the hook − `offsetof(struct person, link)`.

This is what it looks like in C. The calculation must be done in *bytes*, so with a `char *`:

```c file=back.c
#include <stddef.h>
#include <stdio.h>

struct link {
    struct link *next;
};

struct person {
    const char *name;
    int age;
    struct link link;
};

static struct person *person_of(struct link *l)
{
    return (struct person *)((char *)l - offsetof(struct person, link));
}

int main(void)
{
    struct person ada = {.name = "Ada", .age = 36};
    struct link *hook = &ada.link;

    printf("the hook is %zu bytes behind the beginning\n", offsetof(struct person, link));
    printf("%s, %d\n", person_of(hook)->name, person_of(hook)->age);
    return 0;
}
```

```output for=back.c
the hook is 16 bytes behind the beginning
Ada, 36
```

This is the whole magic. So that one need not write such a function for each type, one makes a macro out of it, which is called `container_of` everywhere:

```c part
#define container_of(pointer, type, member) \
    ((type *)((char *)(pointer) - offsetof(type, member)))
```

You do not know such a `#define` with parameters yet. It comes in detail in [Macros](09-10-macros.md). Here, it is enough to know: it is a pattern into which the compiler inserts your three details before translating. (The `\` at the end of the first line says that the pattern goes on in the next line. Behind it, there must not be a space.) `container_of(hook, struct person, link)` becomes exactly the calculation from above. A function could not do it, because one cannot hand over a *type* to a function.

Read it like this: "`hook` points to the member `link` of a `struct person`. Give me the person."

## A list for everything [Core]

Now both parts together. The list functions occur only once, and work with persons and with rooms:

```c file=any-list.c
#include <stddef.h>
#include <stdio.h>

#define container_of(pointer, type, member) \
    ((type *)((char *)(pointer) - offsetof(type, member)))

/* ---- a list that knows nothing about its contents ---- */

struct link {
    struct link *next;
};

static void list_push(struct link **first, struct link *l)
{
    l->next = *first;
    *first = l;
}

static size_t list_count(const struct link *first)
{
    size_t count = 0;

    for (; first != NULL; first = first->next) {
        count++;
    }
    return count;
}

/* ---- two types that can hang in it ---- */

struct person {
    const char *name;
    struct link link;
};

struct room {
    struct link link;
    int number;
};

int main(void)
{
    struct person ada = {.name = "Ada"};
    struct person bob = {.name = "Bob"};
    struct room cellar = {.number = 7};
    struct link *people = NULL;
    struct link *rooms = NULL;

    list_push(&people, &ada.link);
    list_push(&people, &bob.link);
    list_push(&rooms, &cellar.link);

    for (struct link *l = people; l != NULL; l = l->next) {
        printf("%s\n", container_of(l, struct person, link)->name);
    }
    printf("room %d\n", container_of(rooms, struct room, link)->number);
    printf("%zu people, %zu room\n", list_count(people), list_count(rooms));
    return 0;
}
```

```output for=any-list.c
Bob
Ada
room 7
2 people, 1 room
```

Did you notice that there is no `malloc`? The list needs no memory of its own, because the hook is already in every person. This is called an **intrusive** list, because a part of the list, the hook, is inside the types that hang in it. With two hooks, a person can even be in two lists at the same time.

The price: the compiler cannot check whether a hook really belongs to a person. If you say `struct room` while a person is hanging there, you get rubbish.

```flow alt="Can you change the type, and will a thing be in only a few lists? Then put a hook into the structure and use container_of. If not, use separate list elements with a pointer to the thing."
Can you add a member to the type, and will a thing hang in only a few lists? -yes-> Put a hook into the structure, and use `container_of`
Can you add a member to the type, and will a thing hang in only a few lists? -no-> Use separate list elements, each with a pointer to the thing
```

::: in-firmware Without a heap, but with lists
In programs for small devices, intrusive lists are popular because they need no `malloc`. For example, there is a list of all buttons that have to be checked again and again. Each button is a `static` structure, and its hook is already in it.

`container_of` is useful there even without a list. Zephyr, an operating system for small chips, has *timers*: you say "call this function in 5 seconds". When the time has come, your function gets only the address of the timer. But the timer is a member of a structure of your own, for example of an alarm clock. So with the macro, which is called `CONTAINER_OF` there, you get from the timer to your alarm clock. (Exercise 3 is about this.)
:::

## Mistakes everyone makes [Core]

::: mistake Forgetting the space for the elements
```c file=no-room.c broken
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

struct message {
    int length;
    char text[];
};

int main(void)
{
    struct message *m = malloc(sizeof *m);

    if (m == NULL) {
        return 1;
    }
    m->length = 5;
    strcpy(m->text, "Hello");
    printf("%s\n", m->text);
    free(m);
    return 0;
}
```

```output for=no-room.c
Hello
```

```output for=no-room.c tool=compiler
no-room.c: In function ‘main’:
no-room.c:18:5: warning: ‘__builtin_memcpy’ writing 6 bytes into a region of size 0 overflows the destination [-Wstringop-overflow=]
   18 |     strcpy(m->text, "Hello");
      |     ^~~~~~~~~~~~~~~~~~~~~~~~
no-room.c:12:25: note: at offset 4 into destination object of size 4 allocated by ‘malloc’
   12 |     struct message *m = malloc(sizeof *m);
      |                         ^~~~~~~~~~~~~~~~~
no-room.c:19:5: warning: ‘__builtin_puts’ reading 1 or more bytes from a region of size 0 [-Wstringop-overread]
   19 |     printf("%s\n", m->text);
      |     ^~~~~~~~~~~~~~~~~~~~~~~
no-room.c:12:25: note: at offset 4 into source object of size 4 allocated by ‘malloc’
   12 |     struct message *m = malloc(sizeof *m);
      |                         ^~~~~~~~~~~~~~~~~
```

```output for=no-room.c tool=sanitizer match="heap-buffer-overflow" lines=2-3
[...]
==163311==ERROR: AddressSanitizer: heap-buffer-overflow on address 0x76cf2b7e0014 at pc 0x7aaf2d528d2d bp 0x7fff660bd510 sp 0x7fff660bccb8
WRITE of size 6 at 0x76cf2b7e0014 thread T0
[...]
```

**What you see:** it works. GCC warns, and the sanitizer reports a write access behind the block. (In the warnings, you find `memcpy` and `puts` in place of `strcpy` and `printf`. GCC has replaced them, because it knows the length of the text, and these are faster. `__builtin_` means that they are its own versions.)

**Why:** `sizeof *m` is 4, only the `length`. The six characters are written behind the memory that belongs to you.

**Fixed:** `malloc(sizeof *m + 5 + 1)`

**How to avoid it:** write *one* function that creates such a structure, and never call `malloc` for it anywhere else.
:::

::: mistake Copying with =
```c file=assign.c broken
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

struct message {
    size_t length;
    char text[];
};

int main(void)
{
    struct message *a = calloc(1, sizeof *a + 6);
    struct message *b = calloc(1, sizeof *b + 6);

    if (a != NULL && b != NULL) {
        a->length = 5;
        strcpy(a->text, "Hello");
        *b = *a;
        printf("%zu \"%s\"\n", b->length, b->text);
    }
    free(a);
    free(b);
    return 0;
}
```

```output for=assign.c
5 ""
```

**What you see:** the length has arrived, but the text has not.

**Why:** `*b = *a` copies `sizeof` bytes, and the text does not belong to them.

**Fixed:** `memcpy(b, a, sizeof *a + a->length + 1);`. For that, `b` must have at least as much memory as `a`, as here.

**How to avoid it:** never assign a structure with a flexible member, and never pass it as a copy. Always work with pointers to it.
:::

Some shorter ones:

- **Calculating without `(char *)`**: `l - offsetof(...)`. With a `struct link *`, C calculates in steps of 8 bytes. You land somewhere completely different.
- **Naming the wrong member in `container_of`.** Suppose that a structure has two hooks, `all` and `lent`, for two lists. If you go through the list of the `lent` hooks and write `container_of(l, struct book, all)`, the wrong distance is subtracted, and you get a wrong address. The compiler does not notice it.
- **`container_of(NULL, ...)`** does not give `NULL`, but some impossible address (except if the hook is the first member). First check whether the hook is `NULL`.
- **Freeing the hook in place of the structure.** `free` needs the address that came from `malloc`, so that of the person.
- **`char text[1];` at the end**, as in very old programs. See the story below.

::: wondering
**Is `container_of` part of the standard?** No, but `offsetof` is. Every project defines the macro for itself.

**Is it still allowed according to the rules of C?** You may use it. Very much code relies on it, and the compilers know this. (Experts discuss one detail: the standard describes calculating with pointers within an array, and says little about going from a member to the whole structure around it.)

**What if the hook is the first member?** Then its address is the same as that of the structure, and a simple cast is enough. Many programs do it like that. `container_of` works at every place.
:::

::: tip Let GCC guard the array
The compiler does not know how many elements a flexible array has. With newer versions (GCC from version 15 on, and Clang), you can tell it which member contains the number. Write this behind the array: `int items[] __attribute__((counted_by(count)));`. Here, `count` is the name of the member with the number. Then the option `-fsanitize=undefined` can also report an index that is too large. This is an addition of the compilers and not standard C, but a useful one.
:::

::: bug-story The one that was too much
Before C99, there was no flexible array member. But programmers needed exactly this: a structure with a text or a list of any length at its end. So they helped themselves: they wrote `char text[1];` at the end, or, with an extension of GCC, `char text[0];`, and requested more memory than the structure had. Everybody did this, and there were hundreds of such places in the Linux kernel.

This has two disadvantages:

1. The compiler could warn when a program writes beyond the end of an array. That is one of the most dangerous mistakes of all. But with this trick, it was done *on purpose* in hundreds of places. So the check had to stay switched off for such arrays, and real mistakes were not found, either.
2. With `[1]`, `sizeof` counts the one element as well. So for 10 elements, one must request `sizeof` plus 9. Some programmers thought of it, and others did not. When somebody changed such a place, it was easy to be wrong by one.

From 2020 on, Gustavo Silva, Kees Cook and others began to replace all these places one by one, with a simple `[]`. For each one, they had to look at every place at which the size was calculated. The work took years. Only when the old trick was gone could the kernel be translated with stricter checks, with which the compiler recognises real overflows.
:::

## A second look at the size [Deeper]

`sizeof` of a structure with a flexible member can be larger than the place at which the array begins:

```c file=tail.c
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

struct packet {
    uint32_t id;
    uint8_t kind;
    uint8_t data[];
};

int main(void)
{
    printf("sizeof %zu, data at %zu\n",
           sizeof(struct packet), offsetof(struct packet, data));
    return 0;
}
```

```output for=tail.c
sizeof 8, data at 5
```

The array uses the padding at the end. So with `sizeof(struct packet) + n`, you request up to three bytes too many. That is harmless. But suppose that you write the packet into a file, byte by byte. Then its real length is `offsetof(struct packet, data) + n`. With `sizeof`, you would write three more bytes that lie behind the data, and nobody knows what is in them.

For `malloc`, stay with `sizeof(struct packet) + n`. The few bytes too many are worth the simple formula.

## The exact rules [Expert]

- A structure with a flexible array member may not itself be the element of an array, and not the member of another structure. GCC allows some of it as an extension, and warns with `-Wpedantic`.
- As a local variable without extra memory, such a structure is allowed, but accessing the array is undefined. For `static` variables, GCC allows start values for the array, `static struct row r = {3, {1, 2, 3}};`, and then provides the memory for it. This is an extension.
- You may use as many elements of the array as fit completely into the memory that you have requested.
- `[0]` is not allowed in standard C. `[1]` with an access beyond it is undefined behaviour.
- `offsetof` with a member of a nested structure is allowed: `offsetof(struct person, link.next)`.
- The version of `container_of` in the Linux kernel additionally checks whether the pointer really has the type of the member. For this, it uses `typeof(x)`, "the type of x". For a long time, this was an addition of GCC, and since C23, it belongs to the standard.

## Exercises [Core]

Save your answers in `my-work/08-09/`, and check them from there with
`python3 ../../tools/try.py 08-09 1`.

::: exercise 1 Predict, then change
What does this program print?

```c file=ex1-start.c
#include <stddef.h>
#include <stdio.h>

struct pair {
    int first;
    int second;
};

struct row {
    int count;
    int items[];
};

int main(void)
{
    struct pair p = {10, 20};
    int *s = &p.second;
    struct pair *back = (struct pair *)((char *)s - offsetof(struct pair, second));

    printf("%zu\n", sizeof(struct row));
    printf("%d %d\n", back->first, *s);
    back->first = 7;
    printf("%d\n", p.first);
    return 0;
}
```

```output for=ex1-start.c predict
4
10 20
7
```

Save it as `ex1.c`. Change the declaration of `struct row` (one more member in front of the array), so that the first line is 8. The rest stays.

::: hint
What does `sizeof` count, and what does it not count?
:::

::: hint
One more `int`.
:::

::: solution
```c file=ex1.c
#include <stddef.h>
#include <stdio.h>

struct pair {
    int first;
    int second;
};

struct row {
    int count;
    int capacity;
    int items[];
};

int main(void)
{
    struct pair p = {10, 20};
    int *s = &p.second;
    struct pair *back = (struct pair *)((char *)s - offsetof(struct pair, second));

    printf("%zu\n", sizeof(struct row));
    printf("%d %d\n", back->first, *s);
    back->first = 7;
    printf("%d\n", p.first);
    return 0;
}
```

```output for=ex1.c
8
10 20
7
```

`back` is not a copy, but the address of `p`.
:::
:::

::: exercise 2 Complete the packet
Complete `packet_new`, which copies the data into the packet, and `packet_sum`, which adds up all bytes of the data. Save the program as `ex2.c`.

```c file=ex2-starter.c starter
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

struct packet {
    uint8_t kind;
    size_t size;
    uint8_t data[];
};

/* The caller frees the result with free. NULL if there is no memory. */
static struct packet *packet_new(uint8_t kind, const void *data, size_t size)
{
    /* your code here */
}

static unsigned int packet_sum(const struct packet *p)
{
    /* your code here */
}

int main(void)
{
    const uint8_t bytes[] = {200, 100, 55};
    struct packet *p = packet_new(7, bytes, sizeof bytes);
    struct packet *empty = packet_new(1, NULL, 0);

    if (p != NULL && empty != NULL) {
        assert(p->kind == 7 && p->size == 3);
        assert(packet_sum(p) == 355);
        assert(packet_sum(empty) == 0);
        printf("All tests passed.\n");
    }
    free(p);
    free(empty);
    return 0;
}
```

::: hint
Three things: check that the size does not overflow, request the memory for both, copy.
:::

::: hint
`memcpy` with `NULL` is undefined in C17, even for 0 bytes. So call it only if `size > 0`.
:::

::: solution
```c file=ex2.c
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

struct packet {
    uint8_t kind;
    size_t size;
    uint8_t data[];
};

/* The caller frees the result with free. NULL if there is no memory. */
static struct packet *packet_new(uint8_t kind, const void *data, size_t size)
{
    struct packet *p = NULL;

    if (size > SIZE_MAX - sizeof *p) {
        return NULL;
    }
    p = malloc(sizeof *p + size);
    if (p == NULL) {
        return NULL;
    }
    p->kind = kind;
    p->size = size;
    if (size > 0) {
        memcpy(p->data, data, size);
    }
    return p;
}

static unsigned int packet_sum(const struct packet *p)
{
    unsigned int sum = 0;

    for (size_t i = 0; i < p->size; i++) {
        sum += p->data[i];
    }
    return sum;
}

int main(void)
{
    const uint8_t bytes[] = {200, 100, 55};
    struct packet *p = packet_new(7, bytes, sizeof bytes);
    struct packet *empty = packet_new(1, NULL, 0);

    if (p != NULL && empty != NULL) {
        assert(p->kind == 7 && p->size == 3);
        assert(packet_sum(p) == 355);
        assert(packet_sum(empty) == 0);
        printf("All tests passed.\n");
    }
    free(p);
    free(empty);
    return 0;
}
```

```output for=ex2.c
All tests passed.
```
:::
:::

::: exercise 3 Repair the alarm clocks
The function `alarm_ring` only gets the address of a timer, and should print to which alarm it belongs: `kitchen: eggs!`. The program has three mistakes, two in `alarm_ring` and one in `main`. Save it as `ex3.c`.

```c file=ex3-starter.c starter
#include <stddef.h>
#include <stdio.h>

struct timer {
    int seconds;
    void (*done)(struct timer *t);
};

struct alarm {
    const char *room;
    const char *text;
    struct timer timer;
};

static void alarm_ring(struct timer *t)
{
    struct alarm *a = (struct alarm *)(t - offsetof(struct alarm, text));

    printf("%s: %s!\n", a->room, a->text);
}

static void timer_run(struct timer *t)
{
    while (t->seconds > 0) {
        t->seconds--;
    }
    t->done(t);
}

int main(void)
{
    struct alarm eggs = {"kitchen", "eggs", {3, alarm_ring}};
    struct timer copy = eggs.timer;

    timer_run(&copy);
    return 0;
}
```

::: hint
Two of the mistakes are in the same line. In which unit is the calculation done, and which member does `t` point to?
:::

::: hint
For the third one: is `copy` part of an alarm?
:::

::: solution
```c file=ex3.c
#include <stddef.h>
#include <stdio.h>

struct timer {
    int seconds;
    void (*done)(struct timer *t);
};

struct alarm {
    const char *room;
    const char *text;
    struct timer timer;
};

static void alarm_ring(struct timer *t)
{
    struct alarm *a = (struct alarm *)((char *)t - offsetof(struct alarm, timer));

    printf("%s: %s!\n", a->room, a->text);
}

static void timer_run(struct timer *t)
{
    while (t->seconds > 0) {
        t->seconds--;
    }
    t->done(t);
}

int main(void)
{
    struct alarm eggs = {"kitchen", "eggs", {3, alarm_ring}};

    timer_run(&eggs.timer);
    return 0;
}
```

```output for=ex3.c
kitchen: eggs!
```

`timer_run` knows nothing about alarms, and yet the right one rings. This is exactly how timers in the Linux kernel work.
:::
:::

::: exercise 4 From an empty file
Write a program `ex4.c` that reads lines until the end of the input and prints them in the reverse order. Each line becomes *one* piece of memory, a `struct line` with a hook `struct link link`, the length, and the text as a flexible array. The lines hang in an intrusive list.

```
one
two
three
three
two
one
3 lines, 11 characters
```

(The first three lines are typed, and then Ctrl+D for the end of the input.) A line has at most 255 characters. The newline does not belong to the text. Give all the memory back in the end.

::: hint
Pushing at the front turns the order round by itself.
:::

::: hint
When freeing: remember `next`, then free the *line*, so `free(container_of(l, struct line, link));`.
:::

::: solution
```c file=ex4.c input="one\ntwo\nthree\n"
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define container_of(pointer, type, member) \
    ((type *)((char *)(pointer) - offsetof(type, member)))

struct link {
    struct link *next;
};

struct line {
    struct link link;
    size_t length;
    char text[];
};

static bool line_push(struct link **first, const char *text, size_t length)
{
    struct line *line = malloc(sizeof *line + length + 1);

    if (line == NULL) {
        return false;
    }
    line->length = length;
    memcpy(line->text, text, length);
    line->text[length] = '\0';
    line->link.next = *first;
    *first = &line->link;
    return true;
}

int main(void)
{
    struct link *first = NULL;
    char buffer[257] = "";
    size_t lines = 0;
    size_t characters = 0;
    bool ok = true;

    while (ok && fgets(buffer, sizeof buffer, stdin) != NULL) {
        ok = line_push(&first, buffer, strcspn(buffer, "\n"));
    }

    while (first != NULL) {
        struct line *line = container_of(first, struct line, link);

        first = first->next;
        printf("%s\n", line->text);
        lines++;
        characters += line->length;
        free(line);
    }
    printf("%zu lines, %zu characters\n", lines, characters);
    return ok ? 0 : 1;
}
```

```output for=ex4.c
one
two
three
three
two
one
3 lines, 11 characters
```

```output for=ex4.c input=""
0 lines, 0 characters
```

Printing and freeing are done in the same loop here. `first = first->next` must come before `free(line)`, because the hook is a part of the line.
:::
:::

::: challenge 5 One person, two lists
A library has books. Every book hangs in the list of *all* books, and those that are lent out hang additionally in the list of *lent* ones. So a `struct book` has a title and two hooks, `all` and `lent`.

- `void list_push(struct link **first, struct link *l)`
- `bool list_remove(struct link **first, struct link *l)`: takes exactly this hook out of the list; `false` if it is not in it

Create four `static` books, Emma, Dracula, Moby and Ulysses. Put all of them into the first list, lend Dracula, Moby and Emma (in this order), and return Moby. After that, print both lists.

```
all:  Ulysses Moby Dracula Emma
lent: Emma Dracula
```

Do without `malloc`. Test `list_remove` beforehand, in a function of its own with a small list, with `assert`: the first, the last and a missing element.

::: hint
For removing, an elegant way is a pointer to the *pointer* that leads to the element: `for (struct link **p = first; *p != NULL; p = &(*p)->next)`.
:::

::: hint
If `*p == l`, then `*p = l->next;` takes it out. It does not matter whether `*p` is the beginning of the list or a `next` in the middle.
:::

::: solution
```c file=ex5.c
#include <assert.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>

#define container_of(pointer, type, member) \
    ((type *)((char *)(pointer) - offsetof(type, member)))

struct link {
    struct link *next;
};

struct book {
    const char *title;
    struct link all;
    struct link lent;
};

static void list_push(struct link **first, struct link *l)
{
    l->next = *first;
    *first = l;
}

static bool list_remove(struct link **first, struct link *l)
{
    for (struct link **p = first; *p != NULL; p = &(*p)->next) {
        if (*p == l) {
            *p = l->next;
            l->next = NULL;
            return true;
        }
    }
    return false;
}

static void test_remove(void)
{
    struct link a = {NULL};
    struct link b = {NULL};
    struct link c = {NULL};
    struct link *first = NULL;

    list_push(&first, &a);
    list_push(&first, &b);
    assert(!list_remove(&first, &c));
    assert(list_remove(&first, &a) && first == &b && b.next == NULL);
    assert(list_remove(&first, &b) && first == NULL);
    assert(!list_remove(&first, &b));
}

int main(void)
{
    static struct book emma = {.title = "Emma"};
    static struct book dracula = {.title = "Dracula"};
    static struct book moby = {.title = "Moby"};
    static struct book ulysses = {.title = "Ulysses"};
    struct link *all = NULL;
    struct link *lent = NULL;

    test_remove();

    list_push(&all, &emma.all);
    list_push(&all, &dracula.all);
    list_push(&all, &moby.all);
    list_push(&all, &ulysses.all);

    list_push(&lent, &dracula.lent);
    list_push(&lent, &moby.lent);
    list_push(&lent, &emma.lent);
    list_remove(&lent, &moby.lent);

    printf("all: ");
    for (struct link *l = all; l != NULL; l = l->next) {
        printf(" %s", container_of(l, struct book, all)->title);
    }
    printf("\nlent:");
    for (struct link *l = lent; l != NULL; l = l->next) {
        printf(" %s", container_of(l, struct book, lent)->title);
    }
    printf("\n");
    return 0;
}
```

```output for=ex5.c
all:  Ulysses Moby Dracula Emma
lent: Emma Dracula
```

The name of the hook in `container_of` must match the list: `all` in the first loop, and `lent` in the second one. This is the only place where you can go wrong, and the compiler does not notice it.
:::
:::

## Quiz [Core]

```quiz
Q: What does `sizeof` say about a structure with a flexible array member?
- [ ] The size with all elements :: `sizeof` cannot know how many you have requested.
- [ ] An error :: `sizeof` is allowed.
- [x] The size without the array :: Yes. You add the elements yourself for `malloc`.
why: The number of elements is only known at run time.

Q: Where may a flexible array member be?
- [x] Only at the end :: Yes. Anything that came after it would have no fixed place.
- [ ] At the beginning :: Then the other members would have no fixed place.
- [ ] Anywhere :: The compiler must know where each member is.
why: Behind the last member, there is as much room as you request.

Q: What does `container_of(p, struct person, link)` do?
- [ ] It searches the memory for a person :: It does not search. It calculates.
- [ ] It creates a new person :: No memory is requested.
- [x] It goes back from the address of the member `link` to the beginning of the person :: Yes, by `offsetof(struct person, link)` bytes.
why: The distance is known to the compiler and always the same.

Q: What is the advantage of an intrusive list?
- [ ] The compiler checks the types more strictly :: On the contrary. You must name the right type yourself.
- [x] It needs no additional memory, and works for every type that has a hook :: Yes.
- [ ] You can access element 5 directly :: You have to go through the elements here, too.
why: The hook is already in the thing itself.
```

## Summary [Core]

::: summary
- `type items[];` as the last member is an array whose length is decided when requesting the memory.
- `sizeof` does not count it. Request `sizeof *p + count * sizeof p->items[0]`, and keep the count in the structure.
- Do not assign such structures and do not pass them as a copy.
- From the address of a member, you get back to the structure: minus `offsetof`, calculated in bytes.
- `container_of(pointer, type, member)` is the usual macro for it.
- With a small hook in every structure, one list fits all types, without `malloc`.

| To do this | Write this |
|---|---|
| flexible member | `struct m { size_t n; char text[]; };` |
| request | `malloc(sizeof *m + n + 1)` |
| copy | `memcpy(b, a, sizeof *a + a->n + 1)` |
| back to the whole | `container_of(l, struct person, link)` |
| hook in a structure | `struct link link;` |
| exact number of bytes, for a file | `offsetof(struct m, text) + n` |
:::

You now have a list that needs no memory of its own. What if one hangs *free pieces of memory* in it? Then fetching one is a single step: take the first from the list. And giving one back is one step as well. No searching, no fragmentation, and always the same speed. This is called a memory pool, and you build it in the next chapter.
