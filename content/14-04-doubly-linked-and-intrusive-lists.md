# Doubly linked and intrusive lists

A small device has several tasks: read the sensor, control the pump, answer the radio. Some of them are *ready*, others *wait*. So the program needs two lists, and all day long, tasks change from one to the other. Suppose the radio reports something: "task 17 can go on". The program holds the address of task 17 in its hand. Now it has to take it out of the list of the waiting ones, and hang it behind the ready ones.

With the list of the last chapter, it would have to walk through all waiting tasks, only to find the node *before* task 17. And many programs keep things in lists by creating a node for each of them with `malloc`. What if there is no memory at the moment of the change?

There is a list in which this change takes eight assignments, always the same number, without a walk, without `malloc`, and without a single `if`. The Linux kernel uses it in thousands of places. This chapter builds it.

::: goals
- Give each node an arrow in both directions
- Get rid of all special cases with a ring
- Hang one thing into several lists at the same time
- Remove nodes safely while you walk through the list
:::

## An arrow in both directions [Core]

In a **doubly linked list**, each node knows its successor *and* its predecessor:

```c
struct node {
    struct node *next;
    struct node *prev;          /* "previous", the one before */
    int value;
};
```

So a node can leave the list without anybody walking. Its two neighbours shake hands over its head:

```c
n->prev->next = n->next;
n->next->prev = n->prev;
```

Read the first line aloud: "the *next* of my predecessor becomes my successor". That is the whole removal, and it is O(1).

But there is a problem at both ends. The first node has no predecessor, so `n->prev` is `NULL`, and `n->prev->next` crashes. So one would need an `if` for the first one, one for the last one, and one for the empty list. In every function.

## The ring: no more special cases [Core]

There is a beautiful trick. Let the list be a **ring**: the last node points to the first one again. And put one additional node into the ring that contains nothing. It marks the beginning, and it is called the **sentinel** (a guard). Now *every* node has two neighbours, always:

In the picture, each line shows a name, its address and its value. `ready` is the sentinel, and `pump` and `radio` are two nodes:

```memory-diagram title="A ring with two tasks"
# The sentinel is the beginning and the end
[ready]
next | 1000 | 2000 -> pump.next
prev | 1008 | 3000 -> radio.next
[pump]
next | 2000 | 3000 -> radio.next
prev | 2008 | 1000 -> ready.next
[radio]
next | 3000 | 1000 -> ready.next
prev | 3008 | 2000 -> pump.next
```

(As always, an arrow to the first member means the whole node.) Follow `next`, beginning at `ready`: pump, radio, `ready` again. And `prev`: radio, pump, `ready`.

An *empty* list is a ring with only the sentinel, which points to itself in both directions. So there is not a single null pointer in the whole list.

```c file=list.h
#ifndef LIST_H
#define LIST_H

#include <stdbool.h>
#include <stddef.h>

/* A ring of links. The sentinel is a link of its own. */
struct link {
    struct link *next;
    struct link *prev;
};

/* From the address of a member to the address of its structure. */
#define container_of(pointer, type, member) \
    ((type *)((char *)(pointer) - offsetof(type, member)))

static inline void list_begin(struct link *list)
{
    list->next = list;
    list->prev = list;
}

static inline bool list_is_empty(const struct link *list)
{
    return list->next == list;
}

/* Inserts n between two neighbours. */
static inline void link_between(struct link *n, struct link *before, struct link *after)
{
    n->prev = before;
    n->next = after;
    before->next = n;
    after->prev = n;
}

static inline void list_push_front(struct link *list, struct link *n)
{
    link_between(n, list, list->next);
}

static inline void list_push_back(struct link *list, struct link *n)
{
    link_between(n, list->prev, list);
}

/* Takes n out of its list, whichever it is. After that, n is a ring of its own. */
static inline void list_remove(struct link *n)
{
    n->prev->next = n->next;
    n->next->prev = n->prev;
    list_begin(n);
}

#endif
```

Look for an `if`. There is none. Inserting in front means "between the sentinel and its successor". Inserting at the end means "between its predecessor and the sentinel". With an empty list, both neighbours are the sentinel itself, and it works all the same.

And `list_remove` does not even need to know *which* list it is.

