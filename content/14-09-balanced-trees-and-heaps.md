# Balanced trees and heaps

A program for a server has 10,000 timers. Each one says: "do this at that time". All the time, new timers come in, and again and again, the program asks only one question: **which one is the next?**

How would you store them?

| Way | New timer | Take out the next one |
|---|---|---|
| unsorted array | O(1) | O(n), look at all of them |
| sorted array | O(n), others must move | O(1) |
| linked list, sorted | O(n), walk to the place | O(1) |
| search tree | O(log n), if it has a good shape | O(log n) |

In the first three rows, one of the two is always slow. The tree is good at both. (The next timer is the smallest value, so one always goes to the left.) But as you saw in the last chapter, it becomes a list if the times come in sorted. And for timers, this is the normal case: whoever asks later usually wants a later time.

There are two ways out. The first: a tree that repairs its shape after each insertion. The second is a surprise: a tree without any pointers, in an ordinary array, that does *not* keep everything sorted, but only knows who is first. For our question, this is enough. This chapter shows both.

::: goals
- Explain what a rotation does, and why a balanced tree stays fast
- Know which balanced trees there are, and where they are used
- Build a heap in an array
- Use a heap as a priority queue, and for the largest k values
:::

## Balance by turning [Core]

When is a tree lopsided? The usual measure is the height of the two subtrees of a node. If they differ by at most one, the node is **balanced**. A tree in which this holds for every node is called an **AVL tree**. The height of the whole tree is then at most about 1.44 times that of a completely full tree. So it is always O(log n).

If an insertion disturbs this, one repairs it with a **rotation**. One node moves up, and its parent moves down to the other side:

```flow tree alt="Before: 10 has the right child 20, and 20 has the right child 30. The tree leans to the right."
Before: 10 -> right: 20 -> right: 30
```

```flow tree alt="After: 20 is the root, with 10 on the left and 30 on the right."
After: 20 -> left: 10
After: 20 -> right: 30
```

Is it still a search tree? Yes: 10 is smaller than 20 and stands on its left. And if 20 had a left subtree before? Its values lie *between* 10 and 20. After the rotation, this subtree becomes the right child of 10. There, it is still right of 10 and left of 20:

```c
/* Turns to the left: the right child moves up. */
static struct node *rotate_left(struct node *n)
{
    struct node *up = n->right;

    n->right = up->left;        /* the values between the two */
    up->left = n;
    return up;                  /* the new root of this subtree */
}
```

Two arrows are changed here. A third one is changed by the caller: whoever pointed to `n` must now point to `up`, and that is why the function returns it. However large the subtrees are, it is never more. So a rotation is O(1). `rotate_right` is the mirror image, with left and right exchanged.

::: mental-model The mobile
Over a child's bed hangs a mobile: a stick with something hanging from both ends, and from these, further sticks. If all the weight is on one side, it hangs at a slant. You do not have to take it apart. You only hang it up *at another point*: at the next stick on the heavy side. This one is now at the top, and the old top stick hangs from it on the other side.

**Where this breaks down:** a mobile goes by weight. An AVL tree goes by *height*. A subtree with many nodes and one with few may balance each other, if both are equally high.
:::

After an insertion, one goes back up the same path, and checks at each node whether it is still balanced. With recursion, this happens by itself. Look at the end of `insert`: after each call has returned from the depth, the line `return balance(n);` repairs this node, and hands the new root of the subtree to the level above:

```c file=avl.c flags="-Wshadow -Wconversion"
#include <stdio.h>
#include <stdlib.h>

struct node {
    int value;
    int height;                 /* of the subtree that begins here */
    struct node *left;
    struct node *right;
};

static int height(const struct node *n)
{
    return n != NULL ? n->height : 0;
}

static void update(struct node *n)
{
    int left = height(n->left);
    int right = height(n->right);

    n->height = 1 + (left > right ? left : right);
}

static struct node *rotate_left(struct node *n)
{
    struct node *up = n->right;

    n->right = up->left;
    up->left = n;
    update(n);
    update(up);
    return up;
}

static struct node *rotate_right(struct node *n)
{
    struct node *up = n->left;

    n->left = up->right;
    up->right = n;
    update(n);
    update(up);
    return up;
}

/* Returns the root of the repaired subtree. */
static struct node *balance(struct node *n)
{
    update(n);
    if (height(n->right) > height(n->left) + 1) {
        if (height(n->right->left) > height(n->right->right)) {
            n->right = rotate_right(n->right);      /* first straighten the bend */
        }
        return rotate_left(n);
    }
    if (height(n->left) > height(n->right) + 1) {
        if (height(n->left->right) > height(n->left->left)) {
            n->left = rotate_left(n->left);
        }
        return rotate_right(n);
    }
    return n;
}

/* Returns the new root. If there is no memory, *ok becomes 0. */
static struct node *insert(struct node *n, int value, int *ok)
{
    if (n == NULL) {
        n = calloc(1, sizeof *n);
        if (n == NULL) {
            *ok = 0;
            return NULL;
        }
        n->value = value;
        n->height = 1;
        return n;
    }
    if (value < n->value) {
        n->left = insert(n->left, value, ok);
    } else if (value > n->value) {
        n->right = insert(n->right, value, ok);
    }
    return balance(n);
}

static void free_all(struct node *n)
{
    if (n != NULL) {
        free_all(n->left);
        free_all(n->right);
        free(n);
    }
}

int main(void)
{
    struct node *root = NULL;
    int ok = 1;

    for (int i = 1; i <= 100000 && ok; i++) {
        root = insert(root, i, &ok);
        if (i == 7 || i == 1000 || i == 100000) {
            printf("%6d sorted values: height %d, root %d\n", i, height(root), root->value);
        }
    }
    free_all(root);
    return ok ? 0 : 1;
}
```

