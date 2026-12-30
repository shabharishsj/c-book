# Linked list

In 1998, the language Java got a collection of ready-made ways of storing data. Joshua Bloch designed and wrote large parts of it. One of these ways was a list with the name `LinkedList`: each element lies somewhere in memory, and knows where its neighbours are. Millions of programmers learned at school that this is the right list whenever one often inserts something in the middle.

In April 2015, somebody on Twitter wondered who really uses this `LinkedList`. Bloch himself answered: "Does anyone actually use LinkedList? I wrote it, and I never use it."

He did not give a reason there. How can that be? Inserting into a linked list is O(1), and into an array O(n). So the list should win. This chapter shows how a linked list is built, why it is still slower most of the time, and the few places where nothing else will do.

::: goals
- Build a linked list, go through it, and free it
- Insert and remove at each place, without special cases
- Say what each operation really costs
- Decide between an array and a list
:::

## Nodes that know their successor [Core]

You met the idea in [Hiding the details](08-08-hiding-the-details.md). Each element lies in a piece of memory of its own, together with the address of the next one. Such a piece is called a **node**:

```c
struct node {
    int value;
    struct node *next;          /* NULL in the last one */
};
```

The list itself is only a pointer to the first node, the **head**. An empty list is a null pointer.

```memory-diagram title="A list with three nodes"
# The nodes may lie anywhere in memory, in any order
[main]
head | 1000 | 5200 -> first.value
[first]
value | 5200 | 10
next | 5208 | 4080 -> second.value
[second]
value | 4080 | 20
next | 4088 | 6320 -> third.value
[third]
value | 6320 | 30
next | 6328 | NULL
```

Look at the addresses. 5200, 4080, 6320: there is no order in them. The order of the list is only in the arrows.

### In front: the simplest insertion

```c file=front.c flags="-Wshadow -Wconversion"
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

struct node {
    int value;
    struct node *next;
};

/* Puts a new node in front. false if there is no memory. */
static bool push_front(struct node **head, int value)
{
    struct node *n = malloc(sizeof *n);

    if (n == NULL) {
        return false;
    }
    n->value = value;
    n->next = *head;
    *head = n;
    return true;
}

static void free_all(struct node **head)
{
    while (*head != NULL) {
        struct node *next = (*head)->next;

        free(*head);
        *head = next;
    }
}

int main(void)
{
    struct node *head = NULL;

    for (int i = 1; i <= 4; i++) {
        if (!push_front(&head, i * 10)) {
            free_all(&head);
            return 1;
        }
    }
    for (const struct node *n = head; n != NULL; n = n->next) {
        printf("%d ", n->value);
    }
    printf("\n");
    free_all(&head);
    return 0;
}
```

```output for=front.c
40 30 20 10
```

The numbers come out in the opposite order, because each one was put in front of the others.

The function has to change `head`, a variable of `main`. `head` is a pointer, so the function needs the address of a pointer: `struct node **`. You know this from [Pointers to pointers](06-06-pointers-to-pointers.md). Now look at the two lines in the middle, and at their order:

1. `n->next = *head;` The new node points to the old first one.
2. `*head = n;` The list now begins with the new node.

The other way round, the old address would already be overwritten in the first step, and the rest of the list would be lost for ever.

`free_all` also has an order that matters. First remember `next`, then free. After `free`, one must not look into the node any more.

## Inserting and removing in the middle [Core]

To insert something *after* a node, two assignments are enough. No other node is touched:

```c
new_node->next = n->next;
n->next = new_node;
```

Removing is harder. If the node `x` is to go, the node *before* it must get a new `next`. But a node does not know who stands before it. And if `x` is the first one, there is no node before it: then `head` has to change. Many people therefore write two cases, and one of them often contains a mistake.

There is a way without any special case. Do not walk with a pointer to the *nodes*, but with a pointer to the *arrow* that you may have to change. The first arrow is `head`, and all the others are the `next` of some node. For the program, there is no difference between them, because each one is a variable of the type `struct node *`:

```c file=remove.c flags="-Wshadow -Wconversion"
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

struct node {
    int value;
    struct node *next;
};

/* Inserts so that the list stays sorted. */
static bool insert_sorted(struct node **head, int value)
{
    struct node **arrow = head;

    while (*arrow != NULL && (*arrow)->value < value) {
        arrow = &(*arrow)->next;
    }

    struct node *n = malloc(sizeof *n);

    if (n == NULL) {
        return false;
    }
    n->value = value;
    n->next = *arrow;
    *arrow = n;
    return true;
}

/* Removes the first node with this value. false if there is none. */
static bool remove_value(struct node **head, int value)
{
    struct node **arrow = head;

    while (*arrow != NULL && (*arrow)->value != value) {
        arrow = &(*arrow)->next;
    }
    if (*arrow == NULL) {
        return false;
    }

    struct node *gone = *arrow;

    *arrow = gone->next;
    free(gone);
    return true;
}

static void show(const struct node *head)
{
    for (const struct node *n = head; n != NULL; n = n->next) {
        printf("%d ", n->value);
    }
    printf("\n");
}

int main(void)
{
    const int values[] = {30, 10, 20, 40};
    struct node *head = NULL;

    for (int i = 0; i < 4; i++) {
        if (!insert_sorted(&head, values[i])) {
            return 1;
        }
    }
    show(head);
    printf("%d\n", remove_value(&head, 10));
    printf("%d\n", remove_value(&head, 30));
    printf("%d\n", remove_value(&head, 99));
    show(head);
    while (head != NULL) {
        remove_value(&head, head->value);
    }
    return 0;
}
```

```output for=remove.c
10 20 30 40
1
1
0
20 40
```

The 10 was the first one, the 30 was in the middle. The function treats both in the same way.

The most important line is `arrow = &(*arrow)->next;`. Read it from the inside outwards: `*arrow` is the node at which the arrow ends. `(*arrow)->next` is the pointer in this node, so the next arrow. And `&` takes its *address*, the place where this pointer is stored. So `arrow` moves on to the next arrow, and not to the next node.

Take `remove_value` apart, with the list 10, 20, 30, 40 and the value 30:

| Moment | `arrow` contains the address of | `*arrow` points to |
|---|---|---|
| at the beginning | `head` | 10 |
| after one round | the `next` in 10 | 20 |
| after two rounds | the `next` in 20 | 30, so stop |
| `*arrow = gone->next;` | the `next` in 20 | 40 |

In the last line, the arrow that started in 20 is bent: it now jumps over 30 and ends at 40. If the *first* node had to go, `arrow` would still be the address of `head`, and `head` would be bent. That is the whole trick.

`insert_sorted` walks in the same way. It stops at the first arrow that leads to a value that is not smaller, or at the last arrow, which is `NULL`. There, the new node is put in between: it takes over the old end of the arrow (`n->next = *arrow`), and then the arrow is bent to the new node (`*arrow = n`). (At the end of `main`, the first node is removed again and again, until the list is empty.)

::: mental-model A treasure hunt
A linked list is a treasure hunt with notes. On each note, there is a number and the place of the next note. In your hand, you have the place of the first one.

To insert a note, you write a new one and change the text of a single other one. All the others stay where they are. But if you want the tenth note, you have to go to nine others first.

`arrow` is the *line on the paper* on which the next place is written, and not the note itself. The very first line is in your hand.

**Where this breaks down:** a note that has been thrown away can still be found in the bin and read. If you follow an arrow to a node that has been freed, anything can happen.
:::

```quiz
Q: What is the type of `arrow = &(*arrow)->next`, and why?
- [ ] `struct node *`, the next node :: That would be `(*arrow)->next`, without the `&`.
- [x] `struct node **`, the address of the pointer that leads to the next node :: Yes. So one can change this pointer later.
- [ ] `int *`, the next value :: The value does not occur in it.
why: One remembers the place where the address is stored, and not only the address.
```

## The end of the list [Core]

Appending *behind* the last node is O(n) if one has to walk there each time. So one remembers a second arrow: the place where the next node has to be entered. This gives a small structure:

```c file=queue-like.c flags="-Wshadow -Wconversion"
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

struct node {
    int value;
    struct node *next;
};

struct list {
    struct node *head;
    struct node **end;          /* the arrow that is NULL: head, or the last next */
};

static void list_begin(struct list *l)
{
    l->head = NULL;
    l->end = &l->head;
}

static bool append(struct list *l, int value)
{
    struct node *n = malloc(sizeof *n);

    if (n == NULL) {
        return false;
    }
    n->value = value;
    n->next = NULL;
    *l->end = n;
    l->end = &n->next;
    return true;
}

static void free_all(struct list *l)
{
    struct node *n = l->head;

    while (n != NULL) {
        struct node *next = n->next;

        free(n);
        n = next;
    }
    list_begin(l);
}

int main(void)
{
    struct list l;

    list_begin(&l);
    for (int i = 1; i <= 5; i++) {
        if (!append(&l, i)) {
            free_all(&l);
            return 1;
        }
    }
    for (const struct node *n = l.head; n != NULL; n = n->next) {
        printf("%d ", n->value);
    }
    printf("\n");
    free_all(&l);
    return 0;
}
```

```output for=queue-like.c
1 2 3 4 5
```

`end` is always the address of the one arrow that is still `NULL`:

| After | the arrow that is `NULL` | `end` |
|---|---|---|
| `list_begin` | `head` | address of `head` |
| the first `append` | `next` in node 1 | address of this `next` |
| the second `append` | `next` in node 2 | address of this `next` |

`*l->end = n;` writes the address of the new node into this arrow. `l->end = &n->next;` then remembers the new last arrow. Again, there is no special case for the empty list.

Two warnings. If the *last* node is removed, `end` has to be set to the arrow before it, otherwise it points into freed memory. And in an empty list, `end` points into the structure itself. So one must not copy such a structure with `struct list copy = l;`: in the copy, `end` would still point to the `head` of the original.

## What does it really cost? [Core]

| Operation | Linked list | Dynamic array |
|---|---|---|
| insert or remove at the front | O(1) | O(n) |
| append at the end | O(1) with `end` | amortised O(1) |
| insert at an arrow that you *already have* | O(1) | O(n) |
| get to element number i | O(n) | O(1) |
| search a value | O(n) | O(n), or O(log n) if sorted |
| memory for one `int` (64-bit PC) | about 32 bytes | 4 bytes, at most 8 with empty places |

Look at the third line. "Insert in the middle is O(1)" is only true if you *are* already in the middle. Mostly, you must first find the place, and that is O(n) in both cases. In the array, moving the rest comes on top. In the list, there is the walking.

And walking through a list is slower than walking through an array. This program adds up a million numbers, once from an array and once from a list whose nodes lie mixed up in memory:

```c file=walk.c varying-output flags="-Wshadow -Wconversion" timeout=30
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

enum { N = 1000000 };

struct node {
    int value;
    struct node *next;
};

static double ms_since(clock_t start)
{
    return 1000.0 * (double)(clock() - start) / CLOCKS_PER_SEC;
}

int main(void)
{
    int *array = malloc(N * sizeof *array);
    struct node *nodes = malloc(N * sizeof *nodes);

    if (array == NULL || nodes == NULL) {
        free(array);
        free(nodes);
        return 1;
    }
    for (int i = 0; i < N; i++) {
        /* 7919 and N have no common divisor, so each place comes once */
        int here = (int)((long long)i * 7919 % N);
        int next = (int)((long long)(i + 1) * 7919 % N);

        array[i] = 1;
        nodes[here].value = 1;
        nodes[here].next = i + 1 < N ? &nodes[next] : NULL;
    }

    long long sum = 0;
    clock_t start = clock();

    for (int i = 0; i < N; i++) {
        sum += array[i];
    }
    printf("array: %6.2f ms\n", ms_since(start));

    start = clock();
    for (const struct node *n = &nodes[0]; n != NULL; n = n->next) {
        sum += n->value;
    }
    printf("list:  %6.2f ms\n", ms_since(start));
    printf("%lld\n", sum);
    free(array);
    free(nodes);
    return 0;
}
```

```output for=walk.c
array:   0.71 ms
list:    5.02 ms
2000000
```

Both are O(n), and both add a million numbers. Your numbers will be different, but the array wins clearly, because of the cache. The elements of an array lie next to each other, so the processor fetches the next ones in advance. With a list, it learns the address of the next node only when the current one has arrived. (If many nodes come from `malloc` one directly after the other, they often lie nearly in order, and the difference is smaller. After many insertions and removals, they are mixed up as in this test.)