::: mental-model A round dance
Children dance in a circle and hold hands. One child wears a red cap and marks where the circle begins (the sentinel).

If somebody leaves, the two neighbours take each other's hand. If somebody joins, two children let go of each other, and take the hands of the new one. Nobody else notices anything. And if only the child with the red cap is left, it holds its own hands.

**Where this breaks down:** a child notices if its neighbour has gone home. A pointer does not. If a node is freed without leaving the ring first, its neighbours go on holding a hand that no longer exists.
:::

## The hook is in the thing itself [Core]

`struct link` contains no value. Where is the data? You know the answer from [Flexible members and container_of](08-09-flexible-members-and-container-of.md): the link is a *member* of the structure that is to be in the list, like a hook on its back. `container_of` calculates back from the hook to the whole thing. Such a list is called **intrusive**, because it "intrudes" into the structure.

Now the device from the beginning:

```c file=tasks.c flags="-Wshadow -Wconversion"
#include <stdio.h>
#include "list.h"

struct task {
    const char *name;
    int wakeups;
    struct link hook;           /* in the list ready or waiting */
};

static struct link ready;
static struct link waiting;

static void show(const char *title, const struct link *list)
{
    printf("%s:", title);
    for (const struct link *l = list->next; l != list; l = l->next) {
        const struct task *t = container_of(l, const struct task, hook);

        printf(" %s", t->name);
    }
    printf("\n");
}

/* Somebody has reported something for this task. */
static void wake_up(struct task *t)
{
    t->wakeups++;
    list_remove(&t->hook);
    list_push_back(&ready, &t->hook);
}

int main(void)
{
    struct task sensor = {.name = "sensor"};
    struct task pump = {.name = "pump"};
    struct task radio = {.name = "radio"};

    list_begin(&ready);
    list_begin(&waiting);
    list_push_back(&ready, &sensor.hook);
    list_push_back(&waiting, &pump.hook);
    list_push_back(&waiting, &radio.hook);
    show("ready  ", &ready);
    show("waiting", &waiting);

    wake_up(&radio);
    show("ready  ", &ready);
    show("waiting", &waiting);

    wake_up(&pump);
    printf("%s\n", list_is_empty(&waiting) ? "nobody waits" : "somebody waits");
    return 0;
}
```

```output for=tasks.c
ready  : sensor
waiting: pump radio
ready  : sensor radio
waiting: pump
nobody waits
```

There is no `malloc` in the whole program. The tasks are ordinary variables, and the lists only connect them. `wake_up` works for a task that waits, and also for one that is already ready: then it only moves to the end.

The loop has another condition than before. It does not end at `NULL`, but when it comes back to the sentinel: `l != list`.

### Several hooks

A thing can have more than one hook, and then be in several lists at the same time. A book is in the list of all books, and perhaps also in the list of the lent ones:

```c
struct book {
    const char *title;
    struct link all;            /* hook for the list of all books */
    struct link lent;           /* hook for the list of the lent ones */
};
```

If the book comes back, `list_remove(&b->lent)` takes it out of one list, and it remains in the other. With a list that copies the values into its own nodes, the book would exist twice, and one of the two would soon be out of date.

```quiz
Q: One and the same task should be in the list `ready` and in the list `important`. What does it need?
- [ ] nothing, one hook is enough for both :: Then, inserting it into the second list would overwrite its neighbours in the first one, and both rings would be broken.
- [x] a hook of its own for each list :: Yes. Each hook is in at most one ring.
- [ ] a copy of the task for the second list :: Changes to one copy would not appear in the other.
why: One hook, one ring.
```

## What does what cost? [Core]

| Operation | Array | Singly linked | Ring, doubly linked |
|---|---|---|---|
| insert in front | O(n) | O(1) | O(1) |
| append | amortised O(1) | O(1) with `end` | O(1) |
| remove, if you hold the thing in your hand | O(n), or O(1) without order | O(n) | **O(1)** |
| take out the last one | O(1) | O(n) | O(1) |
| append a whole list with m elements | O(m) | O(1) with `end` | O(1) |
| walk through | O(n), fast | O(n) | O(n) |
| pointers for each thing | - | 1 | 2 |

