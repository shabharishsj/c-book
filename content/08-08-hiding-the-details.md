# Hiding the details

You have been using a structure for a long time without noticing it. Do you remember `fgets(line, sizeof line, stdin)`? And `fprintf(stderr, ...)`? `stdin` and `stderr` are pointers. To what?

```c file=what-is-file.c varying-output
#include <stdio.h>

int main(void)
{
    FILE *where = stderr;

    printf("stderr is a pointer to something with %zu bytes\n", sizeof *where);
    return 0;
}
```

```output for=what-is-file.c
stderr is a pointer to something with 216 bytes
```

`FILE` is a structure, with buffers, positions, flags and much more. On a different system, it looks completely different. And you did not have to know anything about it! You have simply handed the pointer on to functions that know their way around.

(On Linux, the description of `FILE` stands in the header files, so `sizeof` works, and one *could* look inside. But nobody does it, because on another system, it would be wrong.)

That you do not know the inside is no disadvantage. It is the most successful idea in the design of large programs: **whoever uses a thing should not have to know its inside, and best of all should not be *able* to look inside.** Here is how to build something like this yourself.

::: goals
- Know what an incomplete type is, and what one can do with it
- Write a type whose inside only its own functions know
- Let a structure point to its own type, and build a chain with it
- Decide which types are worth hiding
:::

## A type that is only half known [Core]

One may announce a structure without saying what is in it:

```c part
struct counter;
```

From here on, the compiler knows: there is a structure with the tag `counter`. More it does not know. This is called an **incomplete type**. What can one do with it?

| Allowed | Not allowed |
|---|---|
| `struct counter *c;` a pointer to it | `struct counter c;` a variable |
| hand over and store the pointer | `c->value` access a member |
| declare functions that get or hand back such a pointer | `sizeof(struct counter)` |

You can explain it to yourself if you ask: does the compiler have to know the *size* or the *inside* for it? Every address has 8 bytes, no matter what lies there. But for a variable, it would have to reserve memory, and how much?

If you try it anyway, you see messages that you should recognise:

```c file=incomplete.c should-fail
#include <stdio.h>

struct counter;

int main(void)
{
    struct counter c;
    struct counter *p = NULL;

    p->value = 5;
    printf("%zu\n", sizeof *p);
    return 0;
}
```

```output for=incomplete.c tool=compiler
incomplete.c: In function ‘main’:
incomplete.c:7:20: error: storage size of ‘c’ isn’t known
    7 |     struct counter c;
      |                    ^
incomplete.c:10:6: error: invalid use of undefined type ‘struct counter’
   10 |     p->value = 5;
      |      ^~
incomplete.c:11:28: error: invalid application of ‘sizeof’ to incomplete type ‘struct counter’
   11 |     printf("%zu\n", sizeof *p);
      |                            ^
incomplete.c:7:20: warning: unused variable ‘c’ [-Wunused-variable]
    7 |     struct counter c;
      |                    ^
```

"storage size isn't known", "undefined type", "incomplete type": all three mean the same. The compiler has seen only the name, and not the description.

## A type with a locked door [Core]

What looks like a restriction is the trick. If the user of a type sees only the announcement, they *cannot* get at the inside. The compiler watches over it. This program shows it in one single file. Imagine that the last part, "the inside", lies in a file of its own that the user never sees:

```c file=counter.c
#include <stdio.h>
#include <stdlib.h>

/* ---- what everybody may know ---- */

struct counter;

struct counter *counter_new(int limit);        /* NULL if there is no memory */
void counter_free(struct counter *c);
void counter_click(struct counter *c);
int counter_value(const struct counter *c);

/* ---- the user ---- */

int main(void)
{
    struct counter *visitors = counter_new(3);

    if (visitors == NULL) {
        return 1;
    }
    for (int i = 0; i < 5; i++) {
        counter_click(visitors);
        printf("%d ", counter_value(visitors));
    }
    printf("\n");
    counter_free(visitors);
    return 0;
}

/* ---- the inside, only for the maker ---- */

struct counter {
    int value;
    int limit;
};

struct counter *counter_new(int limit)
{
    struct counter *c = calloc(1, sizeof *c);

    if (c != NULL) {
        c->limit = limit;
    }
    return c;
}

void counter_free(struct counter *c)
{
    free(c);
}

void counter_click(struct counter *c)
{
    if (c->value < c->limit) {
        c->value++;
    }
}

int counter_value(const struct counter *c)
{
    return c->value;
}
```

```output for=counter.c
1 2 3 3 3
```