```output for=avl.c
     7 sorted values: height 3, root 4
  1000 sorted values: height 10, root 512
100000 sorted values: height 17, root 65536
```

The values come in sorted, so in the worst possible order. Without balancing, the height would be 100,000. Now it is 17.

The line "first straighten the bend" needs an explanation. Insert 10, 30, 20. The path goes right and then left, so there is a bend:

```flow tree alt="10 has the right child 30, and 30 has the left child 20."
10 -> right: 30 -> left: 20
```

If one turned 10 to the left at once, 30 would be at the top with 10 on its left, and 20 below the 10: again a bend, only on the other side. So one first turns the *lower* node, 30, to the right. Then 20 stands above 30, and the path is straight: 10, 20, 30, as in the first picture. The second rotation does the rest. The bend is recognised by the fact that the inner side of the child (`n->right->left`) is higher than its outer one (`n->right->right`).

### Which trees are really used?

You will hardly ever write a balanced tree yourself. But you should know the names:

| Tree | Idea | Where |
|---|---|---|
| **AVL tree** (1962) | the heights differ by at most 1 | where much is searched and little is changed |
| **red-black tree** | each node is red or black, and simple rules about the colours limit the height | `std::map` in the usual C++ libraries, Java's `TreeMap`, many places in the Linux kernel |
| **B-tree** (about 1970) | nodes with very many children, so very few levels | databases and file systems |

::: fun-fact Why red?
In 1978, Leonidas Guibas and Robert Sedgewick wrote an article about balanced trees. In these trees, there are two kinds of nodes, and the two authors needed names for them. They worked at a research centre of the company Xerox, and there stood something that hardly anybody else in the world had at that time: a laser printer that could print in colour.

Red looked best on it, Sedgewick remembered later. So the trees became "red-black". Guibas tells it in another way: they simply had a red and a black pen for drawing trees. Whichever version is right, a million students have since wondered what the deeper meaning of the colours is. There is none.
:::

```quiz
Q: In a search tree, 20 is the right child of 10, and 15 is the left child of 20. After a rotation to the left at 10, where is 15?
- [ ] still the left child of 20 :: This place now belongs to 10.
- [x] the right child of 10 :: Yes. 15 is larger than 10 and smaller than 20, and this is exactly the place between them.
- [ ] it is the new root :: The right child, 20, moves up.
why: The subtree between the two nodes changes its parent. The order remains.
```

## The heap: only the first one counts [Core]

A balanced tree keeps *everything* in order. For the question "who is the next?", this is too much work. It is enough if the smallest one is at the top. All the rest may be half in order.

A **heap** is a binary tree with two rules:

1. **Every node is at most as large as its children.** So the smallest one is at the root. Left and right are not compared with each other.
2. **The tree is full, level by level, from left to right.** Only the last level may have a gap at its right end.

(This heap has nothing to do with the heap from which `malloc` takes its memory. It is only the same word.)

Because of the second rule, the tree needs no pointers. One writes the levels one after the other into an array:

```flow tree alt="The heap: 2 at the root, its children 5 and 3. The children of 5 are 9 and 7. The child of 3 is 8."
2, place 0 -> 5, place 1 -> 9, place 3
5, place 1 -> 7, place 4
2, place 0 -> 3, place 2 -> 8, place 5
```

```layers alt="The same heap as an array: 2, 5, 3, 9, 7, 8 in the places 0 to 5."
2 | 5 | 3 | 9 | 7 | 8
place 0 | 1 | 2 | 3 | 4 | 5
```

And the arrows can be *calculated*. For the node at place `i`:

| Who | Place |
|---|---|
| left child | `2 * i + 1` |
| right child | `2 * i + 2` |
| parent | `(i - 1) / 2` |

Try it: 5 is at place 1. Its children are at 3 and 4, so 9 and 7.

### In and out

**Inserting:** put the new value at the end of the array. It may be too small for this place. So compare it with its parent, and exchange the two as long as it is smaller. It *rises* until it fits.

**Taking out the smallest one:** it is at place 0. Take the *last* value of the array and put it there. Mostly it is too large. So exchange it with the *smaller* one of its two children as long as one of them is smaller. It *sinks*.

```c file=heap.h
#ifndef HEAP_H
#define HEAP_H

#include <stdbool.h>

enum { HEAP_ROOM = 100 };

/* The smallest value first. Begin with: struct heap h = {.count = 0}; */
struct heap {
    int items[HEAP_ROOM];
    int count;
};

static inline void heap_swap(int *a, int *b)
{
    int help = *a;

    *a = *b;
    *b = help;
}

/* false if it is full */
static inline bool heap_put(struct heap *h, int value)
{
    if (h->count == HEAP_ROOM) {
        return false;
    }

    int i = h->count++;

    h->items[i] = value;
    while (i > 0 && h->items[i] < h->items[(i - 1) / 2]) {
        heap_swap(&h->items[i], &h->items[(i - 1) / 2]);
        i = (i - 1) / 2;
    }
    return true;
}

/* Takes out the smallest one. false if it is empty. */
static inline bool heap_take(struct heap *h, int *value)
{
    if (h->count == 0) {
        return false;
    }
    *value = h->items[0];
    h->items[0] = h->items[--h->count];
    for (int i = 0;;) {
        int smallest = i;

        for (int child = 2 * i + 1; child <= 2 * i + 2; child++) {
            if (child < h->count && h->items[child] < h->items[smallest]) {
                smallest = child;
            }
        }
        if (smallest == i) {
            return true;
        }
        heap_swap(&h->items[i], &h->items[smallest]);
        i = smallest;
    }
}

#endif
```

```c file=use-heap.c flags="-Wshadow -Wconversion"
#include <stdio.h>
#include "heap.h"

int main(void)
{
    const int values[] = {9, 5, 8, 2, 7, 3};
    struct heap h = {.count = 0};
    int value = 0;

    for (int i = 0; i < 6; i++) {
        heap_put(&h, values[i]);
        for (int k = 0; k < h.count; k++) {
            printf("%d ", h.items[k]);
        }
        printf("\n");
    }
    printf("out: ");
    while (heap_take(&h, &value)) {
        printf("%d ", value);
    }
    printf("\n");
    return 0;
}
```

```output for=use-heap.c
9
5 9
5 9 8
2 5 8 9
2 5 8 9 7
2 5 3 9 7 8
out: 2 3 5 7 8 9
```

Look at the fourth line. The 2 was put at the end, and rose over two levels up to the root. The array is never completely sorted. But the smallest one always stands in front, and so the values come out in the right order.

How much work is that? The tree is always full, so its height is O(log n). Rising and sinking follow one path. So both operations are O(log n), *in every case*. There is no bad order of insertion, no memory for pointers, and everything lies in one piece.

| | New one | Look at the first | Take out the first | Search any other |
|---|---|---|---|---|
| heap | O(log n) | O(1) | O(log n) | O(n) |
| balanced tree | O(log n) | O(log n) | O(log n) | O(log n) |

## The priority queue [Core]

A queue in which not the oldest one, but the *most important one* comes first is called a **priority queue**. The heap is the usual way to build one. It then stores structures, and compares one member of them. Here are the timers from the beginning:

```c file=timers.c flags="-Wshadow -Wconversion"
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

enum { ROOM = 100 };

struct timer {
    int at;                     /* second */
    int number;                 /* order of arrival */
    const char *what;
};

struct timers {
    struct timer items[ROOM];
    int count;
    int next_number;
};

/* Does a come before b? With equal times, the older one. */
static bool before(const struct timer *a, const struct timer *b)
{
    return a->at != b->at ? a->at < b->at : a->number < b->number;
}

static void swap(struct timer *a, struct timer *b)
{
    struct timer help = *a;

    *a = *b;
    *b = help;
}

static bool timer_add(struct timers *t, int at, const char *what)
{
    if (t->count == ROOM) {
        return false;
    }

    int i = t->count++;

    t->items[i] = (struct timer){.at = at, .number = t->next_number++, .what = what};
    while (i > 0 && before(&t->items[i], &t->items[(i - 1) / 2])) {
        swap(&t->items[i], &t->items[(i - 1) / 2]);
        i = (i - 1) / 2;
    }
    return true;
}

static bool timer_next(struct timers *t, struct timer *first)
{
    if (t->count == 0) {
        return false;
    }
    *first = t->items[0];
    t->items[0] = t->items[--t->count];
    for (int i = 0;;) {
        int best = i;

        for (int child = 2 * i + 1; child <= 2 * i + 2; child++) {
            if (child < t->count && before(&t->items[child], &t->items[best])) {
                best = child;
            }
        }
        if (best == i) {
            return true;
        }
        swap(&t->items[i], &t->items[best]);
        i = best;
    }
}

int main(void)
{
    static struct timers t;
    struct timer due;

    timer_add(&t, 10, "read the sensor");
    timer_add(&t, 60, "send the report");
    timer_add(&t, 25, "check the battery");
    while (timer_next(&t, &due)) {
        printf("%3d s: %s\n", due.at, due.what);
        if (due.at < 30 && strcmp(due.what, "read the sensor") == 0) {
            timer_add(&t, due.at + 10, due.what);   /* again in 10 seconds */
        }
    }
    return 0;
}
```

