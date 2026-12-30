# Trees

A game: think of a number from 1 to 1000. I ask questions, and you only answer "smaller", "larger" or "right". How many questions do I need at most?

Ten. I begin with 500. If you say "smaller", all numbers from 500 upwards are out of the game, and I ask for 250 next. If you then say "larger", the number is between 250 and 500, and I ask for 375, and so on. Each question throws away half of what is left. After ten questions, 1000 has been halved ten times, and only one number is left.

You know this as binary search, and it works in a sorted array. But inserting into a sorted array is slow, because everything behind the place has to move. Could one store the *questions* themselves? "500? If smaller, go to the box with 250. If larger, go to the box with 750." Then a new number would be only one more box at the end of a path, and nothing would have to move.

A structure like this is called a **tree**.

::: goals
- Read and draw a tree, and use its words
- Search, insert and remove in a binary search tree
- Walk through a tree in three orders, and know what each is good for
- Know when a tree becomes slow
:::

## Boxes with two arrows [Core]

In a linked list, each node has one successor. In a **binary tree**, each node has up to *two*: a left and a right one.

```c
struct node {
    int value;
    struct node *left;
    struct node *right;
};
```

```flow tree alt="A tree with the root 50. Left child 30, with the children 20 and 40. Right child 70, with the child 60 on its left."
50 -> left: 30 -> left: 20
left: 30 -> right: 40
50 -> right: 70 -> left: 60
```

A tree is drawn upside down: the **root** is at the top. (In this picture, every node is indented a little further than the one to which it belongs. The words "left" and "right" say which of the two arrows leads to it.) 50 points to 30 and 70. So these two are its **children**, and 50 is their **parent**. A node without children is a **leaf**: here 20, 40 and 60. All others are *inner* nodes. The **height** is the number of nodes on the longest way from the root to a leaf, here 3.

Each child is itself the root of a smaller tree, a **subtree**. So a tree is either empty, or a node with two trees. This sentence contains itself, and that is why nearly all functions for trees are recursive.

Look at the numbers in the picture. They follow one rule: **everything in the left subtree is smaller than the node, and everything in the right subtree is larger.** This holds for *every* node. A tree with this rule is called a **binary search tree**, BST for short.

## Searching and inserting [Core]

To search, begin at the root. If the value is there, you are done. If the wanted one is smaller, go left, otherwise right. If there is nothing there, the value is not in the tree. And this very place is where it would belong. So inserting is searching, plus one new node at the end:

```c file=tree.h
#ifndef TREE_H
#define TREE_H

#include <stdbool.h>

/* A binary search tree. An empty one is a null pointer. */
struct node {
    int value;
    struct node *left;
    struct node *right;
};

/* false if there is no memory. A value that is already there is not inserted again. */
bool tree_insert(struct node **root, int value);
bool tree_contains(const struct node *root, int value);
/* false if the value was not there */
bool tree_remove(struct node **root, int value);
int tree_height(const struct node *root);
void tree_free(struct node *root);

#endif
```

```c file=tree.c part
#include "tree.h"

#include <stdlib.h>

/* The arrow that leads to the value, or the empty arrow where it would belong. */
static struct node **find(struct node **root, int value)
{
    struct node **arrow = root;

    while (*arrow != NULL && (*arrow)->value != value) {
        arrow = value < (*arrow)->value ? &(*arrow)->left : &(*arrow)->right;
    }
    return arrow;
}

bool tree_insert(struct node **root, int value)
{
    struct node **arrow = find(root, value);

    if (*arrow != NULL) {
        return true;
    }
    *arrow = malloc(sizeof **arrow);
    if (*arrow == NULL) {
        return false;
    }
    (*arrow)->value = value;
    (*arrow)->left = NULL;
    (*arrow)->right = NULL;
    return true;
}

bool tree_contains(const struct node *root, int value)
{
    while (root != NULL && root->value != value) {
        root = value < root->value ? root->left : root->right;
    }
    return root != NULL;
}

bool tree_remove(struct node **root, int value)
{
    struct node **arrow = find(root, value);
    struct node *gone = *arrow;

    if (gone == NULL) {
        return false;
    }
    if (gone->left != NULL && gone->right != NULL) {
        /* two children: the smallest one on the right takes its place */
        struct node **next = &gone->right;

        while ((*next)->left != NULL) {
            next = &(*next)->left;
        }
        gone->value = (*next)->value;
        arrow = next;
        gone = *arrow;
    }
    /* now there is at most one child, which moves up */
    *arrow = gone->left != NULL ? gone->left : gone->right;
    free(gone);
    return true;
}

int tree_height(const struct node *root)
{
    if (root == NULL) {
        return 0;
    }

    int left = tree_height(root->left);
    int right = tree_height(root->right);

    return 1 + (left > right ? left : right);
}

void tree_free(struct node *root)
{
    if (root == NULL) {
        return;
    }
    tree_free(root->left);
    tree_free(root->right);
    free(root);
}
```