(`calloc` sets everything to 0, so `value` begins with 0.) In `main`, `visitors->value = 100` would be an error, because the compiler has not seen the description at this place. So the user can change the value only with `counter_click`, and this function never goes beyond the limit. Such a type is called **opaque**: one cannot see through it. The pointer to it is often called a **handle**.

Here, everything is in one file, and so somebody could still move the description up. In real projects, the inside is in a separate file, and the announcements are in a file that everybody includes with `#include`, like `stdio.h`. How this is done is shown in [Header files](09-07-header-files.md) and [Designing modules](09-13-designing-modules.md). The principle is exactly this one.

What do you gain?

- **The rules are kept.** Only four functions can change the counter. If there is something wrong with the value, you only have to search in these four.
- **The inside can be changed.** Suppose that tomorrow, the counter is to store the time of the last click as well, or its members get other names. As long as the four prototypes stay the same, no user has to change a single line.
- **There is less to understand.** Four functions, and not all the members and their connections.

What does it cost? The user cannot create a variable, because they do not know the size. So `counter_new` has to get the memory, mostly with `malloc`. And for every value, there must be a function.

```layers alt="The user knows only the names of the functions and a pointer. Behind them are the functions with their code, and only these know the members of the structure."
The user | has `struct counter *visitors` | calls functions, and knows no members
The functions | `counter_new`, `counter_click`, `counter_value`, `counter_free` | keep the rules
The inside | `value`, `limit` | can be changed at any time
```

::: mental-model The cloakroom
In the theatre, you hand in your coat, and get a number. The number alone does not keep you warm. But if you show it to the people there, somebody fetches your coat. Where it was hanging, and whether they moved it during the performance, is none of your business.

The number is the handle, and the people in the cloakroom are the functions.

**Where this breaks down:** in the theatre, visitors cannot get to the coats. In C, somebody who really wants to can: with `(unsigned char *)visitors`, one can read the bytes of every structure. So this protects against mistakes, and not against somebody who breaks the rules on purpose.
:::

```quiz
Q: Your program knows only `struct engine;` and the prototype `struct engine *engine_new(void);`. Which line does the compiler accept?
- [ ] `struct engine e = {0};` :: How large should `e` be? The compiler does not know.
- [x] `struct engine *e = engine_new();` :: Yes. An address always has the same size.
- [ ] `engine_ptr->speed = 5;` :: It knows no member of the name `speed`.
why: A pointer to an incomplete type is fine, as long as nobody follows it.
```

## A structure that points to its own kind [Core]

Within its own braces, a structure is also still incomplete: its description is not finished yet. So it cannot contain *itself*. That would make no sense anyway: a box in which there is a box of the same size, in which...

But it can contain a **pointer** to its own type. And with that, one can build chains:

```c file=chain.c
#include <stdio.h>

struct station {
    const char *name;
    struct station *next;       /* NULL: the last one */
};

int main(void)
{
    struct station harbour = {"Harbour", NULL};
    struct station museum = {"Museum", &harbour};
    struct station airport = {"Airport", &museum};

    for (const struct station *s = &airport; s != NULL; s = s->next) {
        printf("%s%s", s->name, s->next != NULL ? " -> " : "\n");
    }

    /* a new stop between Museum and Harbour */
    struct station park = {"Park", museum.next};

    museum.next = &park;
    for (const struct station *s = &airport; s != NULL; s = s->next) {
        printf("%s%s", s->name, s->next != NULL ? " -> " : "\n");
    }
    return 0;
}
```

```output for=chain.c
Airport -> Museum -> Harbour
Airport -> Museum -> Park -> Harbour
```

(In the picture, each arrow ends at the first member of a station. As always, this means the whole station.)

```memory-diagram title="The chain after the insertion"
# Each element knows only the next one
[airport]
name | 1000 | "Airport"
next | 1008 | 1100 -> museum.name
[museum]
name | 1100 | "Museum"
next | 1108 | 1200 -> park.name
[park]
name | 1200 | "Park"
next | 1208 | 1300 -> harbour.name
[harbour]
name | 1300 | "Harbour"
next | 1308 | NULL
```

This is called a **linked list**. Read the `for` loop carefully, because you will see it a thousand times: *begin at the first one, as long as there is one, go on to the next one.*

Compare the insertion with an array: there, you would have to move all later elements. Here, two pointers are changed, and it does not matter how long the list is. In return, there is no `list[5]`: whoever wants to get to the sixth element has to go through the first five. And you know from [cache and memory](07-08-virtual-memory-and-cache.md) that arrays are much faster to go through. In [Part 14](14-03-linked-list.md), you will build linked lists properly, with all their variants.