```output for=timers.c
 10 s: read the sensor
 20 s: read the sensor
 25 s: check the battery
 30 s: read the sensor
 60 s: send the report
```

The sensor is read every 10 seconds, until 30 is reached. So new timers may come in while others are being worked off. This is how simulations, schedulers and servers work.

One detail: a heap does not keep the order of *equal* entries. If two timers have the same time, either of them could come first. That is why each one gets a number, and the comparison uses it if the times are equal.

### The largest ten of a million

A heap is also good for the question "which are the ten largest?", without sorting everything. Keep a heap with only ten places, and the *smallest* one on top. The first ten values simply go in. For each further one: is it larger than the top? Then the top goes out, and the new one goes in. Otherwise, it is of no interest. So a million values need only ten places in memory, and for each value at most three or four exchanges. Exercise 4 does this.

::: in-firmware A scheduler that knows when to sleep
A device with a battery should sleep as long as possible. With a heap of timers, the main loop is simple: look at the first one, set the hardware timer to its time, and go to sleep with `wfi`. Nobody has to check all timers every millisecond. (If an interrupt adds an earlier timer, it wakes the device anyway. The loop then begins again and sets the new time.)

For a handful of timers, a sorted list is just as good and shorter. The heap is worth it from a few dozen on. And because it lies in a fixed array, it needs no `malloc`.
:::

## Mistakes everyone makes [Core]

::: mistake Sinking to the wrong child
```c
if (items[2 * i + 1] < items[i]) {      /* BROKEN: takes the left one first */
    swap(i, 2 * i + 1);
}
```

**What you see:** the first few values come out right. Later, a value is out of order.

**Why:** suppose that the parent is 9, the left child 5, and the right one 3. After exchanging with the 5, the 5 stands above the 3, and the rule is violated.

**How to avoid it:** always the *smaller* one of the two children. And first check that both exist: `child < count`.
:::

::: mistake Taking the array for sorted
```c
for (int i = 0; i < h.count; i++) {     /* BROKEN if a sorted output is wanted */
    printf("%d ", h.items[i]);
}
```

**What you see:** for the heap above, 2 5 3 9 7 8. With small examples, it is sometimes really sorted, by chance, and then nobody notices the mistake.

**Why:** only parent and child are compared, never two children of the same parent.

**How to avoid it:** to get them sorted, take them out one after the other.
:::

Some shorter ones:

- **Beginning at place 1.** In many books, the root is at place 1. Then the children are at `2 * i` and `2 * i + 1`. Do not mix the two ways.
- **Changing an entry in the middle.** Its place may then be wrong. It has to rise or to sink.
- **Forgetting the new root.** `insert` and `rotate_left` of the tree *return* the root of the subtree. Whoever ignores it loses half of the tree.
- **Comparing with `<=` when rising.** It works, but exchanges equal ones for nothing.

::: tip Check the rule after each step
A function that goes through all places from 1 on and checks `items[(i - 1) / 2] <= items[i]` has three lines. In a test, call it after each `put` and `take`, with a few thousand random values. If the heap is wrong, you know it at once.
:::

::: wondering
**Why does one take the last value for the root, and not simply let the smaller child move up?** Then a gap would remain somewhere in the last level, and the tree would no longer be full. The calculation of the places relies on it.

**Which one should I take, a tree or a heap?** If you only need the first one: the heap. If you also have to search, or need everything in order: the tree.

**Is there a balanced tree in the C library?** POSIX has `tsearch`, `tfind` and `twalk`. In glibc, there is a red-black tree behind them. The interface is awkward, and one rarely sees it.
:::

## Sorting with a heap [Deeper]