`find` uses the trick with the address of the arrow from [Linked list](14-03-linked-list.md). So the empty tree is no special case. The only new thing is that at each node, one chooses between two arrows.

`tree_height` shows the usual form of a recursive function for trees: first the case of the empty tree, then ask both subtrees, then combine the two answers.

```c file=use.c with="tree.c" flags="-Wshadow -Wconversion"
#include <stdio.h>
#include "tree.h"

/* Left subtree, node, right subtree: this is the sorted order. */
static void print_sorted(const struct node *n)
{
    if (n != NULL) {
        print_sorted(n->left);
        printf("%d ", n->value);
        print_sorted(n->right);
    }
}

int main(void)
{
    const int values[] = {50, 30, 70, 20, 40, 60};
    struct node *root = NULL;

    for (int i = 0; i < 6; i++) {
        if (!tree_insert(&root, values[i])) {
            tree_free(root);
            return 1;
        }
    }
    print_sorted(root);
    printf("(height %d)\n", tree_height(root));
    printf("%d %d\n", tree_contains(root, 40), tree_contains(root, 45));
    tree_remove(&root, 50);
    print_sorted(root);
    printf("(the root is now %d)\n", root->value);
    tree_free(root);
    return 0;
}
```

```output for=use.c
20 30 40 50 60 70 (height 3)
1 0
20 30 40 60 70 (the root is now 60)
```

The numbers were inserted in a mixed-up order, and come out sorted. Nobody has sorted them. The order is in the structure.

::: mental-model Signposts in the woods
At every fork of a path in the woods, there is a signpost with a number, and the arrows "smaller" and "larger". You look for the hut 40. At the first post, there is a 50, so you go to the left. At the next one, there is a 30, so you go to the right. There is the hut.

If you want to build a new hut, you follow the posts until the path ends, and build it there. No other hut has to move.

**Where this breaks down:** in the woods, one can walk across from one hut to the next. In this tree, there are only arrows *downwards*. From a node, there is no way back to its parent, unless you have remembered it.
:::

### Removing

Removing is the only difficult operation. There are three cases:

| The node has | What to do |
|---|---|
| no child | the arrow that leads to it becomes `NULL` |
| one child | the child moves up into its place |
| two children | another value takes its place |

The third case needs an idea. Who may stand in the place of 50? It must be larger than everything on the left, and smaller than everything on the right. The smallest value of the *right* subtree fits: here, it is 60. One finds it by going right once, and then left as long as possible. This node has no left child, for otherwise it would not be the smallest. So it can be removed with one of the first two cases, after its value has been copied into the place of 50.

## Walking through the tree [Core]

A walk through all nodes is called a **traversal**. There are three natural orders. They differ only in *when* the node itself has its turn:

| Name | Order | Good for |
|---|---|---|
| **pre-order** | node, left, right | copying a tree, printing with indentation |
| **in-order** | left, node, right | sorted output of a search tree |
| **post-order** | left, right, node | freeing, calculating from the bottom up |

A tree need not be a search tree. This one is the formula (3 + 4) * 2. The operators are inner nodes, and the numbers are leaves. `*` is the root:

```c file=orders.c flags="-Wshadow -Wconversion"
#include <stdio.h>

struct node {
    const char *text;
    const struct node *left;
    const struct node *right;
};

static void pre_order(const struct node *n)
{
    if (n != NULL) {
        printf("%s ", n->text);
        pre_order(n->left);
        pre_order(n->right);
    }
}

static void in_order(const struct node *n)
{
    if (n != NULL) {
        in_order(n->left);
        printf("%s ", n->text);
        in_order(n->right);
    }
}

static void post_order(const struct node *n)
{
    if (n != NULL) {
        post_order(n->left);
        post_order(n->right);
        printf("%s ", n->text);
    }
}

int main(void)
{
    const struct node three = {"3", NULL, NULL};
    const struct node four = {"4", NULL, NULL};
    const struct node two = {"2", NULL, NULL};
    const struct node plus = {"+", &three, &four};
    const struct node times = {"*", &plus, &two};

    pre_order(&times);
    printf("\n");
    in_order(&times);
    printf("\n");
    post_order(&times);
    printf("\n");
    return 0;
}
```

```output for=orders.c
* + 3 4 2
3 + 4 * 2
3 4 + 2 *
```

Look at the last line: `3 4 + 2 *`. This is the reverse Polish notation from [Stacks and queues](14-05-stacks-and-queues.md). And the second line looks like a normal formula, but the brackets are missing, and without them, it means something else: 3 + 8. So the in-order output does not tell everything. In the tree itself, nothing is missing, because its shape says what belongs together. A compiler turns every formula of your program into such a tree.

For **freeing**, only post-order is right. First both subtrees, and then the node. If you free the node first, its arrows are gone.