Now Bloch's answer can be understood. For most programs, finding the place in the list costs more time than one saves by not having to move the other elements.

### When is a list the right choice?

- **If the elements must not move**, because other parts of the program keep their addresses.
- **If you already have the node in your hand**, and want to take it out of the list. (For this, one needs a list with arrows in both directions. This is the next chapter.)
- **If there must never be a long pause.** An array has to copy everything now and then. A list never does.
- **If there is no heap.** The nodes can be static variables or come from a pool, so no `malloc` is needed. For this reason, lists are more frequent in operating systems and firmware than anywhere else.

```flow alt="Do addresses of elements have to stay valid, or is a pause for copying forbidden? If no, take a dynamic array. If yes, take a linked list."
Must elements stay at their place in memory? -no-> Would a pause for copying be a problem? -no-> Dynamic array [good]
Must elements stay at their place in memory? -yes-> Linked list [good]
Would a pause for copying be a problem? -yes-> Linked list [good]
```

::: in-firmware The free list, once more
You have already used a linked list for firmware: the memory pool from [Memory pools](08-10-memory-pools.md). There, the free blocks form a list, and `next` lies in the free blocks themselves. Fetching and giving back happen only at the front. So both are O(1), and there is no walking at all. This is the ideal case for a list.
:::

## Mistakes everyone makes [Core]

::: mistake Reading next after the free
```c file=after-free.c broken
#include <stdlib.h>

struct node {
    int value;
    struct node *next;
};

int main(void)
{
    struct node *second = calloc(1, sizeof *second);
    struct node *head = calloc(1, sizeof *head);

    if (second == NULL || head == NULL) {
        return 1;
    }
    head->next = second;
    /* BROKEN - do not copy */
    for (struct node *n = head; n != NULL; n = n->next) {
        free(n);
    }
    return 0;
}
```

```output for=after-free.c tool=compiler
after-free.c: In function ‘main’:
after-free.c:18:46: warning: pointer ‘n’ used after ‘free’ [-Wuse-after-free]
   18 |     for (struct node *n = head; n != NULL; n = n->next) {
      |                                            ~~^~~~~~~~~
after-free.c:19:9: note: call to ‘free’ here
   19 |         free(n);
      |         ^~~~~~~
```

```output for=after-free.c tool=sanitizer match="heap-use-after-free" lines=2-3
[...]
==564==ERROR: AddressSanitizer: heap-use-after-free on address 0x76647ade0038 at pc 0x60efd4f443ba bp 0x7ffd7d44e6a0 sp 0x7ffd7d44e690
READ of size 8 at 0x76647ade0038 thread T0
[...]
```

**What you see:** in this simple case, GCC already warns. If the `free` is in another function, there is no warning. Then you often see nothing at all, and one day a crash.

**Why:** `n = n->next` is carried out *after* `free(n)`. The node no longer belongs to you.

**How to avoid it:** always the same three steps: remember `next`, free the node, go on with what you have remembered.
:::

::: mistake Losing the rest of the list
```c
*head = n;                      /* BROKEN - do not copy */
n->next = *head;
```

**What you see:** the list has one element, and the program runs for ever when it walks through it. Valgrind reports lost memory.

**Why:** after the first line, `*head` is already the new node. So `n->next` points to `n` itself.

**How to avoid it:** first connect the new node with the old list, and only then change the old arrow. If in doubt, draw it.
:::

Some shorter ones:

- **Handing over `head` in place of `&head`.** The function then changes only its copy, and `main` does not notice the new first node.
- **Forgetting `n->next = NULL`** for a last node from `malloc`. The walk goes on into nowhere.
- **Counting the length each time.** `length(list)` is O(n). If you need it often, store a count.
- **A `for` loop that removes nodes.** After a removal, something else already stands at this place. Exercise 3 is about that.

::: tip Draw boxes and arrows
For every operation on a list, draw the boxes before and after it. Then number the arrows in the order in which they have to be changed. Nobody who writes list code does this in their head without mistakes.
:::

::: wondering
**Why is a node with an `int` 32 bytes large?** The structure needs 16: 4 for the `int`, 4 for padding, 8 for the pointer. The heap adds its own notes and rounds up. If the values are large structures, this hardly matters.