If one puts all values into a heap and takes them out again, they are sorted. This is **heapsort**, invented together with the heap by J. W. J. Williams in 1964. It can even be done within the same array. It has two steps:

1. Make a heap with the *largest* one on top out of the array. For this, let each node sink that has children, beginning with the last one of them, at place `count / 2 - 1`. So everything below it is already in order.
2. Exchange the first and the last one. The largest is now in its final place at the end. From now on, the heap ends one place earlier, and the new first one sinks. Repeat this until only one is left.

```c file=heapsort.c flags="-Wshadow -Wconversion"
#include <stdio.h>

static void sink(int *items, int count, int i)
{
    for (;;) {
        int largest = i;

        for (int child = 2 * i + 1; child <= 2 * i + 2; child++) {
            if (child < count && items[child] > items[largest]) {
                largest = child;
            }
        }
        if (largest == i) {
            return;
        }

        int help = items[i];

        items[i] = items[largest];
        items[largest] = help;
        i = largest;
    }
}

static void heapsort_ints(int *items, int count)
{
    for (int i = count / 2 - 1; i >= 0; i--) {
        sink(items, count, i);
    }
    for (int last = count - 1; last > 0; last--) {
        int help = items[0];

        items[0] = items[last];
        items[last] = help;
        sink(items, last, 0);
    }
}

int main(void)
{
    int items[] = {5, 2, 9, 1, 7, 3, 8};

    heapsort_ints(items, 7);
    for (int i = 0; i < 7; i++) {
        printf("%d ", items[i]);
    }
    printf("\n");
    return 0;
}
```

```output for=heapsort.c
1 2 3 5 7 8 9
```

It is always O(n log n) and needs no additional memory. In practice, it is usually slower than other methods, because it jumps through the whole array and so does not get on well with the cache. But it has no bad case. So other methods, which are faster on average, switch to it if they notice that they are becoming slow. You will see this in the chapter about sorting.

## Fine points [Expert]

- Making a heap out of an unsorted array from the back to the front, as in `heapsort_ints`, is O(n), and not O(n log n). Most nodes are near the bottom and can sink only by one or two places.
- An AVL tree with n nodes has a height of at most about 1.44 · log2(n), and a red-black tree at most 2 · log2(n + 1). In return, a red-black tree needs fewer rotations when removing.
- A heap with four children for each node is flatter and better for the cache. Many fast priority queues use it.
- If the importance of an entry changes, one has to find it in the heap first. For this, each entry must remember its place. Often, one simply puts it in a second time, and ignores the old one when it comes out.
- Timers in large systems often use neither: a *timer wheel* is a ring of lists, one for each second. Inserting is O(1). The Linux kernel does it like that for its many ordinary timers.

## Exercises [Core]

Save your answers in `my-work/14-09/`, and check them from there with
`python3 ../../tools/try.py 14-09 1`. For exercise 1, you need the file `heap.h` from
`code/14-09-balanced-trees-and-heaps/`.

::: exercise 1 Predict, then take two out
What does this program print? Draw the tree after each insertion.

```c file=ex1-start.c
#include <stdio.h>
#include "heap.h"

int main(void)
{
    struct heap h = {.count = 0};

    heap_put(&h, 6);
    heap_put(&h, 4);
    heap_put(&h, 8);
    heap_put(&h, 1);
    for (int i = 0; i < h.count; i++) {
        printf("%d ", h.items[i]);
    }
    printf("\n");
    return 0;
}
```

```output for=ex1-start.c predict
1 4 8 6
```

Before the loop, take out two values, and print nothing for them. What does the array look like after that? Save it as `ex1.c`. It should print `6 8 `.

::: hint
The 1 is put at place 3. Its parent is at place 1.
:::

::: solution
```c file=ex1.c flags="-Wshadow -Wconversion"
#include <stdio.h>
#include "heap.h"

int main(void)
{
    struct heap h = {.count = 0};
    int value = 0;

    heap_put(&h, 6);
    heap_put(&h, 4);
    heap_put(&h, 8);
    heap_put(&h, 1);
    heap_take(&h, &value);
    heap_take(&h, &value);
    for (int i = 0; i < h.count; i++) {
        printf("%d ", h.items[i]);
    }
    printf("\n");
    return 0;
}
```

```output for=ex1.c
6 8
```

After 6, 4, 8, the array is 4 6 8. The 1 comes to place 3, rises past the 6 (place 1) and past the 4 (place 0). So the 4 is at place 1, and the 6 at place 3.
:::
:::

::: exercise 2 Is it a heap?
Complete `is_heap`. It returns 1 if the array fulfils the rule of a heap with the smallest one in front. Save it as `ex2.c`.