The third line is the reason for this list. It is the one that you need whenever things *change their place*: tasks in an operating system, connections in a server, timers, pages in a cache.

::: fun-fact A list decides which C the Linux kernel uses
For thirty years, the Linux kernel was written in C89, with some extensions of GCC. One of the rules of this old C is that a loop variable must be declared at the beginning of the block, so *before* the loop. The kernel has a macro for walking through its lists, `list_for_each_entry`. It contains a `for` loop, and its loop variable had to be declared before it, too.

In February 2022, the developer Jakob Koschel examined the code around these lists. He found places at which this variable was still used *after* the loop. In a ring, this is dangerous. If the loop was left with `break`, the variable points to the element that was found. But if the loop went through to the end, it points to the sentinel, and `container_of` calculates the address of a thing that does not exist. One of these mistakes was in the part for USB devices.

People discussed how one could make this impossible. Linus Torvalds remarked that the cause was the old rule: if one could declare the variable *in* the `for`, nobody could use it after the loop. But for this, one needs C99 or newer. So why not simply change to it? Another developer suggested going directly to C11. Torvalds agreed, and in the same spring, with version 5.18, the kernel changed to C11. So a mistake with a linked list was the reason why the kernel left C89 after thirty years.
:::

## Removing while walking [Core]

If you take the current node out of the list during the loop, `l->next` is no longer the old successor. With our `list_remove`, `l->next` is then `l` itself, and the loop never ends. So remember the successor *before*:

```c file=expired.c flags="-Wshadow -Wconversion"
#include <stdio.h>
#include <stdlib.h>
#include "list.h"

struct timer {
    int seconds_left;
    struct link hook;
};

/* One second passes. Timers that have run out are removed and freed. */
static int tick(struct link *timers)
{
    int expired = 0;

    for (struct link *l = timers->next, *next; l != timers; l = next) {
        struct timer *t = container_of(l, struct timer, hook);

        next = l->next;
        t->seconds_left--;
        if (t->seconds_left <= 0) {
            list_remove(l);
            free(t);
            expired++;
        }
    }
    return expired;
}

int main(void)
{
    const int seconds[] = {2, 1, 3, 2};
    struct link timers;

    list_begin(&timers);
    for (int i = 0; i < 4; i++) {
        struct timer *t = malloc(sizeof *t);

        if (t == NULL) {
            break;                      /* the loop below frees the others */
        }
        t->seconds_left = seconds[i];
        list_push_back(&timers, &t->hook);
    }
    for (int second = 1; !list_is_empty(&timers); second++) {
        printf("second %d: %d expired\n", second, tick(&timers));
    }
    return 0;
}
```

```output for=expired.c
second 1: 1 expired
second 2: 2 expired
second 3: 1 expired
```

`next` is fetched at the beginning of each round, before anything can happen to `l`. That is enough as long as only the *current* element is removed. If the loop calls a function that may also remove *others*, even the remembered successor can be gone. Then a common way out is: take the first element out of the list, deal with it, and begin again with the new first one, until the list is empty.

::: in-firmware Lists and interrupts
In firmware, such lists are often used by the main program and by interrupt functions. Then the four assignments of an insertion are a critical section. If an interrupt comes between the third one and the fourth one, it finds a ring that is only half closed: forwards, the new link is there, and backwards, it is missing. So switch interrupts off for these few instructions, as in [Inline assembly](13-16-inline-assembly.md). Because every operation is O(1), this time is short, and it is always the same. With an operation that walks through the list, this would not be so.

FreeRTOS and Zephyr, two well-known operating systems for chips, manage their tasks with exactly such rings.
:::

## Mistakes everyone makes [Core]

::: mistake Freeing without removing
```c file=ghost.c broken
#include <stdio.h>
#include <stdlib.h>
#include "list.h"

struct item {
    int value;
    struct link hook;
};

int main(void)
{
    struct link list;
    struct item last = {.value = 2};
    struct item *first = malloc(sizeof *first);

    if (first == NULL) {
        return 1;
    }
    first->value = 1;
    list_begin(&list);
    list_push_back(&list, &first->hook);
    list_push_back(&list, &last.hook);

    free(first);                        /* BROKEN - do not copy */
    list_remove(&last.hook);
    printf("%d\n", list_is_empty(&list));
    return 0;
}
```