A fourth order goes level by level: first the root, then all its children, then their children. It is called *breadth-first*, and it needs a queue in place of the recursion. You will meet it in the chapter about graphs.

```quiz
Q: A folder can contain any number of subfolders. A function calculates how much space a folder needs, with everything in it. When does it calculate the sum for the folder itself?
- [ ] first, as in pre-order :: At this moment, the sizes of the subfolders are not yet known.
- [ ] in the middle, as in in-order :: This only makes sense with exactly two children.
- [x] last, as in post-order :: Yes. Their sums are needed for the sum of the folder.
why: Whatever is calculated from the children needs the children first.
```

## How fast is it? [Core]

For each search, one goes down one path. So the number of steps is at most the *height* of the tree. In the ideal case, every level is full: 1, 2, 4, 8 ... nodes. With each level, the number of nodes about doubles. So a tree with a height of 20 has room for a million nodes. Searching, inserting and removing are O(log n).

But who says that the tree looks like this? Its shape depends on the order of the insertions:

```c file=shape.c with="tree.c" flags="-Wshadow -Wconversion"
#include <stdio.h>
#include "tree.h"

enum { N = 1023 };

int main(void)
{
    struct node *mixed = NULL;
    struct node *sorted = NULL;

    for (int i = 0; i < N; i++) {
        /* a simple way to mix: this gives each number from 0 to 1022 once */
        if (!tree_insert(&mixed, i * 463 % N) || !tree_insert(&sorted, i)) {
            break;
        }
    }
    printf("mixed:  height %d\n", tree_height(mixed));
    printf("sorted: height %d\n", tree_height(sorted));
    tree_free(mixed);
    tree_free(sorted);
    return 0;
}
```

```output for=shape.c
mixed:  height 18
sorted: height 1023
```

If sorted numbers are inserted, each one is larger than all before it. So it goes to the right each time, and the tree becomes a linked list. The search is then O(n), and building it O(n²).

And sorted data is not rare. It is the most frequent kind of all: names from a sorted file, times, serial numbers. In a truly random order, the height is about two to three times the ideal one, and this is good. But one must not rely on it.

The solution is a tree that repairs its shape by itself. This is the topic of the next chapter.

| | Sorted array | Hash table | Search tree (good shape) |
|---|---|---|---|
| find | O(log n) | O(1) on average | O(log n) |
| insert, remove | O(n) | O(1) on average | O(log n) |
| in sorted order | O(n) | must be sorted first | O(n) |
| smallest, largest | O(1) | O(n) | O(log n) |
| all from a to b | O(log n), plus one step for each result | O(n) | O(log n), plus one step for each result |

So a search tree is right if the data changes *and* the order counts. If only one of the two is true, one of the others is better.

::: fun-fact Labels on magnetic tape
Around 1960, computers stored their data on magnetic tapes. In England, David Wheeler and Conway Berners-Lee worked on the question of how one could find data with a label quickly, although new labels were always added. They are named today as inventors of the binary search tree. Several others had the same idea in these years, independently of them.

You have met David Wheeler already. Ten years before, on the computer EDSAC, he had invented the jump into a subroutine and back, so what we call a function. And the name Berners-Lee will sound familiar, too: Conway's son Tim later invented the World Wide Web. A web page is a tree as well, by the way. Every paragraph lies in a section, and every section in the page.
:::

## Trees everywhere [Core]

Trees with more than two children are at least as frequent. Children of the same parent are called **siblings**, as brothers and sisters are. One often stores such a tree with only two pointers for each node: one to the *first child*, and one to the *next sibling*:

```c file=menu.c flags="-Wshadow -Wconversion"
#include <stdio.h>

struct item {
    const char *title;
    const struct item *child;       /* the first one */
    const struct item *sibling;     /* the next one on the same level */
};

static void print_menu(const struct item *i, int level)
{
    for (; i != NULL; i = i->sibling) {
        printf("%*s%s\n", level * 4, "", i->title);
        print_menu(i->child, level + 1);
    }
}

int main(void)
{
    static const struct item high = {"high", NULL, NULL};
    static const struct item low = {"low", NULL, &high};
    static const struct item version = {"version", NULL, NULL};
    static const struct item target = {"target", &low, NULL};
    static const struct item info = {"info", &version, NULL};
    static const struct item settings = {"settings", &target, &info};

    print_menu(&settings, 0);
    return 0;
}
```

```output for=menu.c
settings
    target
        low
        high
info
    version
```

(`%*s` with an empty text prints as many spaces as the number says.) So each level is a linked list, and each node can have a list below it. Folders on a disk, the menus of a device, the parts of a machine and the sentences of a program are such trees.

::: in-firmware A menu in flash
The menu of a small device with a display and four buttons is often built exactly like this. All nodes are `static const`, so they lie in flash and cost no RAM. "Down" goes to the sibling, "OK" to the first child. For "back", one needs the parent: either as a third pointer, or on a small stack that remembers the way.
:::