```c file=ex2-starter.c starter
#include <stdio.h>

static int is_heap(const int *items, int count)
{
    /* your code here */
    (void)items;
    (void)count;
    return 0;
}

int main(void)
{
    const int a[] = {1, 5, 2, 9, 5, 3};
    const int b[] = {1, 2, 3, 4, 5, 6};
    const int c[] = {1, 5, 2, 4, 6, 3};
    const int d[] = {7};

    printf("%d %d %d %d %d\n", is_heap(a, 6), is_heap(b, 6), is_heap(c, 6),
           is_heap(d, 1), is_heap(d, 0));
    return 0;
}
```

It should print `1 1 0 1 1`.

::: hint
It is easier to compare each value with its *parent* than with its children. With which place does the loop begin?
:::

::: solution
```c file=ex2.c flags="-Wshadow -Wconversion"
#include <stdio.h>

static int is_heap(const int *items, int count)
{
    for (int i = 1; i < count; i++) {
        if (items[(i - 1) / 2] > items[i]) {
            return 0;
        }
    }
    return 1;
}

int main(void)
{
    const int a[] = {1, 5, 2, 9, 5, 3};
    const int b[] = {1, 2, 3, 4, 5, 6};
    const int c[] = {1, 5, 2, 4, 6, 3};
    const int d[] = {7};

    printf("%d %d %d %d %d\n", is_heap(a, 6), is_heap(b, 6), is_heap(c, 6),
           is_heap(d, 1), is_heap(d, 0));
    return 0;
}
```

```output for=ex2.c
1 1 0 1 1
```

Every sorted array is a heap, as `b` shows. The other way round, this is not so. In `c`, the 4 at place 3 stands below the 5 at place 1.
:::
:::

::: exercise 3 Nearly the right order
This heap gives back its values in the wrong order. Repair `take`. Save it as `ex3.c`.

```c file=ex3-starter.c starter
#include <stdio.h>

static int items[20];
static int count = 0;

static void swap(int a, int b)
{
    int help = items[a];

    items[a] = items[b];
    items[b] = help;
}

static void put(int value)
{
    int i = count++;

    items[i] = value;
    while (i > 0 && items[i] < items[(i - 1) / 2]) {
        swap(i, (i - 1) / 2);
        i = (i - 1) / 2;
    }
}

static int take(void)
{
    int result = items[0];
    int i = 0;

    items[0] = items[--count];
    while (2 * i + 1 < count && items[2 * i + 1] < items[i]) {
        swap(i, 2 * i + 1);
        i = 2 * i + 1;
    }
    return result;
}

int main(void)
{
    const int values[] = {4, 9, 1, 7, 3, 8, 2};

    for (int i = 0; i < 7; i++) {
        put(values[i]);
    }
    while (count > 0) {
        printf("%d ", take());
    }
    printf("\n");
    return 0;
}
```

It should print `1 2 3 4 7 8 9 `.

::: hint
Which children are looked at?
:::

::: solution
```c file=ex3.c flags="-Wshadow -Wconversion"
#include <stdio.h>

static int items[20];
static int count = 0;

static void swap(int a, int b)
{
    int help = items[a];

    items[a] = items[b];
    items[b] = help;
}

static void put(int value)
{
    int i = count++;

    items[i] = value;
    while (i > 0 && items[i] < items[(i - 1) / 2]) {
        swap(i, (i - 1) / 2);
        i = (i - 1) / 2;
    }
}

static int take(void)
{
    int result = items[0];
    int i = 0;

    items[0] = items[--count];
    while (2 * i + 1 < count) {
        int child = 2 * i + 1;

        if (child + 1 < count && items[child + 1] < items[child]) {
            child++;
        }
        if (items[i] <= items[child]) {
            break;
        }
        swap(i, child);
        i = child;
    }
    return result;
}

int main(void)
{
    const int values[] = {4, 9, 1, 7, 3, 8, 2};

    for (int i = 0; i < 7; i++) {
        put(values[i]);
    }
    while (count > 0) {
        printf("%d ", take());
    }
    printf("\n");
    return 0;
}
```

```output for=ex3.c
1 2 3 4 7 8 9
```

First choose the smaller child, and only then compare it with the parent. This is another usual form of the same loop.
:::
:::

::: exercise 4 From an empty file
Write `ex4.c`, which finds the k largest numbers. The program gets k (1 to 100) as an argument, and reads whole numbers from the input until the end. There may be millions of them, so you must not store them all: at most k at the same time. (Write the heap yourself. `heap.h` has no function for replacing the top.) At the end, print them from the largest to the smallest in one line, each followed by a space. If there were fewer than k, print all of them. Without a correct argument, print `k?` and end with 2.

For `./ex4 3` and the input `5 1 9 3 9 7 2`, it prints `9 9 7 `.