```output for=ghost.c tool=sanitizer match="heap-use-after-free" lines=2-3
[...]
==556==ERROR: AddressSanitizer: heap-use-after-free on address 0x7ac72ede0048 at pc 0x57ebb201e7c1 bp 0x7ffcbb8d98b0 sp 0x7ffcbb8d98a0
WRITE of size 8 at 0x7ac72ede0048 thread T0
[...]
```

**What you see:** the crash comes in `list_remove`, for a completely different element.

**Why:** the neighbour of `last` was freed, but it is still in the ring. Removing `last` writes into the freed memory.

**How to avoid it:** whoever frees a thing takes it out of *all* lists first, each time `list_remove` before `free`. A function `item_destroy` that does both is a good idea.
:::

::: mistake Inserting the same hook twice
**What you see:** walking through the list never ends, or elements have disappeared.

**Why:** the second insertion overwrites `next` and `prev` of the hook. The old neighbours still point to it, but it no longer points to them.

**How to avoid it:** a thing that may already be in a list is removed first, as in `wake_up`. For this, `list_remove` leaves the hook as a ring of its own, and every new hook begins with `list_begin(&t->hook)`. Then `list_remove` is allowed at any time, even if the hook is in no list. (In `tasks.c`, this was not necessary, because each task was put into a list at once.)
:::

Some shorter ones:

- **`l != NULL` as the condition.** In a ring, there is no `NULL`. The loop runs for ever, and visits the sentinel as if it were a thing.
- **`container_of` for the sentinel.** The sentinel is not inside of a thing. The result is an address in the middle of something else.
- **The wrong hook in `container_of`.** With two hooks, the compiler does not notice it.
- **Copying a structure with a hook.** The copy points to the neighbours, but they do not know it. Call `list_begin` for the hook of the copy.

::: tip A test that finds broken rings
Write a function that walks through the ring and checks for each link: `l->next->prev == l`. In a debug build, call it with `assert` after each change. Most mistakes then show at the place where they are made, and not a thousand lines later.
:::

::: wondering
**Why does the kernel not create a node for each entry?** Because of `malloc`. Then, putting something into a list could *fail*, if there is no memory. In the middle of an interrupt, this would be fatal. With a hook, it can never fail.

**Isn't it ugly that a task knows about lists?** It is a price. The type must have a hook for each list in which it is to be. If you cannot change a type, for example because it belongs to somebody else's library, you need a list with nodes of its own.

**Do two pointers for each element cost much?** 16 bytes on a PC, 8 on a Cortex-M. For large things such as tasks, this is nothing. For a list of single numbers, an array is right anyway.
:::

## Sorting into a ring, and cutting it [Deeper]

Inserting at the right place needs a walk, but no special cases. One looks for the first one that is larger. If there is none, the loop ends at the sentinel, and "in front of the sentinel" is the end of the list, just as it should be:

```c
static void insert_sorted(struct link *list, struct item *new_item)
{
    struct link *l = list->next;

    while (l != list && container_of(l, struct item, hook)->value <= new_item->value) {
        l = l->next;
    }
    link_between(&new_item->hook, l->prev, l);
}
```

With `<=`, a new element is placed *behind* equal ones, so the order of arrival is kept.

A whole ring can be hung behind another one with four assignments, however long both are. The kernel calls this *splice*. The first link of the second ring is hung behind the last one of the first ring. The last link of the second ring is connected with the first sentinel, so that the large ring is closed. After that, the second list is empty:

```c
static void list_append_all(struct link *list, struct link *other)
{
    if (list_is_empty(other)) {
        return;
    }
    list->prev->next = other->next;
    other->next->prev = list->prev;
    other->prev->next = list;
    list->prev = other->prev;
    list_begin(other);
}
```

## Saving one of the two pointers [Expert]

Two old tricks that you may come across:

- **XOR lists.** Each node stores only one number: the address of the predecessor XOR that of the successor. If you come from one side, you can calculate the other one. This halves the memory for pointers, but debuggers and tools such as Valgrind cannot follow such "pointers", and one can no longer remove a node without knowing one of its neighbours. Today, it is hardly worth it.
- **`hlist`.** The Linux kernel has a second kind of list for cases in which there are thousands of lists, most of them empty. (You will meet such a case with the hash table.) There, the head should be as small as possible. The head has only one pointer. Each node has `next` and, in place of `prev`, the *address of the arrow* that points to it (`struct node **`). You know this idea from the last chapter. So a node can still be removed in O(1).

One remark about `container_of`: it calculates backwards from a member to the structure around it. Experts disagree on whether the text of the standard allows that in every case. In practice, all large compilers support it, and the Linux kernel relies on it everywhere.

## Exercises [Core]

Save your answers in `my-work/14-04/`, and check them from there with
`python3 ../../tools/try.py 14-04 1`. You need the file `list.h` for all of them. Copy it from
`code/14-04-doubly-linked-and-intrusive-lists/` into your folder.

::: exercise 1 Predict, then go backwards
What does this program print?

```c file=ex1-start.c
#include <stdio.h>
#include "list.h"

struct item {
    char name;
    struct link hook;
};

int main(void)
{
    struct item a = {.name = 'a'};
    struct item b = {.name = 'b'};
    struct item c = {.name = 'c'};
    struct link list;

    list_begin(&list);
    list_push_back(&list, &a.hook);
    list_push_front(&list, &b.hook);
    list_push_back(&list, &c.hook);
    list_remove(&a.hook);
    list_push_front(&list, &a.hook);
    for (struct link *l = list.next; l != &list; l = l->next) {
        printf("%c", container_of(l, struct item, hook)->name);
    }
    printf("\n");
    return 0;
}
```

```output for=ex1-start.c predict
abc
```

Change only the `for` line, so that the list is printed from the back to the front: `cba`. Save it as `ex1.c`.

::: hint
Write down the row after each line: a, then ba, then ...
:::

::: solution
```c file=ex1.c flags="-Wshadow -Wconversion"
#include <stdio.h>
#include "list.h"

struct item {
    char name;
    struct link hook;
};

int main(void)
{
    struct item a = {.name = 'a'};
    struct item b = {.name = 'b'};
    struct item c = {.name = 'c'};
    struct link list;

    list_begin(&list);
    list_push_back(&list, &a.hook);
    list_push_front(&list, &b.hook);
    list_push_back(&list, &c.hook);
    list_remove(&a.hook);
    list_push_front(&list, &a.hook);
    for (struct link *l = list.prev; l != &list; l = l->prev) {
        printf("%c", container_of(l, struct item, hook)->name);
    }
    printf("\n");
    return 0;
}
```

```output for=ex1.c
cba
```

a, ba, bac, bc, abc. A ring can be walked in both directions with the same loop.
:::
:::

::: exercise 2 Count and check
Complete the two functions. `list_length` counts the things in the list, so without the sentinel. `list_is_intact` returns `true` if for every link in the ring, also for the sentinel, the successor points back to it. Save it as `ex2.c`.

```c file=ex2-starter.c starter
#include <stdio.h>
#include "list.h"

static int list_length(const struct link *list)
{
    /* your code here */
    (void)list;
    return -1;
}

static bool list_is_intact(const struct link *list)
{
    /* your code here */
    (void)list;
    return true;
}

int main(void)
{
    struct link list;
    struct link a;
    struct link b;

    list_begin(&list);
    printf("%d %d\n", list_length(&list), list_is_intact(&list));
    list_push_back(&list, &a);
    list_push_back(&list, &b);
    printf("%d %d\n", list_length(&list), list_is_intact(&list));
    b.prev = &list;
    printf("%d %d\n", list_length(&list), list_is_intact(&list));
    return 0;
}
```

It should print `0 1`, `2 1` and `2 0`.

::: hint
For the second one, begin at the sentinel and check it as well. A `do ... while` fits.
:::