If two *different* structures point to each other, the announcement helps again:

```c part
struct room;                    /* there will be one */

struct person {
    const char *name;
    struct room *lives_in;
};

struct room {
    int number;
    struct person *guest;
};
```

The first line tells the compiler that `struct room` will come. Inside a structure, it would even accept the unknown name without this line. But in the parameters of a function, it would not. If `void move(struct room *r);` stands before any other mention of `struct room`, the compiler takes it for a different, new type that exists only in this one line. Then every call gives a strange error. So make it a habit to announce the type first.

## What is worth hiding? [Core]

Not everything. A structure whose members everybody may see and change is called *open*, as in all the chapters before. A `struct point` with `x` and `y` has no secret and no rules: every combination of values is allowed. To write `point_get_x(p)` for it would only be a nuisance.

```flow alt="Are there rules between the members, for example count is never larger than capacity? If no, an open structure. If yes: do other people use the type, or will the inside probably change? Then an opaque type. Otherwise an open structure with functions, and the agreement to use only these."
Are there rules between the members, such as "`count` is never above `capacity`"? -no-> An open structure
Are there rules between the members, such as "`count` is never above `capacity`"? -yes-> Do other people use the type, or will its inside change? -yes-> An opaque type
Do other people use the type, or will its inside change? -no-> An open structure, plus functions for changing it
```

In between is the form that you know from `struct int_list` in [Structs in functions](08-02-structs-in-functions.md): everybody sees the members, but there are functions for changing them. This is an agreement, and not a door. In return, one can put the list onto the stack, without `malloc`.

::: in-firmware Handles without malloc
In programs for small devices, there is often no heap. Then a function such as `counter_new` cannot simply fetch memory. There are two usual ways out. Either the maker has a fixed array, for example `static struct counter counters[4];`, and `counter_new` hands back the address of the next element that is not in use. Or the user provides memory of a sufficient size, whose inside they are not meant to touch. FreeRTOS, a small operating system for chips, offers both. Nearly everything that one creates with it is reached through a handle.
:::

## Mistakes everyone makes [Core]

::: mistake A structure in itself
```c file=in-itself.c should-fail
#include <stdio.h>

struct folder {
    const char *name;
    struct folder parent;
};

int main(void)
{
    printf("%zu\n", sizeof(struct folder));
    return 0;
}
```

```output for=in-itself.c tool=compiler lines=1-3
in-itself.c:5:19: error: field ‘parent’ has incomplete type
    5 |     struct folder parent;
      |                   ^~~~~~
```

**What you see:** "field 'parent' has incomplete type".

**Why:** the structure is not finished until the closing brace. And how large should it be? 8 bytes for the pointer `name`, plus the size of a folder, which contains again 8 bytes and a folder, and so on without an end.

**Fixed:** `struct folder *parent;`

**How to avoid it:** if one thing of a type contains others of the same type, then with a pointer.
:::

::: mistake Freeing a list and then reading on
```c file=free-list.c broken exit=any
#include <stdio.h>
#include <stdlib.h>

struct node {
    int value;
    struct node *next;
};

int main(void)
{
    struct node *first = NULL;

    for (int i = 0; i < 3; i++) {
        struct node *n = malloc(sizeof *n);

        if (n == NULL) {
            return 1;
        }
        *n = (struct node){.value = i, .next = first};
        first = n;
    }

    for (struct node *n = first; n != NULL; n = n->next) {
        free(n);
    }
    printf("done\n");
    return 0;
}
```

```output for=free-list.c tool=compiler
free-list.c: In function ‘main’:
free-list.c:23:47: warning: pointer ‘n’ used after ‘free’ [-Wuse-after-free]
   23 |     for (struct node *n = first; n != NULL; n = n->next) {
      |                                             ~~^~~~~~~~~
free-list.c:24:9: note: call to ‘free’ here
   24 |         free(n);
      |         ^~~~~~~
```

```output for=free-list.c tool=sanitizer match="heap-use-after-free on address" lines=2-3
[...]
==162182==ERROR: AddressSanitizer: heap-use-after-free on address 0x78d5769e0058 at pc 0x5e1e75ce0525 bp 0x7ffe0bcff470 sp 0x7ffe0bcff460
READ of size 8 at 0x78d5769e0058 thread T0
[...]
```