::: hint
A heap with the *smallest* one on top. When does a new number get in, and who has to go?
:::

::: hint
At the end, the numbers come out of the heap from the smallest to the largest. Store them in an array, and print it backwards.
:::

::: solution
```c file=ex4.c flags="-Wshadow -Wconversion" args="3" input="5 1 9 3 9 7 2\n"
#include <stdio.h>
#include <stdlib.h>

enum { MOST = 100 };

static void sink(int *items, int count)
{
    int i = 0;

    while (2 * i + 1 < count) {
        int child = 2 * i + 1;

        if (child + 1 < count && items[child + 1] < items[child]) {
            child++;
        }
        if (items[i] <= items[child]) {
            return;
        }

        int help = items[i];

        items[i] = items[child];
        items[child] = help;
        i = child;
    }
}

static void put(int *items, int *count, int value)
{
    int i = (*count)++;

    /* move the parents down until the place for the value is found */
    while (i > 0 && value < items[(i - 1) / 2]) {
        items[i] = items[(i - 1) / 2];
        i = (i - 1) / 2;
    }
    items[i] = value;
}

int main(int argc, char **argv)
{
    int items[MOST];
    int result[MOST];
    int count = 0;
    int value = 0;
    char *end = NULL;
    long k = argc == 2 ? strtol(argv[1], &end, 10) : 0;

    if (k < 1 || k > MOST || *end != '\0') {
        printf("k?\n");
        return 2;
    }
    while (scanf("%d", &value) == 1) {
        if (count < k) {
            put(items, &count, value);
        } else if (value > items[0]) {
            items[0] = value;
            sink(items, count);
        }
    }

    int found = count;

    while (count > 0) {
        result[count - 1] = items[0];
        items[0] = items[count - 1];
        count--;
        sink(items, count);
    }
    for (int i = 0; i < found; i++) {
        printf("%d ", result[i]);
    }
    printf("\n");
    return 0;
}
```

```output for=ex4.c
5 1 9 3 9 7 2
9 9 7
```

```output for=ex4.c args="5" input="2 -7 4\n"
2 -7 4
4 2 -7
```

```output for=ex4.c args="0" input="1\n" exit=2
k?
```

`put` contains a small improvement: in place of exchanging, the parents are moved down, and the new value is written only once. If a value is to replace the smallest one, one `sink` is enough, and no `take` and `put`.
:::
:::

::: challenge 5 The emergency room
Write `ex5.c`, a simulation. Patients arrive with an urgency from 1 (highest) to 5. There is one doctor. Whoever is most urgent is treated next, and with equal urgency, whoever came first. A treatment that has begun is not interrupted.

Each line of the input describes a patient: arrival (minute), urgency, length of the treatment (minutes), and name (at most 10 characters). The lines are sorted by arrival. There are at most 100. For each patient, in the order of treatment, print `NAME: begins at MINUTE, waited N`. For the input

```
0 3 20 Ada
5 4 10 Ben
8 1 15 Cleo
12 4 5 Dan
60 5 10 Eve
```

it prints

```
Ada: begins at 0, waited 0
Cleo: begins at 20, waited 12
Ben: begins at 35, waited 30
Dan: begins at 45, waited 33
Eve: begins at 60, waited 0
```

::: hint
Keep a variable for the current minute. In each round: put all patients who have arrived by now into the heap. If it is empty, jump to the next arrival. Otherwise, treat the first one, and move the time on.
:::

::: hint
The comparison uses the urgency first, and then the number of the line.
:::

::: solution
```c file=ex5.c flags="-Wshadow -Wconversion" input="0 3 20 Ada\n5 4 10 Ben\n8 1 15 Cleo\n12 4 5 Dan\n60 5 10 Eve\n"
#include <stdbool.h>
#include <stdio.h>

enum { MOST = 100 };

struct patient {
    int arrival;
    int urgency;
    int length;
    int number;
    char name[11];
};

static struct patient all[MOST];
static const struct patient *waiting[MOST];         /* the heap: only addresses */
static int waiting_count = 0;

static bool before(const struct patient *a, const struct patient *b)
{
    return a->urgency != b->urgency ? a->urgency < b->urgency : a->number < b->number;
}

static void put(const struct patient *p)
{
    int i = waiting_count++;

    while (i > 0 && before(p, waiting[(i - 1) / 2])) {
        waiting[i] = waiting[(i - 1) / 2];
        i = (i - 1) / 2;
    }
    waiting[i] = p;
}

/* There must be at least one. */
static const struct patient *take(void)
{
    const struct patient *first = waiting[0];
    const struct patient *last = waiting[--waiting_count];
    int i = 0;

    while (2 * i + 1 < waiting_count) {
        int child = 2 * i + 1;

        if (child + 1 < waiting_count && before(waiting[child + 1], waiting[child])) {
            child++;
        }
        if (!before(waiting[child], last)) {
            break;
        }
        waiting[i] = waiting[child];
        i = child;
    }
    waiting[i] = last;
    return first;
}

int main(void)
{
    int count = 0;
    int next = 0;
    int minute = 0;

    while (count < MOST
           && scanf("%d %d %d %10s", &all[count].arrival, &all[count].urgency,
                    &all[count].length, all[count].name) == 4) {
        all[count].number = count;
        count++;
    }
    while (next < count || waiting_count > 0) {
        if (waiting_count == 0 && all[next].arrival > minute) {
            minute = all[next].arrival;
        }
        while (next < count && all[next].arrival <= minute) {
            put(&all[next]);
            next++;
        }

        const struct patient *p = take();

        printf("%s: begins at %d, waited %d\n", p->name, minute, minute - p->arrival);
        minute += p->length;
    }
    return 0;
}
```