## Mistakes everyone makes [Core]

::: mistake Freeing in the wrong order
```c file=wrong-free.c with="tree.c" broken
#include <stdlib.h>
#include "tree.h"

static void free_wrong(struct node *n)
{
    if (n != NULL) {
        free(n);                        /* BROKEN - do not copy */
        free_wrong(n->left);
        free_wrong(n->right);
    }
}

int main(void)
{
    struct node *root = NULL;

    if (!tree_insert(&root, 2) || !tree_insert(&root, 1)) {
        return 1;
    }
    free_wrong(root);
    return 0;
}
```

```output for=wrong-free.c tool=compiler
wrong-free.c: In function ‘free_wrong’:
wrong-free.c:9:9: warning: pointer ‘n’ used after ‘free’ [-Wuse-after-free]
    9 |         free_wrong(n->right);
      |         ^~~~~~~~~~~~~~~~~~~~
wrong-free.c:7:9: note: call to ‘free’ here
    7 |         free(n);                        /* BROKEN - do not copy */
      |         ^~~~~~~
wrong-free.c:8:9: warning: pointer ‘n’ used after ‘free’ [-Wuse-after-free]
    8 |         free_wrong(n->left);
      |         ^~~~~~~~~~~~~~~~~~~
wrong-free.c:7:9: note: call to ‘free’ here
    7 |         free(n);                        /* BROKEN - do not copy */
      |         ^~~~~~~
```

```output for=wrong-free.c tool=sanitizer match="heap-use-after-free" lines=2-3
[...]
==569==ERROR: AddressSanitizer: heap-use-after-free on address 0x6ea234be0048 at pc 0x556b90ecf3a1 bp 0x7ffe783c3520 sp 0x7ffe783c3510
READ of size 8 at 0x6ea234be0048 thread T0
[...]
```

**What you see:** in this case, GCC warns. If you ignore that, the program often seems to work.

**Why:** `n->left` is read after `n` was freed.

**How to avoid it:** post-order: left, right, node.
:::

::: mistake Checking only the direct children
Is a given tree a search tree? The obvious check compares each node with its two children.

```flow tree alt="The root 50 with the left child 30, whose right child is 60."
50 -> left: 30 -> right: 60
```

**What you see:** 30 is smaller than 50, and 60 is larger than 30. So the check says "correct". But 60 stands in the *left* subtree of 50, and a search for 60 goes to the right and never finds it.

**Why:** the rule concerns the whole subtree, and not only the child.

**How to avoid it:** hand down the permitted range. The left subtree of 50 may contain only values below 50. 30 stands in it. So the right subtree of 30 may contain only values between 30 and 50, and 60 is found out. Or walk in-order, and check that every value is larger than the last one.
:::

Some shorter ones:

- **Not checking for the empty tree** at the beginning of the recursion. Every leaf has two empty subtrees.
- **Equal values.** Decide what happens with them: ignore, count, or always to the right. And do it in the same way in all functions.
- **Changing a value in the tree.** Then it stands in the wrong place. Remove it, and insert it anew.
- **Trusting the recursion.** With a tree that has become a list of a million nodes, the recursion needs a million frames on the stack. The way out is a balanced tree, or a walk without recursion (see below).

::: tip Print the tree lying on its side
For finding mistakes, print the *right* subtree first, then the node with some spaces for each level, and then the left one. Turn your head to the left, and you see the tree. Exercise 2 uses that.
:::

::: wondering
**Why does each function begin with `if (n == NULL)`, and not with a check before the call?** Because then, the check stands in *one* place. Otherwise, one would have to check before each of the two calls, and for the root as well.

**Can a node also know its parent?** Yes, with a third pointer. Then one can go from any node to the next larger one without recursion. The price is 8 bytes more, and one more arrow that has to be right after each change.

**Do databases use binary trees?** Not on disks. There, each step costs a slow access. So they use trees whose nodes have hundreds of children, *B-trees*. Three or four steps are then enough for a billion entries.
:::

## Without recursion [Deeper]

A walk in-order can also be done with a stack of your own. One goes to the left as long as possible, and remembers every node on the way. Then one takes the last one off, prints it, and goes one step to the right:

```c file=own-stack.c with="tree.c" flags="-Wshadow -Wconversion"
#include <stdio.h>
#include "tree.h"

enum { DEPTH = 64 };

static bool print_sorted(const struct node *n)
{
    const struct node *stack[DEPTH];
    int count = 0;

    while (n != NULL || count > 0) {
        if (n != NULL) {
            if (count == DEPTH) {
                return false;           /* the tree is too high */
            }
            stack[count++] = n;
            n = n->left;
        } else {
            n = stack[--count];
            printf("%d ", n->value);
            n = n->right;
        }
    }
    return true;
}

int main(void)
{
    const int values[] = {5, 2, 8, 1, 3, 9};
    struct node *root = NULL;

    for (int i = 0; i < 6; i++) {
        if (!tree_insert(&root, values[i])) {
            break;
        }
    }
    print_sorted(root);
    printf("\n");
    tree_free(root);
    return 0;
}
```