**What you see:** GCC warns. Without the sanitizer, the program can crash, or it can seem to work. The sanitizer reports a *use after free*.

**Why:** `free(n)` comes first, and then `n = n->next` reads from the memory that was just given back. There, the heap may already have stored something of its own, for example the address of the next free block, over the old `next`.

**Fixed:** remember the next one *before*:

```c part
while (first != NULL) {
    struct node *next = first->next;

    free(first);
    first = next;
}
```

**How to avoid it:** learn this loop by heart. Every linked list in C is destroyed like this.
:::

Some shorter ones:

- **`typedef struct { ...; Node *next; } Node;`** Within the braces, the name `Node` does not exist yet. Use a tag: `struct node *next;`.
- **Forgetting the last `next = NULL`.** Then the last element contains a random address, and the loop follows it. If you create elements with `calloc` or with a designated initialiser, everything that you do not mention is 0, and so `next` is `NULL`.
- **A misspelt tag**: `struct sation *next;`. The compiler does not complain in this line! It takes it as the announcement of a new, unknown structure. The error message comes only where you use `next`, perhaps a hundred lines further down.
- **Handing out the address of a member.** With `int *counter_value_address(struct counter *c)`, the user could change the value directly, and all the protection would be useless.

::: wondering
**Does an opaque type make the program slower?** A little: each access is a function call. For small functions in the same file, the compiler often puts their code directly in the place of the call. With a function in another file, it mostly cannot do that. Mostly, you do not notice it.

**How do I look inside while debugging?** GDB knows the full description, if the maker's part was compiled with `-g`. `print *visitors` shows all members.

**Is `const struct counter *` useful for an opaque type?** Yes, as a promise: this function only looks. The maker's functions have to keep it.
:::

::: tip Four functions are enough for a start
For nearly every opaque type, there is `thing_new`, `thing_free`, one or two functions that change it, and one or two that ask it something. Begin with that. Every further function is a promise that you have to keep for ever, because somebody uses it. Taking something away later is much harder than adding something.
:::

::: bug-story The day the doors were locked
OpenSSL is a library for encryption, and thousands of programs use it. For many years, its structures were open: everybody could see all their members in the header files. So everybody used them. Why call a function, if one can get at the member directly?

For the developers of OpenSSL, that became a trap. If they renamed or removed a member, some program somewhere in the world, which they did not even know, could not be compiled any more. So they could hardly change anything. In 2016, with version 1.1.0, they made most of the structures opaque: the header files now contained only the announcements, and the descriptions were hidden.

With the new version, a huge number of programs could no longer be compiled. "Definitions for some structures are strangely missing", wrote a surprised user. The parts of curl, Hadoop and many others that used these structures had to be rewritten. Each access to a member became a call of a function that OpenSSL now offered for it.

It was painful, but it was only necessary *once*. Since then, the inside belongs to the developers again. The moral: it is much easier to hide the inside from the beginning than to hide it later.
:::

## Opaque, but on the stack [Deeper]

If the user is to provide the memory, they need the size, but not the content. For this, there is a trick that one sees in some libraries. The user gets a structure that contains only an array of bytes, large enough for the hidden one. With `alignas(max_align_t)`, which you know from [Alignment](07-07-alignment.md), it begins at an address that is suitable for every type:

```c file=on-stack.c
#include <stdalign.h>
#include <stddef.h>
#include <stdio.h>

/* ---- public ---- */
enum { TIMER_BYTES = 16 };

struct timer_memory {
    alignas(max_align_t) unsigned char bytes[TIMER_BYTES];
};
struct timer;

struct timer *timer_init(struct timer_memory *memory, int seconds);
int timer_tick(struct timer *t);

int main(void)
{
    struct timer_memory memory;
    struct timer *t = timer_init(&memory, 2);

    printf("%d ", timer_tick(t));
    printf("%d ", timer_tick(t));
    printf("%d\n", timer_tick(t));
    return 0;
}

/* ---- private ---- */
struct timer {
    int left;
    int total;
};

_Static_assert(sizeof(struct timer) <= TIMER_BYTES, "TIMER_BYTES is too small");

struct timer *timer_init(struct timer_memory *memory, int seconds)
{
    struct timer *t = (struct timer *)memory->bytes;

    t->left = seconds;
    t->total = seconds;
    return t;
}

int timer_tick(struct timer *t)
{
    if (t->left > 0) {
        t->left--;
    }
    return t->left;
}
```

```output for=on-stack.c
1 0 0
```

The user has a block of 16 bytes with a strict alignment, and does not know what is in it. The `_Static_assert` guards the size.