**Can I use one `malloc` for many nodes?** Yes, as in `walk.c`. The nodes then lie in an array, and `next` could even be an index. This is good for the cache, and freeing is one single call. But then you have to manage yourself which places are free.

**Is a list with 100,000 nodes a problem for recursion?** A function that calls itself for the rest of the list needs one frame on the stack for each node. So use loops for lists.
:::

## Turning a list round [Deeper]

This is a favourite question in job interviews, and a good exercise with arrows. Each `next` should point to the node *before* it. One walks through the list once, takes off one node after the other, and puts each in front of a second list, `done`. No new nodes are created:

```c file=reverse.c flags="-Wshadow -Wconversion"
#include <stdio.h>

struct node {
    int value;
    struct node *next;
};

static struct node *reverse(struct node *head)
{
    struct node *done = NULL;

    while (head != NULL) {
        struct node *next = head->next;

        head->next = done;
        done = head;
        head = next;
    }
    return done;
}

int main(void)
{
    struct node c = {3, NULL};
    struct node b = {2, &c};
    struct node a = {1, &b};

    for (const struct node *n = reverse(&a); n != NULL; n = n->next) {
        printf("%d ", n->value);
    }
    printf("\n");
    return 0;
}
```

```output for=reverse.c
3 2 1
```

```step-through for=reverse.c vars="head->value, done"
17 | the first node is taken off | head->value = 1 ; done = 0x7fffffffe550
17 | then the second one | head->value = 2 ; done = 0x7fffffffe540
17 | and the third one | head->value = 3 ; done = 0x7fffffffe530
```

(The addresses are those of `a`, `b` and `c`. Each time the loop comes to its end, one more node has been taken over into `done`.) No memory is needed for it, and each node is touched once. (The nodes are ordinary variables here. A list does not care where its nodes come from.)

## A circle in the list [Expert]

If, by mistake, a `next` points back to an earlier node, each walk runs for ever. How do you find out, without storing all nodes that you have seen? With two pointers of different speed: one goes one node in each step, and the other one two. If there is no circle, the fast one reaches `NULL`. If there is one, both are caught in it. In the circle, the fast one is somewhere behind the slow one, and in each step, it catches up by one node. So they must meet. This needs O(n) time and O(1) memory. It is known as Floyd's method, or "tortoise and hare".

Such a circle arises, for example, when a node is inserted in front although it is already in the list: its `next` then points to the old first node, and an arrow further behind leads back to it.

## Exercises [Core]

Save your answers in `my-work/14-03/`, and check them from there with
`python3 ../../tools/try.py 14-03 1`.

::: exercise 1 Predict, then insert in the right place
What does this program print?

```c file=ex1-start.c
#include <stdio.h>

struct node {
    int value;
    struct node *next;
};

int main(void)
{
    struct node c = {30, NULL};
    struct node b = {20, &c};
    struct node a = {10, &b};
    struct node x = {99, NULL};

    x.next = b.next;
    b.next = &x;
    a.next = a.next->next;
    for (const struct node *n = &a; n != NULL; n = n->next) {
        printf("%d ", n->value);
    }
    printf("\n");
    return 0;
}
```

```output for=ex1-start.c predict
10 99 30
```

Now change the three assignments so that the program prints `10 99 20 30`. You need only two of them. Save it as `ex1.c`.

::: hint
Draw four boxes. After the first two lines, the list is 10, 20, 99, 30. What does the third line jump over?
:::

::: solution
```c file=ex1.c flags="-Wshadow -Wconversion"
#include <stdio.h>

struct node {
    int value;
    struct node *next;
};

int main(void)
{
    struct node c = {30, NULL};
    struct node b = {20, &c};
    struct node a = {10, &b};
    struct node x = {99, NULL};

    x.next = a.next;
    a.next = &x;
    for (const struct node *n = &a; n != NULL; n = n->next) {
        printf("%d ", n->value);
    }
    printf("\n");
    return 0;
}
```

```output for=ex1.c
10 99 20 30
```

In the first program, `a.next->next` is what comes after 20, so the 99. The 20 is skipped.
:::
:::

::: exercise 2 Count and find
Complete the two functions. `count` returns the number of nodes. `find_last` returns the *last* node with the value, or `NULL`. Save it as `ex2.c`.