```output for=own-stack.c
1 2 3 5 8 9
```

The advantage: you know how much memory it needs, and a tree that is too high gives an error and not a crash. In firmware, this can be decisive. (`print_sorted` returns `false` then. A real program would look at that.) If the stack lies in a structure of the caller, one can even stop in the middle, and go on later.

## Numbers about trees [Expert]

- A binary tree with the height h has at most 2ʰ - 1 nodes: 1, 3, 7, 15 and so on.
- If a million different values are inserted in random order, the tree is about 50 levels high in place of 20. But an average node is only about 24 levels deep.
- If one always replaces a removed node by the smallest one of its right subtree, as here, and inserts and removes for a long time, the tree slowly becomes lopsided. It helps to take the largest one of the left subtree every second time.
- There is a way to walk through a tree without a stack *and* without recursion, by bending arrows for a while and repairing them afterwards (Morris, 1979). It needs O(1) memory. But during the walk, nobody else may look at the tree.

## Exercises [Core]

Save your answers in `my-work/14-08/`, and check them from there with
`python3 ../../tools/try.py 14-08 1`.

::: exercise 1 Predict, then turn it round
What does this program print?

```c file=ex1-start.c
#include <stdio.h>

struct node {
    char name;
    const struct node *left;
    const struct node *right;
};

static void walk(const struct node *n)
{
    if (n != NULL) {
        printf("%c", n->name);
        walk(n->left);
        walk(n->right);
    }
}

int main(void)
{
    const struct node a = {'a', NULL, NULL};
    const struct node c = {'c', NULL, NULL};
    const struct node b = {'b', &a, &c};
    const struct node e = {'e', NULL, NULL};
    const struct node d = {'d', &b, &e};

    walk(&d);
    printf("\n");
    return 0;
}
```

```output for=ex1-start.c predict
dbace
```

Change `walk` so that it prints `edcba`. Save it as `ex1.c`.

::: hint
Draw the tree. `d` is the root.
:::

::: hint
In-order would give `abcde`. What has to be exchanged?
:::

::: solution
```c file=ex1.c flags="-Wshadow -Wconversion"
#include <stdio.h>

struct node {
    char name;
    const struct node *left;
    const struct node *right;
};

static void walk(const struct node *n)
{
    if (n != NULL) {
        walk(n->right);
        printf("%c", n->name);
        walk(n->left);
    }
}

int main(void)
{
    const struct node a = {'a', NULL, NULL};
    const struct node c = {'c', NULL, NULL};
    const struct node b = {'b', &a, &c};
    const struct node e = {'e', NULL, NULL};
    const struct node d = {'d', &b, &e};

    walk(&d);
    printf("\n");
    return 0;
}
```

```output for=ex1.c
edcba
```

First right, then the node, then left: a search tree is then printed from the largest to the smallest.
:::
:::

::: exercise 2 Count, and find the smallest
Complete the three functions. `count` returns the number of nodes, `smallest` the smallest value (the tree is not empty), and `show` prints the tree lying on its side, with 3 spaces for each level. Save it as `ex2.c`.

```c file=ex2-starter.c starter
#include <stdio.h>

struct node {
    int value;
    const struct node *left;
    const struct node *right;
};

static int count(const struct node *n)
{
    /* your code here */
    (void)n;
    return 0;
}

static int smallest(const struct node *n)
{
    /* your code here */
    return n->value;
}

static void show(const struct node *n, int level)
{
    /* your code here */
    (void)n;
    (void)level;
}

int main(void)
{
    const struct node n20 = {20, NULL, NULL};
    const struct node n40 = {40, NULL, NULL};
    const struct node n60 = {60, NULL, NULL};
    const struct node n30 = {30, &n20, &n40};
    const struct node n70 = {70, &n60, NULL};
    const struct node n50 = {50, &n30, &n70};

    printf("%d nodes, smallest %d\n", count(&n50), smallest(&n50));
    show(&n50, 0);
    return 0;
}
```

It should print

```
6 nodes, smallest 20
   70
      60
50
      40
   30
      20
```

::: hint
For `smallest`, no recursion is needed: always go to the left.
:::

::: hint
`printf("%*s%d\n", 3 * level, "", n->value);`
:::