::: solution
```c file=ex2.c flags="-Wshadow -Wconversion"
#include <stdio.h>
#include "list.h"

static int list_length(const struct link *list)
{
    int length = 0;

    for (const struct link *l = list->next; l != list; l = l->next) {
        length++;
    }
    return length;
}

static bool list_is_intact(const struct link *list)
{
    const struct link *l = list;

    do {
        if (l->next->prev != l) {
            return false;
        }
        l = l->next;
    } while (l != list);
    return true;
}

int main(void)
{
    struct link list;
    struct link a;
    struct link b;

    list_begin(&list);
    printf("%d %d\n", list_length(&list), list_is_intact(&list));
    list_push_back(&list, &a);
    list_push_back(&list, &b);
    printf("%d %d\n", list_length(&list), list_is_intact(&list));
    b.prev = &list;
    printf("%d %d\n", list_length(&list), list_is_intact(&list));
    return 0;
}
```

```output for=ex2.c
0 1
2 1
2 0
```

In the last line, walking forwards still works, so the length is right. Only the check notices that the way back is broken. Without it, the mistake would show much later, at a removal.
:::
:::

::: exercise 3 The loop that never ends
This program should remove all things with an even number. But it does not end. Repair `remove_even`. Save it as `ex3.c`.

```c file=ex3-starter.c starter timeout=2
#include <stdio.h>
#include "list.h"

struct item {
    int value;
    struct link hook;
};

static void remove_even(struct link *list)
{
    for (struct link *l = list->next; l != list; l = l->next) {
        if (container_of(l, struct item, hook)->value % 2 == 0) {
            list_remove(l);
        }
    }
}

int main(void)
{
    struct item items[6];
    struct link list;

    list_begin(&list);
    for (int i = 0; i < 6; i++) {
        items[i].value = i + 1;
        list_push_back(&list, &items[i].hook);
    }
    remove_even(&list);
    for (struct link *l = list.next; l != &list; l = l->next) {
        printf("%d ", container_of(l, struct item, hook)->value);
    }
    printf("\n");
    return 0;
}
```

It should print `1 3 5 `.

::: hint
Where does `l->next` point after `list_remove(l)`? Look into `list.h`.
:::

::: solution
```c file=ex3.c flags="-Wshadow -Wconversion"
#include <stdio.h>
#include "list.h"

struct item {
    int value;
    struct link hook;
};

static void remove_even(struct link *list)
{
    for (struct link *l = list->next, *next; l != list; l = next) {
        next = l->next;
        if (container_of(l, struct item, hook)->value % 2 == 0) {
            list_remove(l);
        }
    }
}

int main(void)
{
    struct item items[6];
    struct link list;

    list_begin(&list);
    for (int i = 0; i < 6; i++) {
        items[i].value = i + 1;
        list_push_back(&list, &items[i].hook);
    }
    remove_even(&list);
    for (struct link *l = list.next; l != &list; l = l->next) {
        printf("%d ", container_of(l, struct item, hook)->value);
    }
    printf("\n");
    return 0;
}
```

```output for=ex3.c
1 3 5
```

After the removal, the link is a ring of its own, so `l->next` is `l` again. It is good that it stands still at this place: with a list that leaves the old pointers, the mistake would be there as well, but it would show only sometimes.
:::
:::

::: exercise 4 From an empty file
A cache remembers the last pages that somebody has visited, but at most three. If a fourth one comes, the page that was *not used for the longest time* is thrown out. This rule is called **LRU** (*least recently used*).

Write `ex4.c`. The pages lie in an array of three structures, each with a name (at most 20 characters) and a hook. The list is in the order of use, the last used one in front. For each word of the input, the program prints `hit` if the page is in the cache (then it moves to the front), and otherwise `miss`, and if another one had to go, also `, out: NAME`. At the end, it prints the cache from front to back. For the input `a b c a d b`, it prints

```
miss
miss
miss
hit
miss, out: b
miss, out: c
b d a
```

::: hint
Use two lists: `used` and `unused`. At the beginning, all three structures are in `unused`.
:::

::: hint
On a miss: take a structure from `unused`, or if this list is empty, the *last* one from `used`. Its hook is `used.prev`.
:::