```c file=ex2-starter.c starter
#include <stdio.h>

struct node {
    int value;
    char name;
    struct node *next;
};

static int count(const struct node *head)
{
    /* your code here */
    (void)head;
    return 0;
}

static const struct node *find_last(const struct node *head, int value)
{
    /* your code here */
    (void)head;
    (void)value;
    return NULL;
}

int main(void)
{
    struct node d = {7, 'd', NULL};
    struct node c = {5, 'c', &d};
    struct node b = {7, 'b', &c};
    struct node a = {5, 'a', &b};
    const struct node *five = find_last(&a, 5);
    const struct node *eight = find_last(&a, 8);

    printf("%d %d\n", count(&a), count(NULL));
    printf("%c %s\n", five != NULL ? five->name : '-', eight == NULL ? "none" : "found");
    return 0;
}
```

It should print `4 0` and `c none`.

::: hint
Both need the same `for` loop. For the last one, remember each node that fits, and go on.
:::

::: solution
```c file=ex2.c flags="-Wshadow -Wconversion"
#include <stdio.h>

struct node {
    int value;
    char name;
    struct node *next;
};

static int count(const struct node *head)
{
    int number = 0;

    for (const struct node *n = head; n != NULL; n = n->next) {
        number++;
    }
    return number;
}

static const struct node *find_last(const struct node *head, int value)
{
    const struct node *found = NULL;

    for (const struct node *n = head; n != NULL; n = n->next) {
        if (n->value == value) {
            found = n;
        }
    }
    return found;
}

int main(void)
{
    struct node d = {7, 'd', NULL};
    struct node c = {5, 'c', &d};
    struct node b = {7, 'b', &c};
    struct node a = {5, 'a', &b};
    const struct node *five = find_last(&a, 5);
    const struct node *eight = find_last(&a, 8);

    printf("%d %d\n", count(&a), count(NULL));
    printf("%c %s\n", five != NULL ? five->name : '-', eight == NULL ? "none" : "found");
    return 0;
}
```

```output for=ex2.c
4 0
c none
```

Both work with an empty list without any special case, because the condition of the loop is checked before the first round.
:::
:::

::: exercise 3 Remove them all
`remove_all` should remove *every* node with the value. But sometimes it leaves one. Repair it. Save it as `ex3.c`.

```c file=ex3-starter.c starter
#include <stdio.h>

struct node {
    int value;
    struct node *next;
};

static void remove_all(struct node **head, int value)
{
    for (struct node **arrow = head; *arrow != NULL; arrow = &(*arrow)->next) {
        if ((*arrow)->value == value) {
            *arrow = (*arrow)->next;
            if (*arrow == NULL) {
                return;
            }
        }
    }
}

int main(void)
{
    struct node e = {7, NULL};
    struct node d = {4, &e};
    struct node c = {7, &d};
    struct node b = {7, &c};
    struct node a = {7, &b};
    struct node *head = &a;

    remove_all(&head, 7);
    for (const struct node *n = head; n != NULL; n = n->next) {
        printf("%d ", n->value);
    }
    printf("\n");
    return 0;
}
```

It should print `4 `. (The nodes are ordinary variables, so nothing is freed.)

::: hint
After a removal, `*arrow` already points to the next node. What does the `for` do then?
:::

::: solution
```c file=ex3.c flags="-Wshadow -Wconversion"
#include <stdio.h>

struct node {
    int value;
    struct node *next;
};

static void remove_all(struct node **head, int value)
{
    struct node **arrow = head;

    while (*arrow != NULL) {
        if ((*arrow)->value == value) {
            *arrow = (*arrow)->next;
        } else {
            arrow = &(*arrow)->next;
        }
    }
}

int main(void)
{
    struct node e = {7, NULL};
    struct node d = {4, &e};
    struct node c = {7, &d};
    struct node b = {7, &c};
    struct node a = {7, &b};
    struct node *head = &a;

    remove_all(&head, 7);
    for (const struct node *n = head; n != NULL; n = n->next) {
        printf("%d ", n->value);
    }
    printf("\n");
    return 0;
}
```

```output for=ex3.c
4
```