::: solution
```c file=ex2.c flags="-Wshadow -Wconversion"
#include <stdio.h>

struct node {
    int value;
    const struct node *left;
    const struct node *right;
};

static int count(const struct node *n)
{
    return n == NULL ? 0 : 1 + count(n->left) + count(n->right);
}

static int smallest(const struct node *n)
{
    while (n->left != NULL) {
        n = n->left;
    }
    return n->value;
}

static void show(const struct node *n, int level)
{
    if (n != NULL) {
        show(n->right, level + 1);
        printf("%*s%d\n", 3 * level, "", n->value);
        show(n->left, level + 1);
    }
}

int main(void)
{
    const struct node n20 = {20, NULL, NULL};
    const struct node n40 = {40, NULL, NULL};
    const struct node n60 = {60, NULL, NULL};
    const struct node n30 = {30, &n20, &n40};
    const struct node n70 = {70, &n60, NULL};
    const struct node n50 = {50, &n30, &n70};

    printf("%d nodes, smallest %d\n", count(&n50), smallest(&n50));
    show(&n50, 0);
    return 0;
}
```

```output for=ex2.c
6 nodes, smallest 20
   70
      60
50
      40
   30
      20
```

Keep `show` for later. Whoever writes functions for trees needs it all the time.
:::
:::

::: exercise 3 The check that is too friendly
`is_search_tree` should return 1 only if the whole tree follows the rule. For the second tree, it says 1, but this is wrong. Repair it. You may change its parameters and the calls in `main`. Save it as `ex3.c`.

```c file=ex3-starter.c starter
#include <stdio.h>

struct node {
    int value;
    const struct node *left;
    const struct node *right;
};

static int is_search_tree(const struct node *n)
{
    if (n == NULL) {
        return 1;
    }
    if (n->left != NULL && n->left->value >= n->value) {
        return 0;
    }
    if (n->right != NULL && n->right->value <= n->value) {
        return 0;
    }
    return is_search_tree(n->left) && is_search_tree(n->right);
}

int main(void)
{
    const struct node n40 = {40, NULL, NULL};
    const struct node n60 = {60, NULL, NULL};
    const struct node good30 = {30, NULL, &n40};
    const struct node bad30 = {30, NULL, &n60};
    const struct node good = {50, &good30, &n60};
    const struct node bad = {50, &bad30, NULL};

    printf("%d %d\n", is_search_tree(&good), is_search_tree(&bad));
    return 0;
}
```

It should print `1 0`.

::: hint
Hand down two limits, `low` and `high`: all values in this subtree must lie between them. Which limits hold for the left subtree, and which for the right one?
:::

::: hint
At the root, there are no limits yet. With `long long` limits, you can begin below and above every `int`.
:::

::: solution
```c file=ex3.c flags="-Wshadow -Wconversion"
#include <limits.h>
#include <stdio.h>

struct node {
    int value;
    const struct node *left;
    const struct node *right;
};

/* All values must be larger than low and smaller than high. */
static int is_search_tree(const struct node *n, long long low, long long high)
{
    if (n == NULL) {
        return 1;
    }
    if (n->value <= low || n->value >= high) {
        return 0;
    }
    return is_search_tree(n->left, low, n->value)
           && is_search_tree(n->right, n->value, high);
}

int main(void)
{
    const struct node n40 = {40, NULL, NULL};
    const struct node n60 = {60, NULL, NULL};
    const struct node good30 = {30, NULL, &n40};
    const struct node bad30 = {30, NULL, &n60};
    const struct node good = {50, &good30, &n60};
    const struct node bad = {50, &bad30, NULL};

    printf("%d %d\n", is_search_tree(&good, LLONG_MIN, LLONG_MAX),
           is_search_tree(&bad, LLONG_MIN, LLONG_MAX));
    return 0;
}
```

```output for=ex3.c
1 0
```

With `INT_MIN` and `INT_MAX` as the first limits, a tree that contains exactly these values would be refused. That is why the limits are larger than every possible value.
:::
:::

::: exercise 4 From an empty file
Write `ex4.c`, a list of appointments. Each one has a time in minutes since midnight and a text. They are stored in a binary search tree, sorted by time. (`tree.c` stores only an `int`, so write nodes of your own.) The input consists of commands, one per line (at most 98 characters), until its end:

| Command | Does |
|---|---|
| `add HH:MM TEXT` | inserts it. If there is already something at this time, prints `HH:MM is taken` |
| `from HH:MM to HH:MM` | prints all appointments in this range, limits included, in their order, each as `HH:MM TEXT`, or `nothing` |

For the input

```
add 14:30 dentist
add 09:00 meeting
add 11:15 call Ana
add 09:00 breakfast
from 09:00 to 12:00
from 15:00 to 23:59
```

it prints

```
09:00 is taken
09:00 meeting
11:15 call Ana
nothing
```

For the range, do not walk through the whole tree: where nothing can fit, do not go. All times in the input are correct.

::: hint
In the walk in-order: go to the left only if the node is *larger* than the lower limit. When do you go to the right?
:::

::: hint
Let the function return how many appointments it has printed. So you know whether it was none.
:::