But there is a problem, and one should know it. `bytes` was declared as an array of `unsigned char`. Strictly speaking, one must not store a `struct timer` in it. This is the same rule as with the sensor packet in [Alignment](07-07-alignment.md): the compiler may assume that a `struct timer *` never leads to an array of bytes. In practice, compilers translate this program as expected, and many libraries do the same. But the standard does not promise it. So for your own programs: take `malloc`, whose memory has no declared type, so that you may store anything in it, or an open structure with the agreement not to touch its members. Use this trick only if neither is possible.

## The exact rules [Expert]

- `struct counter;` alone on a line inside a block always announces a *new* type for this block, even if there is already a `struct counter` outside. `struct counter *p;` announces it only if the tag is still unknown.
- If a tag appears for the first time in the *parameter list* of a prototype, it is known only within this list. GCC warns: "declared inside parameter list will not be visible outside". The remedy is an announcement before it.
- The description with the braces *completes* the type. It may appear only once in the same scope. Before it, `sizeof`, following a pointer to it, and calculating with such a pointer are not allowed.
- An array without a size is an incomplete type as well. (One sees it in `extern int table[];`, the announcement of an array from another file. More in Part 9.) `void` is an incomplete type that can never be completed.
- All pointers to structures have the same size and are stored in the same way. That is why pointers to incomplete structures work at all.
- An enum cannot be announced without its constants in C17.

## Exercises [Core]

Save your answers in `my-work/08-08/`, and check them from there with
`python3 ../../tools/try.py 08-08 1`.

::: exercise 1 Predict, then change
What does this program print?

```c file=ex1-start.c
#include <stdio.h>

struct node {
    int value;
    struct node *next;
};

int main(void)
{
    struct node c = {3, NULL};
    struct node b = {2, &c};
    struct node a = {1, &b};

    printf("%d\n", a.next->value);
    printf("%d\n", a.next->next->value);
    a.next = b.next;
    for (struct node *n = &a; n != NULL; n = n->next) {
        printf("%d ", n->value);
    }
    printf("\n");
    return 0;
}
```

```output for=ex1-start.c predict
2
3
1 3
```

Save it as `ex1.c`. Add two lines in front of the loop, so that the last line is `1 3 2`. (The element `b` still exists.)

::: hint
Draw three boxes with arrows. What happens to the arrow of `a`?
:::

::: hint
After `c` should come `b`. And what must be at the end of `b`?
:::

::: solution
```c file=ex1.c
#include <stdio.h>

struct node {
    int value;
    struct node *next;
};

int main(void)
{
    struct node c = {3, NULL};
    struct node b = {2, &c};
    struct node a = {1, &b};

    printf("%d\n", a.next->value);
    printf("%d\n", a.next->next->value);
    a.next = b.next;
    c.next = &b;
    b.next = NULL;
    for (struct node *n = &a; n != NULL; n = n->next) {
        printf("%d ", n->value);
    }
    printf("\n");
    return 0;
}
```

```output for=ex1.c
2
3
1 3 2
```

If you forget `b.next = NULL`, `b` still points to `c`, and the loop runs in a circle for ever.
:::
:::

::: exercise 2 Complete the list
Complete `list_push`, which puts a new element at the front and hands back `false` if there is no memory, and `list_free`. Save the program as `ex2.c`. Valgrind should not find anything.

```c file=ex2-starter.c starter
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

struct node {
    int value;
    struct node *next;
};

/* first is the address of the pointer to the first element. */
static bool list_push(struct node **first, int value)
{
    /* your code here */
}

static void list_free(struct node *first)
{
    /* your code here */
}

int main(void)
{
    struct node *first = NULL;

    for (int i = 1; i <= 4; i++) {
        if (!list_push(&first, i * 10)) {
            list_free(first);
            return 1;
        }
    }
    for (const struct node *n = first; n != NULL; n = n->next) {
        printf("%d ", n->value);
    }
    printf("\n");
    list_free(first);
    return 0;
}
```

::: hint
In `list_push`: get memory, check, fill in both members. The old first element becomes the next one of the new element.
:::

::: hint
`n->next = *first; *first = n;` For `list_free`, the loop from the second mistake.
:::