Either remove, *or* go on, but never both in one round. It is the same mistake as in the array of the last chapter, where `i++` skipped an element after a removal. The special case for `NULL` is no longer needed either.
:::
:::

::: exercise 4 From an empty file
Write `ex4.c`, which reads words from the input (at most 30 characters each) and stores them in a linked list in *alphabetical* order, each word only once with its number of occurrences. At the end, it prints them. For the input `the cat and the dog and the bird`, it prints

```
and 2
bird 1
cat 1
dog 1
the 3
```

Free all nodes at the end. If there is no memory, print `no memory` and end with 1.

::: hint
One walk with `arrow`, until the word at `*arrow` is not smaller any more. Then there are two possibilities: it is equal, or a new node belongs in front of it.
:::

::: hint
The word can lie directly in the node, as `char word[31]`. Then each node needs only one `malloc`.
:::

::: solution
```c file=ex4.c flags="-Wshadow -Wconversion" input="the cat and the dog and the bird\n"
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

struct node {
    char word[31];
    int times;
    struct node *next;
};

static bool count_word(struct node **head, const char *word)
{
    struct node **arrow = head;

    while (*arrow != NULL && strcmp((*arrow)->word, word) < 0) {
        arrow = &(*arrow)->next;
    }
    if (*arrow != NULL && strcmp((*arrow)->word, word) == 0) {
        (*arrow)->times++;
        return true;
    }

    struct node *n = malloc(sizeof *n);

    if (n == NULL) {
        return false;
    }
    strcpy(n->word, word);
    n->times = 1;
    n->next = *arrow;
    *arrow = n;
    return true;
}

int main(void)
{
    struct node *head = NULL;
    char word[31] = "";
    int status = 0;

    while (status == 0 && scanf("%30s", word) == 1) {
        if (!count_word(&head, word)) {
            printf("no memory\n");
            status = 1;
        }
    }
    while (head != NULL) {
        struct node *next = head->next;

        if (status == 0) {
            printf("%s %d\n", head->word, head->times);
        }
        free(head);
        head = next;
    }
    return status;
}
```

```output for=ex4.c
the cat and the dog and the bird
and 2
bird 1
cat 1
dog 1
the 3
```

```output for=ex4.c input="b a c a\n"
b a c a
a 2
b 1
c 1
```

For a book with 10,000 different words, this would be slow: each word walks through half of the list. So it is O(n · m) for n words, m of them different. With a hash table, you will do it in O(n) in a few chapters.
:::
:::

::: challenge 5 Merging two sorted lists
You know merging from arrays. With lists, it needs no additional memory at all: only the arrows are bent. Write `ex5.c`. It reads a number n and n sorted numbers, then a number m and m sorted numbers. It builds two linked lists, merges them into one with the function

```c
/* Joins two sorted lists into one. No node is created or freed. */
static struct node *merge(struct node *a, struct node *b);
```

and prints it, followed by the number of nodes. For equal numbers, the one from the first list comes first. For the input `3  1 5 9   4  2 5 6 20`, it prints

```
1 2 5 5 6 9 20 (7)
```

If a number is missing, end with 1 (and free everything).

::: hint
Begin with `struct node *result = NULL;` and `struct node **end = &result;`. In each round, `*end` gets the smaller one of the two first nodes.
:::

::: hint
When one of the lists is empty, the *whole rest* of the other one can be attached with a single assignment.
:::