::: solution
```c file=ex4.c flags="-Wshadow -Wconversion" input="add 14:30 dentist\nadd 09:00 meeting\nadd 11:15 call Ana\nadd 09:00 breakfast\nfrom 09:00 to 12:00\nfrom 15:00 to 23:59\n"
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { LINE = 100 };

struct appointment {
    int minute;
    char text[LINE];
    struct appointment *left;
    struct appointment *right;
};

static bool add(struct appointment **root, int minute, const char *text)
{
    struct appointment **arrow = root;

    while (*arrow != NULL && (*arrow)->minute != minute) {
        arrow = minute < (*arrow)->minute ? &(*arrow)->left : &(*arrow)->right;
    }
    if (*arrow != NULL) {
        printf("%02d:%02d is taken\n", minute / 60, minute % 60);
        return true;
    }

    struct appointment *a = malloc(sizeof *a);

    if (a == NULL) {
        return false;
    }
    a->minute = minute;
    strcpy(a->text, text);
    a->left = NULL;
    a->right = NULL;
    *arrow = a;
    return true;
}

/* Prints all from low to high. Returns how many. */
static int print_range(const struct appointment *a, int low, int high)
{
    int printed = 0;

    if (a == NULL) {
        return 0;
    }
    if (a->minute > low) {
        printed += print_range(a->left, low, high);
    }
    if (a->minute >= low && a->minute <= high) {
        printf("%02d:%02d %s\n", a->minute / 60, a->minute % 60, a->text);
        printed++;
    }
    if (a->minute < high) {
        printed += print_range(a->right, low, high);
    }
    return printed;
}

static void free_all(struct appointment *a)
{
    if (a != NULL) {
        free_all(a->left);
        free_all(a->right);
        free(a);
    }
}

int main(void)
{
    struct appointment *root = NULL;
    char line[LINE] = "";
    bool ok = true;

    while (ok && fgets(line, sizeof line, stdin) != NULL) {
        int h1 = 0;
        int m1 = 0;
        int h2 = 0;
        int m2 = 0;
        int text = 0;

        line[strcspn(line, "\n")] = '\0';
        if (sscanf(line, "add %d:%d %n", &h1, &m1, &text) == 2 && text > 0) {
            ok = add(&root, h1 * 60 + m1, line + text);
        } else if (sscanf(line, "from %d:%d to %d:%d", &h1, &m1, &h2, &m2) == 4) {
            if (print_range(root, h1 * 60 + m1, h2 * 60 + m2) == 0) {
                printf("nothing\n");
            }
        }
    }
    free_all(root);
    return ok ? 0 : 1;
}
```

```output for=ex4.c
add 14:30 dentist
add 09:00 meeting
add 11:15 call Ana
add 09:00 breakfast
09:00 is taken
from 09:00 to 12:00
09:00 meeting
11:15 call Ana
from 15:00 to 23:59
nothing
```

```output for=ex4.c input="add 10:00 a\nadd 08:00 b\nadd 12:00 c\nfrom 08:00 to 10:00\nfrom 00:00 to 23:59\n"
add 10:00 a
add 08:00 b
add 12:00 c
from 08:00 to 10:00
08:00 b
10:00 a
from 00:00 to 23:59
08:00 b
10:00 a
12:00 c
```

A hash table could not answer the question about the range at all without looking at everything. This is the strength of the tree.
:::
:::

::: challenge 5 The folder tree
Write `ex5.c`. Each line of the input is a path, such as `src/net/tcp.c` (at most 98 characters, names separated by single `/`, no `/` at the beginning or at the end). The program builds a tree from them and prints it with four spaces for each level. Siblings are in the order in which they appeared for the first time. Behind each folder, it prints a `/` and in brackets the number of *files* in it, with all subfolders. A name is a folder if something stands below it. For the input

```
src/net/tcp.c
src/net/udp.c
README
src/main.c
```

it prints

```
src/ (3)
    net/ (2)
        tcp.c
        udp.c
    main.c
README
```

If a path occurs twice, it counts once.

::: hint
Use nodes with `child` and `sibling`, as in `menu.c`. For each part of the path, look for it in the list of siblings, and hang it in at the end if it is missing. The trick with the arrow helps.
:::

::: hint
The number of files: 1 for a leaf, and otherwise the sum of the children. In which order is that?
:::