::: solution
```c file=ex2.c
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

struct node {
    int value;
    struct node *next;
};

/* first is the address of the pointer to the first element. */
static bool list_push(struct node **first, int value)
{
    struct node *n = malloc(sizeof *n);

    if (n == NULL) {
        return false;
    }
    n->value = value;
    n->next = *first;
    *first = n;
    return true;
}

static void list_free(struct node *first)
{
    while (first != NULL) {
        struct node *next = first->next;

        free(first);
        first = next;
    }
}

int main(void)
{
    struct node *first = NULL;

    for (int i = 1; i <= 4; i++) {
        if (!list_push(&first, i * 10)) {
            list_free(first);
            return 1;
        }
    }
    for (const struct node *n = first; n != NULL; n = n->next) {
        printf("%d ", n->value);
    }
    printf("\n");
    list_free(first);
    return 0;
}
```

```output for=ex2.c
40 30 20 10
```

The order is turned round, because each element is put at the front.
:::
:::

::: exercise 3 Repair the piggy bank
The type should be opaque, and nobody should be able to take out more than is in it. The program should print `50`, then `refused`, then `50`. The user's part (`main`) goes about it in the wrong way altogether, so rewrite it with the functions. The maker's part has two mistakes, both in `bank_new`: one is about the size, and one about the first value. (The wrong size does no harm by chance at the moment, but it would as soon as the structure gets more members.) The prototypes are right. Save it as `ex3.c`.

```c file=ex3-starter.c starter
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

struct bank;

struct bank *bank_new(void);
void bank_free(struct bank *b);
void bank_put(struct bank *b, int cents);
bool bank_take(struct bank *b, int cents);
int bank_cents(const struct bank *b);

int main(void)
{
    struct bank b;

    b.cents = 50;
    printf("%d\n", bank_cents(&b));
    if (!bank_take(&b, 80)) {
        printf("refused\n");
    }
    printf("%d\n", bank_cents(&b));
    return 0;
}

struct bank {
    int cents;
};

struct bank *bank_new(void)
{
    return malloc(sizeof(struct bank *));
}

void bank_free(struct bank *b)
{
    free(b);
}

void bank_put(struct bank *b, int cents)
{
    if (cents > 0) {
        b->cents += cents;
    }
}

bool bank_take(struct bank *b, int cents)
{
    if (cents < 0 || cents > b->cents) {
        return false;
    }
    b->cents -= cents;
    return true;
}

int bank_cents(const struct bank *b)
{
    return b->cents;
}
```

::: hint
The user has to get a bank from `bank_new`, check it, use only functions, and give it back in the end.
:::

::: hint
In `bank_new`: how many bytes does it request, and what is in them?
:::

::: solution
```c file=ex3.c
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

struct bank;

struct bank *bank_new(void);
void bank_free(struct bank *b);
void bank_put(struct bank *b, int cents);
bool bank_take(struct bank *b, int cents);
int bank_cents(const struct bank *b);

int main(void)
{
    struct bank *b = bank_new();

    if (b == NULL) {
        return 1;
    }
    bank_put(b, 50);
    printf("%d\n", bank_cents(b));
    if (!bank_take(b, 80)) {
        printf("refused\n");
    }
    printf("%d\n", bank_cents(b));
    bank_free(b);
    return 0;
}

struct bank {
    int cents;
};

struct bank *bank_new(void)
{
    return calloc(1, sizeof(struct bank));
}

void bank_free(struct bank *b)
{
    free(b);
}

void bank_put(struct bank *b, int cents)
{
    if (cents > 0) {
        b->cents += cents;
    }
}

bool bank_take(struct bank *b, int cents)
{
    if (cents < 0 || cents > b->cents) {
        return false;
    }
    b->cents -= cents;
    return true;
}

int bank_cents(const struct bank *b)
{
    return b->cents;
}
```

```output for=ex3.c
50
refused
50
```

The size of the pointer happened to be enough here (8 bytes for one `int`), so no tool would have found it. But the content was not set to 0.
:::
:::

::: exercise 4 From an empty file
Write an opaque type `struct stack` for `int` values that grows as needed. The upper part of the file `ex4.c` contains only the announcement, the prototypes and `main`:

- `struct stack *stack_new(void)`
- `void stack_free(struct stack *s)`, also for `NULL`
- `bool stack_push(struct stack *s, int value)`; `false` if there is no memory
- `bool stack_pop(struct stack *s, int *value)`; `false` if the stack is empty
- `size_t stack_count(const struct stack *s)`

`main` pushes the numbers 1 to 100, checks with `assert` that there are 100, takes three off, and prints them:

```
100 99 98
97 left
```

::: hint
The inside: `int *items; size_t count; size_t capacity;`. You know `push` from the growing list.
:::