::: solution
```c file=ex5.c flags="-Wshadow -Wconversion" input="3  1 5 9   4  2 5 6 20\n"
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

struct node {
    int value;
    struct node *next;
};

/* Joins two sorted lists into one. No node is created or freed. */
static struct node *merge(struct node *a, struct node *b)
{
    struct node *result = NULL;
    struct node **end = &result;

    while (a != NULL && b != NULL) {
        struct node **smaller = b->value < a->value ? &b : &a;

        *end = *smaller;
        end = &(*end)->next;
        *smaller = *end;
    }
    *end = a != NULL ? a : b;
    return result;
}

static void free_all(struct node *n)
{
    while (n != NULL) {
        struct node *next = n->next;

        free(n);
        n = next;
    }
}

/* Reads a count and so many numbers. What was read is in *head in any case. */
static bool read_list(struct node **head)
{
    int count = 0;

    if (scanf("%d", &count) != 1) {
        return false;
    }
    for (int i = 0; i < count; i++) {
        int value = 0;
        struct node *n = scanf("%d", &value) == 1 ? malloc(sizeof *n) : NULL;

        if (n == NULL) {
            return false;
        }
        n->value = value;
        n->next = NULL;
        *head = n;
        head = &n->next;
    }
    return true;
}

int main(void)
{
    struct node *a = NULL;
    struct node *b = NULL;

    if (!read_list(&a) || !read_list(&b)) {
        free_all(a);
        free_all(b);
        return 1;
    }

    struct node *all = merge(a, b);
    int count = 0;

    for (const struct node *n = all; n != NULL; n = n->next) {
        printf("%d ", n->value);
        count++;
    }
    printf("(%d)\n", count);
    free_all(all);
    return 0;
}
```

```output for=ex5.c
3  1 5 9   4  2 5 6 20
1 2 5 5 6 9 20 (7)
```

```output for=ex5.c input="0  2 3 4\n"
0  2 3 4
3 4 (2)
```

```output for=ex5.c input="2 1\n" exit=1
2 1
```

`smaller` is the address of the variable `a` or `b`. So the three lines in the loop hold for both. After `end = &(*end)->next;`, `*end` is still the old successor of the node, and with it, the list from which the node was taken goes on. This function is the heart of a merge sort for lists.
:::
:::

## Quiz [Core]

```quiz
Q: Why does `push_front` need a `struct node **`?
- [ ] Because the nodes lie on the heap :: This has nothing to do with it.
- [x] Because it has to change the variable `head` of the caller :: Yes. `head` is a pointer, and to change it, one needs its address.
- [ ] Because a list has two ends :: One star more has nothing to do with the end.
why: To change an `int`, one hands over an `int *`. To change a pointer, one hands over a pointer to it.

Q: How do you get to the 500th element of a linked list?
- [ ] `list[499]` :: The nodes do not lie next to each other.
- [ ] With a binary search :: For this, one would have to jump into the middle.
- [x] By walking through the 499 before it :: Yes. So it is O(n).
why: Each node knows only the next one.

Q: In which order do you free a list?
- [ ] `free(n); n = n->next;` :: Then you read freed memory.
- [x] `next = n->next; free(n); n = next;` :: Yes. First remember, then free.
- [ ] `free(head);` is enough :: This frees only the first node.
why: After `free`, one must not look into the node any more.

Q: Both the array and the list are walked through in O(n). Why is the array much faster?
- [x] Its elements lie next to each other, so the cache helps :: Yes. In a list, each step may lead to a completely different place.
- [ ] An array has fewer elements :: Both have the same number.
- [ ] `for` loops are faster than `while` loops :: They become the same machine code.
why: Big-O does not contain the constant factor, and here it is large.

Q: When is a linked list better than a dynamic array?
- [ ] always if something is inserted in the middle :: Finding the place is O(n) in the list, too, and slower.
- [ ] if one needs element number i often :: That is the strength of the array.
- [x] if other parts of the program keep addresses of elements :: Yes. A node never moves.
why: Elements that stay in their place are the greatest advantage of a list.
```

## Summary [Core]

::: summary
- A linked list consists of nodes. Each one contains a value and the address of the next one.
- First connect the new node, then change the old arrow. First remember `next`, then free.
- With a pointer to the *arrow* (`struct node **`), the first node is no special case.
- Inserting is O(1), but only if you already have the place. Finding it is O(n).
- An array is usually faster. A list is right if elements must not move, or if there must be no pause.

| To do this | Write this |
|---|---|
| walk through | `for (n = head; n != NULL; n = n->next)` |
| insert in front | `n->next = *head; *head = n;` |
| find the arrow to a node | `arrow = &head; while (*arrow != NULL && ...) arrow = &(*arrow)->next;` |
| remove at the arrow | `gone = *arrow; *arrow = gone->next; free(gone);` |
| append | `*end = n; end = &n->next;` |
:::

Removing needs a walk, because a node does not know who stands before it. If it knew, one could take out any node at once. The next chapter gives each node a second arrow. And it shows the trick with which the Linux kernel hangs one and the same thing into several lists.