::: solution
```c file=ex5.c flags="-Wshadow -Wconversion" input="src/net/tcp.c\nsrc/net/udp.c\nREADME\nsrc/main.c\n"
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

struct item {
    char *name;
    struct item *child;
    struct item *sibling;
};

/* The item with this name in the list, new at its end if necessary. NULL: no memory. */
static struct item *get_item(struct item **list, const char *name)
{
    struct item **arrow = list;

    while (*arrow != NULL && strcmp((*arrow)->name, name) != 0) {
        arrow = &(*arrow)->sibling;
    }
    if (*arrow == NULL) {
        struct item *i = malloc(sizeof *i);
        char *copy = malloc(strlen(name) + 1);

        if (i == NULL || copy == NULL) {
            free(i);
            free(copy);
            return NULL;
        }
        strcpy(copy, name);
        *i = (struct item){.name = copy};
        *arrow = i;
    }
    return *arrow;
}

static int count_files(const struct item *i)
{
    int files = 0;

    if (i->child == NULL) {
        return 1;
    }
    for (const struct item *c = i->child; c != NULL; c = c->sibling) {
        files += count_files(c);
    }
    return files;
}

static void show(const struct item *i, int level)
{
    for (; i != NULL; i = i->sibling) {
        printf("%*s%s", 4 * level, "", i->name);
        if (i->child != NULL) {
            printf("/ (%d)", count_files(i));
        }
        printf("\n");
        show(i->child, level + 1);
    }
}

static void free_all(struct item *i)
{
    while (i != NULL) {
        struct item *next = i->sibling;

        free_all(i->child);
        free(i->name);
        free(i);
        i = next;
    }
}

int main(void)
{
    struct item *top = NULL;
    char line[100] = "";
    bool ok = true;

    while (ok && fgets(line, sizeof line, stdin) != NULL) {
        struct item **list = &top;

        for (char *part = strtok(line, "/\n"); part != NULL; part = strtok(NULL, "/\n")) {
            struct item *i = get_item(list, part);

            if (i == NULL) {
                ok = false;
                break;
            }
            list = &i->child;
        }
    }
    if (ok) {
        show(top, 0);
    }
    free_all(top);
    return ok ? 0 : 1;
}
```

```output for=ex5.c
src/net/tcp.c
src/net/udp.c
README
src/main.c
src/ (3)
    net/ (2)
        tcp.c
        udp.c
    main.c
README
```

```output for=ex5.c input="a/b\na/b\nc\na/b/d\n"
a/b
a/b
c
a/b/d
a/ (1)
    b/ (1)
        d
c
```

In the second test, `b` was first a file, and then became a folder, because something was put below it. For each folder, `count_files` walks through everything below it again. With deep trees, one would calculate the numbers once, from the bottom up, and store them in the nodes.
:::
:::

## Quiz [Core]

```quiz
Q: Which rule makes a binary tree a search tree?
- [ ] Every node has exactly two children :: Leaves have none, and this has nothing to do with the order.
- [ ] The left child is smaller than its parent, and the right one larger :: This is necessary, but not enough.
- [x] Everything on the left of a node is smaller, and everything on the right is larger, for every node :: Yes. The whole subtrees, and not only the children.
why: Only so may a search throw away a whole side.

Q: The numbers 1 to 1000 are inserted into a simple search tree in this order. What does it look like?
- [ ] like a full tree with a height of 10 :: For this, one would have to insert them in a clever order.
- [x] like a linked list with a height of 1000 :: Yes. Each number goes to the right.
- [ ] That depends on chance :: The shape depends only on the order of the insertions.
why: That is why there are trees that balance themselves.

Q: In which order do you free a tree?
- [ ] pre-order :: Then the arrows to the subtrees are already gone.
- [x] post-order :: Yes. First both subtrees, and then the node itself.
- [ ] in any order :: Not if the arrows lie in the nodes.
why: Whoever still needs something must not free it yet.

Q: The node to be removed has two children. Who takes its place?
- [ ] always its left child :: This one may have a right subtree of its own, and there would be no room for it.
- [x] the smallest value of the right subtree :: Yes. Or the largest one of the left subtree. Both fit between the two sides.
- [ ] a new empty node :: Then the search would not know where to go on.
why: It must be larger than everything on the left, and smaller than everything on the right.

Q: When do you prefer a tree to a hash table?
- [ ] if one only looks for exact keys :: For this, the hash table is faster.
- [x] if one often needs "all from a to b", or the next larger one :: Yes. The tree knows the order.
- [ ] if there are fewer than ten entries :: Then a simple array is enough.
why: Order is what a hash table gives up.
```

## Summary [Core]

::: summary
- A tree is a node with two (or more) subtrees. That is why its functions are recursive.
- In a search tree, everything on the left is smaller, and everything on the right is larger. Searching goes down one single path.
- Pre-order, in-order, post-order: the node comes first, in the middle, or last. In-order gives the sorted order, and post-order is for freeing.
- The number of steps is the height. With a good shape, it is O(log n), and with sorted input O(n).
- Trees are right if the data changes and the order counts.

| To do this | Write this |
|---|---|
| search | `while (n && n->value != x) n = x < n->value ? n->left : n->right;` |
| the arrow to a node | the same with `struct node **`, and `&(*arrow)->left` |
| a function for the whole tree | `if (n == NULL) return ...;`, then both subtrees, then combine |
| sorted output | left, print, right |
| free | left, right, `free(n)` |
| many children | `child` and `sibling` |
:::

A tree that turns into a list is no good. In the next chapter, you will see trees that repair their shape when one side becomes too long. And you will meet a tree that has no arrows at all, and lies in an ordinary array. It always knows who is the most important one.