::: hint
`stack_free` frees two things. In which order?
:::

::: solution
```c file=ex4.c
#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

struct stack;

struct stack *stack_new(void);                  /* NULL if there is no memory */
void stack_free(struct stack *s);
bool stack_push(struct stack *s, int value);    /* false if there is no memory */
bool stack_pop(struct stack *s, int *value);    /* false if it is empty */
size_t stack_count(const struct stack *s);

int main(void)
{
    struct stack *s = stack_new();
    int value = 0;

    if (s == NULL) {
        return 1;
    }
    assert(!stack_pop(s, &value));
    for (int i = 1; i <= 100; i++) {
        if (!stack_push(s, i)) {
            stack_free(s);
            return 1;
        }
    }
    assert(stack_count(s) == 100);
    for (int i = 0; i < 3 && stack_pop(s, &value); i++) {
        printf("%d%s", value, i < 2 ? " " : "\n");
    }
    printf("%zu left\n", stack_count(s));
    stack_free(s);
    return 0;
}

/* ---- the inside ---- */

struct stack {
    int *items;
    size_t count;
    size_t capacity;
};

struct stack *stack_new(void)
{
    return calloc(1, sizeof(struct stack));
}

void stack_free(struct stack *s)
{
    if (s != NULL) {
        free(s->items);
        free(s);
    }
}

bool stack_push(struct stack *s, int value)
{
    if (s->count == s->capacity) {
        size_t capacity = s->capacity == 0 ? 8 : s->capacity * 2;

        if (capacity > SIZE_MAX / sizeof *s->items) {
            return false;
        }

        int *larger = realloc(s->items, capacity * sizeof *larger);

        if (larger == NULL) {
            return false;
        }
        s->items = larger;
        s->capacity = capacity;
    }
    s->items[s->count] = value;
    s->count++;
    return true;
}

bool stack_pop(struct stack *s, int *value)
{
    if (s->count == 0) {
        return false;
    }
    s->count--;
    *value = s->items[s->count];
    return true;
}

size_t stack_count(const struct stack *s)
{
    return s->count;
}
```

```output for=ex4.c
100 99 98
97 left
```

You could replace the inside with a linked list tomorrow. `main` would not notice it.
:::
:::

::: challenge 5 Who is whose boss?
In a company, every person has a boss, except for the one at the top. Create a fixed table of `struct person` with a name and a pointer to the boss:

| Name | Boss |
|---|---|
| Ada | nobody |
| Bob | Ada |
| Cleo | Ada |
| Dan | Bob |
| Eva | Dan |

The elements of the table point to other elements of the same table. Write:

- `const struct person *find(const char *name)`, `NULL` if unknown
- `int level(const struct person *p)`: 0 for the top, 1 for whoever is directly below, ...
- `const struct person *common_boss(const struct person *a, const struct person *b)`: the nearest one who is above both of them. If one of the two is above the other, this person is the answer

The program gets two names, and prints both chains and the common boss:

```
$ ./ex5 Eva Cleo
Eva -> Dan -> Bob -> Ada
Cleo -> Ada
common: Ada
$ ./ex5 Eva Bob
Eva -> Dan -> Bob -> Ada
Bob -> Ada
common: Bob
```

For an unknown name or a wrong number of arguments, it returns 1.

::: hint
Make an `enum { ADA, BOB, CLEO, DAN, EVA, PEOPLE };` for the indexes. Within a `static` table, the addresses of its own elements are already known: `static const struct person people[] = { [ADA] = {"Ada", NULL}, [BOB] = {"Bob", &people[ADA]}, ...`.
:::

::: hint
For the common boss: first let the one with the higher level go up until both are on the same level. Then both go up step by step together until they meet.
:::