::: solution
```c file=ex4.c flags="-Wshadow -Wconversion" input="a b c a d b\n"
#include <stdio.h>
#include <string.h>
#include "list.h"

enum { PAGES = 3 };

struct page {
    char name[21];
    struct link hook;
};

static struct page *find(const struct link *used, const char *name)
{
    for (struct link *l = used->next; l != used; l = l->next) {
        struct page *p = container_of(l, struct page, hook);

        if (strcmp(p->name, name) == 0) {
            return p;
        }
    }
    return NULL;
}

int main(void)
{
    static struct page pages[PAGES];
    struct link used;
    struct link unused;
    char name[21] = "";

    list_begin(&used);
    list_begin(&unused);
    for (int i = 0; i < PAGES; i++) {
        list_push_back(&unused, &pages[i].hook);
    }
    while (scanf("%20s", name) == 1) {
        struct page *p = find(&used, name);

        if (p != NULL) {
            printf("hit\n");
        } else if (!list_is_empty(&unused)) {
            p = container_of(unused.next, struct page, hook);
            printf("miss\n");
        } else {
            p = container_of(used.prev, struct page, hook);
            printf("miss, out: %s\n", p->name);
        }
        strcpy(p->name, name);
        list_remove(&p->hook);
        list_push_front(&used, &p->hook);
    }
    for (struct link *l = used.next; l != &used; l = l->next) {
        printf("%s%s", container_of(l, struct page, hook)->name, l->next != &used ? " " : "\n");
    }
    return 0;
}
```

```output for=ex4.c
a b c a d b
miss
miss
miss
hit
miss, out: b
miss, out: c
b d a
```

```output for=ex4.c input="x x y\n"
x x y
miss
hit
miss
y x
```

In all three cases, the end is the same: take it out of its list, and put it in front. In a real cache, a hash table finds the page in O(1), and this list decides in O(1) who has to go. The two together are one of the most used combinations of all.
:::
:::

::: challenge 5 A tiny operating system
Write `ex5.c`, which simulates tasks with importance. There are three lists of ready tasks, for the levels 0 (highest) to 2, and one list of sleeping ones. The input consists of commands:

| Command | Does |
|---|---|
| `new NAME LEVEL` | a new task (at most 8, names up to 10 characters), ready at the end of its level |
| `run` | the first task of the highest level that is not empty runs for one step, and then goes to the end of its level. Prints its name, or `idle`. |
| `sleep NAME N` | the task sleeps until `run` was called N more times. N is at least 1. With 1, it is ready again at the very next `run`. |

At each `run`, first all sleeping tasks get one step closer to waking up. Those that have reached 0 are ready again, at the end of their level, in the order in which they fell asleep. Only then is somebody chosen. For the input

```
new radio 0
new pump 1
new log 1
run
sleep radio 3
run
run
run
```

it prints `radio`, `pump`, `log`, `radio`. Unknown names after `sleep` are ignored.

::: hint
Each task needs only one hook, because at any moment, it is in exactly one of the four lists.
:::

::: hint
For waking up, you need the loop with a remembered successor, because the current task leaves the list.
:::

::: solution
```c file=ex5.c flags="-Wshadow -Wconversion" input="new radio 0\nnew pump 1\nnew log 1\nrun\nsleep radio 3\nrun\nrun\nrun\n"
#include <stdio.h>
#include <string.h>
#include "list.h"

enum { LEVELS = 3, TASKS = 8 };

struct task {
    char name[11];
    int level;
    int sleep_left;
    struct link hook;           /* in ready[level] or in sleeping */
};

static struct link ready[LEVELS];
static struct link sleeping;

static void make_ready(struct task *t)
{
    list_remove(&t->hook);
    list_push_back(&ready[t->level], &t->hook);
}

static void run(void)
{
    for (struct link *l = sleeping.next, *next; l != &sleeping; l = next) {
        struct task *t = container_of(l, struct task, hook);

        next = l->next;
        t->sleep_left--;
        if (t->sleep_left == 0) {
            make_ready(t);
        }
    }
    for (int level = 0; level < LEVELS; level++) {
        if (!list_is_empty(&ready[level])) {
            struct task *t = container_of(ready[level].next, struct task, hook);

            printf("%s\n", t->name);
            make_ready(t);
            return;
        }
    }
    printf("idle\n");
}

int main(void)
{
    static struct task tasks[TASKS];
    int count = 0;
    char line[80] = "";

    list_begin(&sleeping);
    for (int level = 0; level < LEVELS; level++) {
        list_begin(&ready[level]);
    }
    while (fgets(line, sizeof line, stdin) != NULL) {
        char name[11] = "";
        int number = 0;

        if (sscanf(line, "new %10s %d", name, &number) == 2) {
            if (count < TASKS && number >= 0 && number < LEVELS) {
                struct task *t = &tasks[count];

                strcpy(t->name, name);
                t->level = number;
                list_begin(&t->hook);
                make_ready(t);
                count++;
            }
        } else if (sscanf(line, "sleep %10s %d", name, &number) == 2) {
            for (int i = 0; i < count; i++) {
                if (strcmp(tasks[i].name, name) == 0 && number > 0) {
                    tasks[i].sleep_left = number;
                    list_remove(&tasks[i].hook);
                    list_push_back(&sleeping, &tasks[i].hook);
                }
            }
        } else if (strncmp(line, "run", 3) == 0) {
            run();
        }
    }
    return 0;
}
```