```output for=ex5.c
0 3 20 Ada
5 4 10 Ben
8 1 15 Cleo
12 4 5 Dan
60 5 10 Eve
Ada: begins at 0, waited 0
Cleo: begins at 20, waited 12
Ben: begins at 35, waited 30
Dan: begins at 45, waited 33
Eve: begins at 60, waited 0
```

```output for=ex5.c input="0 5 10 A\n1 2 10 B\n1 1 10 C\n5 1 10 D\n"
0 5 10 A
1 2 10 B
1 1 10 C
5 1 10 D
A: begins at 0, waited 0
C: begins at 10, waited 9
D: begins at 20, waited 15
B: begins at 30, waited 29
```

The heap contains only addresses. So moving is cheap, although a patient has 28 bytes. If urgent patients keep arriving all the time, somebody with the urgency 5 is never treated. This is called *starvation*, and you know the word from threads. Real systems let the urgency grow with the time of waiting.
:::
:::

## Quiz [Core]

```quiz
Q: What does a balanced tree guarantee that a simple search tree does not?
- [ ] that every value is there only once :: This has nothing to do with balance.
- [x] that its height remains O(log n), whatever the order of insertion :: Yes. So the worst case is fast as well.
- [ ] that it needs less memory :: It even needs a little more, for heights or colours.
why: The rotations prevent it from becoming a list.

Q: A heap lies in an array. Where is the parent of the entry at place 10?
- [ ] place 5 :: This would be so if the root were at place 1.
- [x] place 4 :: Yes. (10 - 1) / 2 is 4, as a whole number.
- [ ] place 21 :: This is its left child.
why: Children at 2i + 1 and 2i + 2, so the parent at (i - 1) / 2.

Q: What do you know about the *second* entry in the array of a heap with the smallest one in front?
- [ ] It is the second smallest :: The third entry could be smaller.
- [ ] It is larger than the third one :: The two are not compared.
- [x] Only that it is not smaller than the first one, and not larger than its own children :: Yes. Nothing more.
why: The rule holds only between parents and children.

Q: You need the most urgent task again and again, and new ones are added all the time. What fits best?
- [x] a heap :: Yes. Both are O(log n), in one array.
- [ ] a hash table :: It does not know any order.
- [ ] a stack :: It gives the newest one, and not the most urgent.
why: This is the definition of a priority queue.

Q: Why is the *last* entry put at the root when the first one is taken out?
- [ ] because it is usually the smallest :: It is usually rather large, and has to sink.
- [x] so that the tree stays full without a gap :: Yes. Only the last place may become free.
- [ ] because this is faster than anything else :: Speed is not the reason.
why: The calculation of the places works only without gaps.
```

## Summary [Core]

::: summary
- A balanced tree repairs its shape with rotations. So all its operations stay O(log n).
- AVL and red-black trees lie in memory, and B-trees with their many children on disks.
- A heap knows only the first one. It lies in an array, and the arrows are calculated.
- Inserting: at the end, and then rise. Taking out: the last one to the root, and then sink to the *smaller* child.
- A heap is the usual way to build a priority queue. For equal entries, add a number.

| To do this | Write this |
|---|---|
| children, parent | `2 * i + 1`, `2 * i + 2`, `(i - 1) / 2` |
| look at the first one | `items[0]` |
| the k largest | a heap of k with the smallest one on top |
| check a heap | `items[(i - 1) / 2] <= items[i]` for all `i >= 1` |
| rotate to the left | `up = n->right; n->right = up->left; up->left = n;` |
:::

You now know the most important ways of storing. In the next two chapters, you go back to the good old array, and ask how one finds something in it, and how one brings it into order. Both sound easy. And in both, experts have made mistakes that nobody noticed for decades.