::: solution
```c file=ex5.c args="Eva Cleo"
#include <stdio.h>
#include <string.h>

enum { ADA, BOB, CLEO, DAN, EVA, PEOPLE };

struct person {
    const char *name;
    const struct person *boss;      /* NULL for the one at the top */
};

static const struct person people[PEOPLE] = {
    [ADA] = {"Ada", NULL},
    [BOB] = {"Bob", &people[ADA]},
    [CLEO] = {"Cleo", &people[ADA]},
    [DAN] = {"Dan", &people[BOB]},
    [EVA] = {"Eva", &people[DAN]}
};

static const struct person *find(const char *name)
{
    for (int i = 0; i < PEOPLE; i++) {
        if (strcmp(people[i].name, name) == 0) {
            return &people[i];
        }
    }
    return NULL;
}

static int level(const struct person *p)
{
    int steps = 0;

    while (p->boss != NULL) {
        p = p->boss;
        steps++;
    }
    return steps;
}

static const struct person *common_boss(const struct person *a, const struct person *b)
{
    int level_a = level(a);
    int level_b = level(b);

    for (; level_a > level_b; level_a--) {
        a = a->boss;
    }
    for (; level_b > level_a; level_b--) {
        b = b->boss;
    }
    while (a != b) {
        a = a->boss;
        b = b->boss;
    }
    return a;
}

static void print_chain(const struct person *p)
{
    for (; p != NULL; p = p->boss) {
        printf("%s%s", p->name, p->boss != NULL ? " -> " : "\n");
    }
}

int main(int argc, char *argv[])
{
    if (argc != 3) {
        fprintf(stderr, "Usage: ex5 name name\n");
        return 1;
    }

    const struct person *a = find(argv[1]);
    const struct person *b = find(argv[2]);

    if (a == NULL || b == NULL) {
        fprintf(stderr, "unknown name\n");
        return 1;
    }
    print_chain(a);
    print_chain(b);
    printf("common: %s\n", common_boss(a, b)->name);
    return 0;
}
```

```output for=ex5.c
Eva -> Dan -> Bob -> Ada
Cleo -> Ada
common: Ada
```

```output for=ex5.c args="Eva Bob"
Eva -> Dan -> Bob -> Ada
Bob -> Ada
common: Bob
```

```output for=ex5.c args="Cleo Dan"
Cleo -> Ada
Dan -> Bob -> Ada
common: Ada
```

```output for=ex5.c args="Eva Zoe" exit=1
unknown name
```

This works because everybody has the same person at the top. With two separate companies, `a` and `b` would both become `NULL`, and then the last line would crash. This is a *tree*, by the way: many elements that all point upwards. The version control Git finds the common ancestor of two branches with a similar idea.
:::
:::

## Quiz [Core]

```quiz
Q: Why does `struct counter *c;` work even if the content of `struct counter` is unknown?
- [ ] The compiler guesses the size :: It does not guess. Where it needs the size, it reports an error.
- [x] An address always has the same size, no matter what lies there :: Yes. Only following it needs the description.
- [ ] The linker fills in the missing part later :: The size must be known when translating.
why: You can know where somebody lives without having seen their flat.

Q: What is the most important advantage of an opaque type?
- [ ] It is faster than an open structure :: Mostly, it is a little slower.
- [ ] It is protected against attackers :: It protects against mistakes, and not against malice.
- [x] The inside can be changed without the users having to change their code :: Yes, and nobody can break the rules between the members.
why: What nobody sees, nobody relies on.

Q: How do you go through a linked list?
- [x] `for (n = first; n != NULL; n = n->next)` :: Yes. From one to the next, until there is none left.
- [ ] `for (int i = 0; i < count; i++) list[i]` :: The elements do not lie one behind the other, so an index does not help.
- [ ] `for (n = first; n->next != NULL; n++)` :: `n++` goes to the neighbouring memory, and not to the next element.
why: Each element only knows where the next one is.

Q: How do you free a linked list?
- [ ] `free(first);` :: This frees only the first element, and the others are lost.
- [x] Remember `next`, then free the element, then go on :: Yes, in this order.
- [ ] Free an element, then go to `n->next` :: This reads memory that has already been given back.
why: After `free`, one must not look into the element any more.
```

## Summary [Core]

::: summary
- `struct thing;` announces a type without its content: an incomplete type. You can have pointers to it, but no variables of it, and you cannot access its members.
- If users see only the announcement, the type is opaque. Only its own functions know the inside.
- This protects rules between the members, and lets you change the inside later. The price: functions for everything, and mostly `malloc`.
- A structure cannot contain itself, but a pointer to its own type. This is how linked lists are built.
- When freeing a list: first remember `next`.

| To do this | Write this |
|---|---|
| announce | `struct counter;` |
| create, destroy | `counter_new()`, `counter_free(c)` |
| point to the same type | `struct node { int value; struct node *next; };` |
| go through a list | `for (n = first; n != NULL; n = n->next)` |
| insert the element `n` behind the element `p` | `n->next = p->next; p->next = n;` |
:::

Each element of our lists was a small box of a fixed size. But a message has sometimes 3 bytes and sometimes 3000. Can a structure have a different length each time? And if a list element is *inside* of a larger structure, how do you get from the one back to the other? The next chapter shows two techniques without which the Linux kernel could not be imagined.