```output for=ex5.c
new radio 0
new pump 1
new log 1
run
radio
sleep radio 3
run
pump
run
log
run
radio
```

```output for=ex5.c input="run\nnew a 2\nsleep a 2\nrun\nrun\nrun\n"
run
idle
new a 2
sleep a 2
run
idle
run
a
run
a
```

`pump` and `log` have the same level and take turns, because each one goes to the end of the list after its step. This is called *round robin*. You will build a real scheduler in Part 19, and its lists will look like these.
:::
:::

## Quiz [Core]

```quiz
Q: What is the advantage of the sentinel?
- [ ] It makes the list faster to walk through :: The number of steps is the same.
- [x] Every node has two neighbours, so no operation needs a special case :: Yes. Not even the empty list is special.
- [ ] It stores the length of the list :: It contains nothing except the two pointers.
why: No null pointers, no `if`.

Q: How does a loop over the ring end?
- [ ] with `l != NULL` :: There is no null pointer in a ring.
- [ ] with `l->next != NULL` :: The same problem.
- [x] with `l != list` :: Yes. As soon as one is back at the sentinel.
why: The sentinel is the beginning and the end.

Q: What does "intrusive" mean?
- [x] The pointers of the list are a member of the thing itself :: Yes. So the list needs no memory of its own.
- [ ] The list may change the values :: It does not even know them.
- [ ] Interrupts can disturb it :: This can happen to any list.
why: The hook is part of the thing.

Q: You free a thing. What must happen before?
- [ ] nothing, `free` takes it out of all lists :: `free` knows nothing about lists.
- [ ] its hook must be set to `NULL` :: Then the neighbours still point to it.
- [x] it must be removed from every list in which it is :: Yes. Otherwise, the neighbours point to freed memory.
why: The neighbours have to learn that it is gone.

Q: When is an ordinary array better than this list?
- [ ] if things often change from one group to another :: This is the strength of the list.
- [x] if one mostly walks through all elements, and they are small :: Yes. The array lies in one piece, and needs no pointers.
- [ ] if other parts keep the addresses of the elements :: In a growing array, they would become invalid.
why: The list pays with two pointers for each element, and with slower walking.
```

## Summary [Core]

::: summary
- With an arrow in each direction, a node can be removed in O(1), if one holds it in one's hand.
- As a ring with a sentinel, the list needs no special cases and no null pointers.
- An intrusive list has its hook in the thing itself. It needs no `malloc`, so putting something in can never fail.
- One hook for each list in which a thing can be at the same time.
- Remember the successor before you remove during a walk. Remove before you free.

| To do this | Write this |
|---|---|
| empty list | `list->next = list->prev = list;` |
| walk through | `for (l = list->next; l != list; l = l->next)` |
| walk with removals | `for (l = list->next; l != list; l = next) { next = l->next; ... }` |
| from the hook to the thing | `container_of(l, struct task, hook)` |
| remove | `n->prev->next = n->next; n->next->prev = n->prev;` |
| check | `l->next->prev == l` for every link |
:::

In the last exercise, tasks were put in at the back and taken out at the front. "First come, first served" is a rule that occurs everywhere, and so is its opposite, "last in, first out". Both have names of their own, and they are the subject of the next chapter.
