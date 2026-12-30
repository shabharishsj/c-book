# Structs in functions

Which of these two functions puts the clock forward?

```c file=which-one.c
#include <stdio.h>

struct clock {
    int hour;
    int minute;
};

void forward_a(struct clock c)
{
    c.minute += 5;
}

void forward_b(struct clock *c)
{
    c->minute += 5;
}

int main(void)
{
    struct clock kitchen = {10, 30};

    forward_a(kitchen);
    printf("%02d:%02d\n", kitchen.hour, kitchen.minute);
    forward_b(&kitchen);
    printf("%02d:%02d\n", kitchen.hour, kitchen.minute);
    return 0;
}
```

```output for=which-one.c
10:30
10:35
```

You can answer this with what you know from [the swap example](06-02-the-swap-example.md). A structure is handed over like an `int`: as a **copy**. That is different from an array. `forward_a` puts a copy of the clock forward, and throws it away. `forward_b` gets the address, and reaches the original.

New in this program is only the small arrow, `->`. You will write it more often than any other operator in C.

::: goals
- Hand over structures as a copy or as an address, and choose with a reason
- Use the arrow `->`
- Put structures inside of structures
- Write the growing list as *one* structure, with functions of its own
:::

## A copy, or the address? [Core]

| | `void f(struct clock c)` | `void f(struct clock *c)` |
|---|---|---|
| what is handed over | a copy of all members | 8 bytes, the address |
| can change the original | no | yes |
| call | `f(kitchen)` | `f(&kitchen)` |
| member | `c.minute` | `c->minute` |

**Small structures that are only read** can be handed over as a copy: a point, a time, a colour. That is safe and simple.

**Large structures** are handed over as an address. A structure with a `char text[1000]` would otherwise be copied onto the stack with each call. If the function only reads, `const` belongs in front: `const struct message *m`.

**If the function should change it**, it needs the address in any case.

And a function can also hand back a structure. This is a very clean way to deliver *several* results at once:

```c file=divide.c
#include <stdio.h>

struct division {
    int quotient;
    int rest;
};

struct division divide(int a, int b)
{
    return (struct division){.quotient = a / b, .rest = a % b};
}

int main(void)
{
    struct division d = divide(17, 5);

    printf("%d, rest %d\n", d.quotient, d.rest);
    return 0;
}
```

```output for=divide.c
3, rest 2
```

The form `(struct division){...}` is new: the type in round brackets, and behind it the values in braces, written as in a declaration, with or without the names of the members. It creates a structure without a name, right in the place where you need it. It is called a *compound literal*, and the next chapter says more about it. You could also declare a variable, `struct division d = {a / b, a % b};`, and then `return d;`.

Handing back a structure is safe, in contrast to handing back a pointer to a local variable: the whole content is copied.

## The arrow [Core]

If `c` is a pointer to a structure, then `*c` is the structure, and `(*c).minute` is one of its members. The round brackets are necessary. Without them, the dot would come first, and then the star. Since one needs this all the time, there is an abbreviation:

**`c->minute` means `(*c).minute`.**

Read it as: "go where `c` points, and take the minute there". So the rule is simple:

- On the left stands a **structure**: dot.
- On the left stands a **pointer** to one: arrow.

```memory-diagram for=which-one.c title="forward_b reaches the original"
# In forward_b, before the change | 15
[main]
kitchen.hour | 0x7fffffffe540 | 10
kitchen.minute | 0x7fffffffe544 | 30
[forward_b]
c | 0x7fffffffe528 | 0x7fffffffe540 -> main.kitchen.hour
```

`c` points to the whole structure. The arrow in the picture ends at the first member, because the structure begins there: both have the same address.

If you mix up the two, the compiler helps you:

```c file=arrow.c should-fail
#include <stdio.h>

struct clock {
    int hour;
    int minute;
};

int main(void)
{
    struct clock kitchen = {10, 30};
    struct clock *p = &kitchen;

    printf("%d %d\n", p.hour, kitchen->minute);
    return 0;
}
```

```output for=arrow.c tool=compiler
arrow.c: In function ‘main’:
arrow.c:13:24: error: ‘p’ is a pointer; did you mean to use ‘->’?
   13 |     printf("%d %d\n", p.hour, kitchen->minute);
      |                        ^
      |                        ->
arrow.c:13:38: error: invalid type argument of ‘->’ (have ‘struct clock’)
   13 |     printf("%d %d\n", p.hour, kitchen->minute);
      |                                      ^~
arrow.c:11:19: warning: variable ‘p’ set but not used [-Wunused-but-set-variable]
   11 |     struct clock *p = &kitchen;
      |                   ^
```

The first message says it directly: "did you mean to use '->'?" The second one is about the opposite mistake: `kitchen` is a structure and no pointer, so the arrow is wrong there. (The warning is only a consequence of the first mistake.)

::: mental-model The card, a photocopy, and a note
You want somebody to look at an index card. You can give them a *photocopy*: they can scribble on it as they like, and your card stays clean. Or you give them a note: "It is in drawer 5." Then they go there and work with the original.

For a small card, a photocopy is quickly made. Nobody copies a folder with a thousand pages just so that somebody can look up the title.

**Where this breaks down:** "your card stays clean" is not always enough. Suppose that on the card stands "see drawer 7". The photocopy says the same. Whoever has it can go to drawer 7 and change what lies there. So if a structure contains a *pointer*, both copies lead to the same target. That is the most dangerous point of this chapter.
:::

```quiz
Q: `struct clock *p = &kitchen;` How do you set the hour to 0?
- [x] `p->hour = 0;` :: Yes, short for `(*p).hour = 0;`.
- [ ] `p.hour = 0;` :: `p` is a pointer, and it has no members.
- [ ] `*p.hour = 0;` :: The dot binds more tightly: this means `*(p.hour)`.
why: Pointer on the left: arrow.
```

## Structures inside of structures [Core]

A member can be a structure itself:

```c file=nested.c
#include <stdio.h>

struct clock {
    int hour;
    int minute;
};

struct meeting {
    const char *title;
    struct clock start;
    struct clock end;
};

static int minutes(struct clock c)
{
    return c.hour * 60 + c.minute;
}

int duration(const struct meeting *m)
{
    return minutes(m->end) - minutes(m->start);
}

int main(void)
{
    struct meeting m = {
        .title = "Planning",
        .start = {9, 30},
        .end = {.hour = 11, .minute = 15}
    };

    m.end.hour = 12;
    printf("%s: %d minutes\n", m.title, duration(&m));
    return 0;
}
```

```output for=nested.c
Planning: 165 minutes
```

`m.end.hour` is read from left to right: take the meeting `m`, take its member `end`, and take the hour of that. The two times lie completely *inside* of the meeting. No pointers are involved, and if you copy the meeting, they are copied as well.

Small types such as `struct clock` with one or two functions for them make large programs readable. `minutes` exists only once, and everybody who needs a time uses it.

## Copying and comparing [Core]

An assignment copies all members, one by one. For numbers and for arrays *in* the structure, that is exactly right. But with pointers, only the *address* is copied:

```c file=shallow.c broken
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

struct person {
    char *name;
    int age;
};

int main(void)
{
    struct person a = {malloc(10), 36};

    if (a.name == NULL) {
        return 1;
    }
    strcpy(a.name, "Ada");

    struct person b = a;

    b.age = 5;
    strcpy(b.name, "Bob");
    printf("%s %d\n", a.name, a.age);
    printf("%s %d\n", b.name, b.age);
    free(a.name);
    return 0;
}
```

```output for=shallow.c
Bob 36
Bob 5
```

Ada is now called Bob! The two ages are independent, but there is only *one* name on the heap, and both structures lead to it:

```memory-diagram title="After struct person b = a: two structures, one name"
# Both name members contain the same address
[main]
a.name | 1000 | 5000 -> heap.text
a.age | 1008 | 36
b.name | 1016 | 5000 -> heap.text
b.age | 1024 | 5
[heap]
text | 5000 | "Bob"
```

This is called a **shallow copy**. And there is a second problem. Normally, each person should give back its own name with `free`. But `free(a.name)` and `free(b.name)` would be a double free, since both are the same address.

So as soon as a structure *owns* something on the heap, assigning is dangerous. Then write two functions. One copies the name as well, into new memory. This is a **deep copy**. The other one gives everything back:

```c
/* Hands back false if there is no memory. */
bool person_copy(struct person *to, const struct person *from)
{
    char *name = malloc(strlen(from->name) + 1);

    if (name == NULL) {
        return false;
    }
    strcpy(name, from->name);
    to->name = name;
    to->age = from->age;
    return true;
}

void person_free(struct person *p)
{
    free(p->name);
    p->name = NULL;
}
```

You cannot compare structures with `==`. [`memcmp`](06-11-memory-functions.md) is not suitable, either. It compares all bytes, also those in the gaps between the members, and these can contain anything. So compare member by member, and decide yourself what "equal" means:

```c
bool same_clock(struct clock a, struct clock b)
{
    return a.hour == b.hour && a.minute == b.minute;
}
```

## A list in one piece [Core]

Do you remember the call `append(&list, &count, &capacity, value)` with [its three addresses](07-03-growing-memory-safely.md)? Here is the promised relief:

```c file=int-list.c
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

struct int_list {
    int *items;         /* owned by the list */
    size_t count;
    size_t capacity;
};

bool int_list_add(struct int_list *list, int value)
{
    if (list->count == list->capacity) {
        size_t capacity = list->capacity == 0 ? 4 : list->capacity * 2;

        if (capacity > SIZE_MAX / sizeof *list->items) {
            return false;
        }

        int *larger = realloc(list->items, capacity * sizeof *larger);

        if (larger == NULL) {
            return false;
        }
        list->items = larger;
        list->capacity = capacity;
    }
    list->items[list->count] = value;
    list->count++;
    return true;
}

void int_list_free(struct int_list *list)
{
    free(list->items);
    *list = (struct int_list){0};
}

int main(void)
{
    struct int_list squares = {0};

    for (int i = 1; i <= 6; i++) {
        if (!int_list_add(&squares, i * i)) {
            int_list_free(&squares);
            return 1;
        }
    }
    for (size_t i = 0; i < squares.count; i++) {
        printf("%d ", squares.items[i]);
    }
    printf("\n");
    int_list_free(&squares);
    return 0;
}
```

```output for=int-list.c
1 4 9 16 25 36
```

In `int_list_free`, the line `*list = (struct int_list){0};` sets all three members at once: the pointer to `NULL`, and both numbers to 0. So the list is empty again, and could even be used again.

Compare it with the old version: no `**` any more, one parameter in place of three, and nobody can hand over the count of one list together with the pointer of another one.

This form is the most important pattern for larger C programs: **one structure, and a family of functions whose first parameter is a pointer to it.** All names begin with the same word. An empty list is simply `{0}`. (Some other languages have a construct of their own for this, called a *class*. In C, you build it yourself.)

```flow alt="How do I hand over a structure? Should the function change it? Then a pointer. If not: is it small, up to about 16 bytes? Then a copy. Otherwise a pointer to const."
Should the function change the structure? -yes-> Its address: `struct thing *t`
Should the function change the structure? -no-> Is it small, so is `sizeof` at most about 16? -yes-> A copy: `struct thing t`
Is it small, so is `sizeof` at most about 16? -no-> Its address, but only for reading: `const struct thing *t`
```

::: in-firmware One structure for each connection
The companies that make chips also deliver C functions for using them. Nearly all of these are built in this way. For example, a chip can have several connections over which it sends data to other devices. For each one, there is a structure with its settings and its state. Every function gets the address of this structure first: `HAL_UART_Transmit(&huart1, data, length, timeout);` sends data over the connection number 1. (*UART* is the name of this kind of connection.) Because everything that the functions have to remember is in the structure and not in `static` variables, the same code can serve five connections at the same time.
:::

## Mistakes everyone makes [Core]

::: mistake Changing the copy
```c file=change-copy.c broken
#include <stdio.h>

struct player {
    const char *name;
    int points;
};

int main(void)
{
    struct player players[] = {{"Ada", 5}, {"Bob", 7}};

    for (int i = 0; i < 2; i++) {
        struct player p = players[i];

        p.points += 10;
    }
    printf("%d %d\n", players[0].points, players[1].points);
    return 0;
}
```

```output for=change-copy.c
5 7
```

**What you see:** nobody got any points.

**Why:** `p` is a copy of the element. It is changed and thrown away, in each iteration.

**Fixed:** `struct player *p = &players[i]; p->points += 10;`

**How to avoid it:** if you want to change something in an array, take the address of the element. Write `struct player p = players[i];` only if you want to read `p` and not change the element.
:::

::: mistake A pointer without a structure
```c file=no-target.c broken exit=any
#include <stdio.h>

struct clock {
    int hour;
    int minute;
};

int main(void)
{
    struct clock *c;

    c->hour = 10;
    printf("%d\n", c->hour);
    return 0;
}
```

```output for=no-target.c tool=compiler
no-target.c: In function ‘main’:
no-target.c:12:13: warning: ‘c’ is used uninitialized [-Wuninitialized]
   12 |     c->hour = 10;
      |     ~~~~~~~~^~~~
no-target.c:10:19: note: ‘c’ was declared here
   10 |     struct clock *c;
      |                   ^
```

**What you see:** a warning, and mostly a crash.

**Why:** there is only a pointer, and no clock. The arrow follows a random address.

**Fixed:** make a clock first, and then a pointer to it: `struct clock kitchen = {0};` and `struct clock *c = &kitchen;`.

**How to avoid it:** mostly, you do not need a pointer *variable* at all. If a function has the parameter `struct clock *c`, declare a structure and hand over its address: `forward_b(&kitchen);`.
:::

Some shorter ones:

- **Misreading `&p->hour`.** It is not the address of `p`. The arrow comes first, and then the `&`, so it is the address of the member `hour`. That is what you need for `scanf("%d", &p->hour)`.
- **Misreading `*p->name`.** Here, too, the arrow comes first. `p->name` is the address of the first letter, and the star follows it. So this is a single `char`, the first letter. For the whole name, write `p->name`.
- **`malloc(sizeof(struct clock *))`.** This is only 8 bytes. Write `struct clock *c = malloc(sizeof *c);`, and you always get the size of the structure.
- **Freeing only the structure.** First free what it owns, and then the structure itself.

::: wondering
**Is a copy slow?** For a structure of 16 bytes: no. On a 64-bit PC, it travels in two registers, like two numbers. For 1000 bytes with each call: yes, one notices it.

**What if a structure contains an array? Is it copied, too?** Yes, completely. This is even the only way in C to hand over an array as a copy: put it into a structure.

**Must every function check for `NULL`?** It is a question of agreement. Many projects say: whoever calls has to hand over a valid address, and an `assert` at the beginning finds violations while testing.
:::

::: tip The first parameter
Keep to one order: the thing on which the function works comes first, then the rest. `int_list_add(&list, 5)`, `clock_forward(&clock, 5)`, `player_print(&player)`. Then every call reads like a sentence: "list, add 5".
:::

::: fun-fact A book that was out of date when it was printed
In the first edition of the famous book by Kernighan and Ritchie, from 1978, it says that one can do only two things with a structure: take its address, and access its members. Assigning it, handing it over or handing it back was not possible.

But it also says that this would change soon. And it did: when the book came into the shops, Ritchie's own compiler could already do it. He described the change in a short paper of the same year. For years, many programmers stuck to what was in the book, and in old programs, you still find structures that are copied with `memcpy`, or member by member, although a simple `=` would be enough.
:::

## Structures on the heap [Deeper]

If the structure itself is to survive its function, it lies on the heap. Then creating and destroying become a pair:

```c file=on-heap.c
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

struct person {
    char *name;    /* owned */
    int age;
};

void person_free(struct person *p)
{
    if (p != NULL) {
        free(p->name);
        free(p);
    }
}

/* The caller must give the result to person_free. NULL if there is no memory. */
struct person *person_new(const char *name, int age)
{
    struct person *p = calloc(1, sizeof *p);

    if (p == NULL) {
        return NULL;
    }
    p->name = malloc(strlen(name) + 1);
    if (p->name == NULL) {
        person_free(p);
        return NULL;
    }
    strcpy(p->name, name);
    p->age = age;
    return p;
}

int main(void)
{
    struct person *ada = person_new("Ada", 36);

    if (ada == NULL) {
        return 1;
    }
    printf("%s is %d\n", ada->name, ada->age);
    person_free(ada);
    return 0;
}
```

```output for=on-heap.c
Ada is 36
```

With `calloc`, all bytes are 0 at first, so `p->name` is `NULL`. If the second `malloc` fails, `person_free` calls `free(NULL)`, which does nothing, and then gives back the structure. So this one function is right, no matter how far the creation got. It is the same idea as the label `cleanup` in [Ownership and memory bugs](07-04-ownership-and-memory-bugs.md): one place for giving back, and `NULL` for what does not exist yet.

## The exact rules [Expert]

- How a structure is handed over depends on the calling convention. On 64-bit Linux, structures up to 16 bytes travel in registers, and larger ones are copied onto the stack. For a result that is larger, the caller hands over a hidden address.
- With an assignment, the gaps between the members do not have to be copied.
- `a = b` is undefined if the two structures overlap partly in memory. (With normal variables, that cannot happen, but with addresses that you calculate yourself, it can.) `a = a` is allowed.
- A `const struct person *p` protects `p->age` and the pointer `p->name`, but not the letters to which `p->name` leads. `const` in C reaches only one level.
- If a structure contains a member declared as `const`, it can no longer be assigned as a whole.
- A result such as `divide(17, 5).rest` is allowed. This structure without a name exists only until the end of the whole expression. So if it contains an array, you can read an element of it in the same expression. But if you stored its address, the address would be dangling in the next line.

## Exercises [Core]

Save your answers in `my-work/08-02/`, and check them from there with
`python3 ../../tools/try.py 08-02 1`.

::: exercise 1 Predict, then change
What does this program print?

```c file=ex1-start.c
#include <stdio.h>

struct pair {
    int a;
    int b;
};

struct pair turn(struct pair p)
{
    int kept = p.a;

    p.a = p.b;
    p.b = kept;
    return p;
}

void add_one(struct pair *p)
{
    p->a++;
    p->b++;
}

int main(void)
{
    struct pair x = {1, 5};
    struct pair y = turn(x);

    add_one(&x);
    printf("%d %d\n", x.a, x.b);
    printf("%d %d\n", y.a, y.b);
    return 0;
}
```

```output for=ex1-start.c predict
2 6
5 1
```

Save it as `ex1.c`, and change only the line with `add_one`, so that the first line becomes `1 5` and the second one `6 2`.

::: hint
Does `turn` change its caller's variable?
:::

::: hint
Which of the two structures has to grow by one?
:::

::: solution
```c file=ex1.c
#include <stdio.h>

struct pair {
    int a;
    int b;
};

struct pair turn(struct pair p)
{
    int kept = p.a;

    p.a = p.b;
    p.b = kept;
    return p;
}

void add_one(struct pair *p)
{
    p->a++;
    p->b++;
}

int main(void)
{
    struct pair x = {1, 5};
    struct pair y = turn(x);

    add_one(&y);
    printf("%d %d\n", x.a, x.b);
    printf("%d %d\n", y.a, y.b);
    return 0;
}
```

```output for=ex1.c
1 5
6 2
```
:::
:::

::: exercise 2 Complete the clock
Complete the two functions. `clock_forward` puts a clock forward by any number of minutes (0 or more), also beyond midnight. `clock_before` says whether the first time is earlier than the second one on the same day. Save the program as `ex2.c`.

```c file=ex2-starter.c starter
#include <assert.h>
#include <stdbool.h>
#include <stdio.h>

struct clock {
    int hour;
    int minute;
};

void clock_forward(struct clock *c, int minutes)
{
}

bool clock_before(struct clock a, struct clock b)
{
    return false;
}

int main(void)
{
    struct clock c = {23, 50};

    clock_forward(&c, 15);
    assert(c.hour == 0 && c.minute == 5);
    clock_forward(&c, 24 * 60);
    assert(c.hour == 0 && c.minute == 5);
    clock_forward(&c, 125);
    assert(c.hour == 2 && c.minute == 10);

    assert(clock_before((struct clock){9, 59}, (struct clock){10, 0}));
    assert(!clock_before((struct clock){10, 0}, (struct clock){10, 0}));
    printf("All tests passed.\n");
    return 0;
}
```

::: hint
Calculate in minutes since midnight, and turn the result back.
:::

::: hint
`int total = (c->hour * 60 + c->minute + minutes) % (24 * 60);`
:::

::: solution
```c file=ex2.c
#include <assert.h>
#include <stdbool.h>
#include <stdio.h>

struct clock {
    int hour;
    int minute;
};

static int in_minutes(struct clock c)
{
    return c.hour * 60 + c.minute;
}

void clock_forward(struct clock *c, int minutes)
{
    int total = (in_minutes(*c) + minutes) % (24 * 60);

    c->hour = total / 60;
    c->minute = total % 60;
}

bool clock_before(struct clock a, struct clock b)
{
    return in_minutes(a) < in_minutes(b);
}

int main(void)
{
    struct clock c = {23, 50};

    clock_forward(&c, 15);
    assert(c.hour == 0 && c.minute == 5);
    clock_forward(&c, 24 * 60);
    assert(c.hour == 0 && c.minute == 5);
    clock_forward(&c, 125);
    assert(c.hour == 2 && c.minute == 10);

    assert(clock_before((struct clock){9, 59}, (struct clock){10, 0}));
    assert(!clock_before((struct clock){10, 0}, (struct clock){10, 0}));
    printf("All tests passed.\n");
    return 0;
}
```

```output for=ex2.c
All tests passed.
```
:::
:::

::: exercise 3 Repair the account
The program should print `Ada: 150` and `Bob: 50`, and then `not enough`. It has four mistakes: one is in the parameters of `transfer` (after that, some other lines must be adapted), one in its condition, one in `show`, and one in `main`. Save it as `ex3.c`.

```c file=ex3-starter.c starter
#include <stdbool.h>
#include <stdio.h>

struct account {
    const char *owner;
    int balance;
};

bool transfer(struct account from, struct account to, int amount)
{
    if (from.balance > amount) {
        return false;
    }
    from.balance -= amount;
    to.balance += amount;
    return true;
}

void show(const struct account *a)
{
    printf("%s: %d\n", a.owner, a.balance);
}

int main(void)
{
    struct account ada = {"Ada", 100};
    struct account bob = {"Bob", 100};

    transfer(bob, ada, 50);
    show(&ada);
    show(bob);
    if (!transfer(bob, ada, 500)) {
        printf("not enough\n");
    }
    return 0;
}
```

::: hint
Which of the two functions has to change its accounts, and which one only looks?
:::

::: hint
Dot or arrow? Ask in each line what stands on the left. And read the condition in `transfer` aloud.
:::

::: solution
```c file=ex3.c
#include <stdbool.h>
#include <stdio.h>

struct account {
    const char *owner;
    int balance;
};

bool transfer(struct account *from, struct account *to, int amount)
{
    if (from->balance < amount) {
        return false;
    }
    from->balance -= amount;
    to->balance += amount;
    return true;
}

void show(const struct account *a)
{
    printf("%s: %d\n", a->owner, a->balance);
}

int main(void)
{
    struct account ada = {"Ada", 100};
    struct account bob = {"Bob", 100};

    transfer(&bob, &ada, 50);
    show(&ada);
    show(&bob);
    if (!transfer(&bob, &ada, 500)) {
        printf("not enough\n");
    }
    return 0;
}
```

```output for=ex3.c
Ada: 150
Bob: 50
not enough
```

The four: copies in place of addresses in `transfer`, the wrong comparison, the dots in `show`, and the missing `&` in the second call of `show`. (A real function would also refuse a negative amount.)
:::
:::

::: exercise 4 From an empty file
Write a program `ex4.c` for rectangles. A `struct point` has `x` and `y` of the type `int`, and a `struct rect` has two points, `min` (bottom left) and `max` (top right). Write:

- `int rect_area(struct rect r)`
- `bool rect_contains(struct rect r, struct point p)`; the edge belongs to it
- `bool rect_overlap(struct rect a, struct rect b, struct rect *common)`, which hands back whether they have an area in common, and stores it in `*common`. If there is none, `*common` stays unchanged

For the rectangles from (0, 0) to (4, 3) and from (2, 1) to (6, 5), print the area of the first one, whether it contains the point (4, 3), and the common rectangle. Test with `assert` as well that (5, 5) to (6, 6) has nothing in common with the first one.

```
area 12
contains 1
common 2,1 to 4,3
```

::: hint
The common rectangle begins at the larger one of the two left edges, and ends at the smaller one of the two right edges. The same goes for the bottom and the top.
:::

::: hint
If its width or its height is not above 0, there is nothing in common. Two helpers, `smaller(a, b)` and `larger(a, b)`, make it readable.
:::

::: solution
```c file=ex4.c
#include <assert.h>
#include <stdbool.h>
#include <stdio.h>

struct point {
    int x;
    int y;
};

struct rect {
    struct point min;
    struct point max;
};

static int smaller(int a, int b)
{
    return a < b ? a : b;
}

static int larger(int a, int b)
{
    return a > b ? a : b;
}

int rect_area(struct rect r)
{
    return (r.max.x - r.min.x) * (r.max.y - r.min.y);
}

bool rect_contains(struct rect r, struct point p)
{
    return p.x >= r.min.x && p.x <= r.max.x && p.y >= r.min.y && p.y <= r.max.y;
}

bool rect_overlap(struct rect a, struct rect b, struct rect *common)
{
    struct rect r = {
        .min = {larger(a.min.x, b.min.x), larger(a.min.y, b.min.y)},
        .max = {smaller(a.max.x, b.max.x), smaller(a.max.y, b.max.y)}
    };

    if (r.min.x >= r.max.x || r.min.y >= r.max.y) {
        return false;
    }
    *common = r;
    return true;
}

int main(void)
{
    struct rect a = {{0, 0}, {4, 3}};
    struct rect b = {{2, 1}, {6, 5}};
    struct rect far_away = {{5, 5}, {6, 6}};
    struct rect common = {{0, 0}, {0, 0}};

    assert(!rect_overlap(a, far_away, &common));

    printf("area %d\n", rect_area(a));
    printf("contains %d\n", rect_contains(a, (struct point){4, 3}));
    if (rect_overlap(a, b, &common)) {
        printf("common %d,%d to %d,%d\n",
               common.min.x, common.min.y, common.max.x, common.max.y);
    }
    return 0;
}
```

```output for=ex4.c
area 12
contains 1
common 2,1 to 4,3
```

Nearly every game uses this function to find out whether two things have hit each other.
:::
:::

::: challenge 5 A list of persons
Write a list that grows and *owns* its persons. Each person has a name of any length (on the heap) and an age.

- `struct people` with `items`, `count` and `capacity`. `items` points to an array of `struct person`. So the name of person number `i` is `list->items[i].name`: first an arrow, because `list` is a pointer, and then a dot, because `items[i]` is a structure.
- `bool people_add(struct people *list, const char *name, int age)` stores a copy of the name
- `bool people_copy(struct people *to, const struct people *from)` makes a *deep* copy into an empty list
- `void people_free(struct people *list)`

The program adds Ada (36), Bob (12) and Mia (70), makes a copy, changes the first letter of the first name in the *copy* to `I`, sorts the copy by age, and prints both lists. Valgrind must not find anything.

```
original: Ada 36, Bob 12, Mia 70
copy:     Bob 12, Ida 36, Mia 70
```

::: hint
`people_copy` can simply call `people_add` for each person. If one of them fails, `people_free(to)`.
:::

::: hint
When sorting, exchanging whole persons with `=` is allowed: the owner stays the same, because each name is still in exactly one place of the list.
:::

::: solution
```c file=ex5.c
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

struct person {
    char *name;    /* owned by the list */
    int age;
};

struct people {
    struct person *items;
    size_t count;
    size_t capacity;
};

void people_free(struct people *list)
{
    for (size_t i = 0; i < list->count; i++) {
        free(list->items[i].name);
    }
    free(list->items);
    *list = (struct people){0};
}

bool people_add(struct people *list, const char *name, int age)
{
    if (list->count == list->capacity) {
        size_t capacity = list->capacity == 0 ? 4 : list->capacity * 2;

        if (capacity > SIZE_MAX / sizeof *list->items) {
            return false;
        }

        struct person *larger = realloc(list->items, capacity * sizeof *larger);

        if (larger == NULL) {
            return false;
        }
        list->items = larger;
        list->capacity = capacity;
    }

    char *copy = malloc(strlen(name) + 1);

    if (copy == NULL) {
        return false;
    }
    strcpy(copy, name);
    list->items[list->count] = (struct person){.name = copy, .age = age};
    list->count++;
    return true;
}

/* to must be empty. In case of failure, it is empty again afterwards. */
bool people_copy(struct people *to, const struct people *from)
{
    for (size_t i = 0; i < from->count; i++) {
        if (!people_add(to, from->items[i].name, from->items[i].age)) {
            people_free(to);
            return false;
        }
    }
    return true;
}

static void sort_by_age(struct people *list)
{
    for (size_t i = 1; i < list->count; i++) {
        struct person p = list->items[i];
        size_t k = i;

        while (k > 0 && list->items[k - 1].age > p.age) {
            list->items[k] = list->items[k - 1];
            k--;
        }
        list->items[k] = p;
    }
}

static void show(const char *title, const struct people *list)
{
    printf("%-9s", title);
    for (size_t i = 0; i < list->count; i++) {
        printf("%s %s %d", i > 0 ? "," : "", list->items[i].name, list->items[i].age);
    }
    printf("\n");
}

int main(void)
{
    struct people original = {0};
    struct people copy = {0};
    bool ok = people_add(&original, "Ada", 36)
              && people_add(&original, "Bob", 12)
              && people_add(&original, "Mia", 70)
              && people_copy(&copy, &original);

    if (ok) {
        copy.items[0].name[0] = 'I';
        sort_by_age(&copy);
        show("original:", &original);
        show("copy:", &copy);
    }
    people_free(&copy);
    people_free(&original);
    return ok ? 0 : 1;
}
```

```output for=ex5.c
original: Ada 36, Bob 12, Mia 70
copy:     Bob 12, Ida 36, Mia 70
```
:::
:::

## Quiz [Core]

```quiz
Q: How is a structure handed over in `f(x)`?
- [ ] As an address, like an array :: Arrays are the exception. For a structure, you write the `&` yourself.
- [x] As a copy of all its members :: Yes, like an `int`. The function cannot change the original.
- [ ] Not at all, one needs a pointer :: This was so in 1978, but not for long.
why: In C, everything is copied, and for structures, that means the whole content.

Q: `p` is a `struct person *`. What does `p->age` mean?
- [x] `(*p).age`: the member `age` of the structure to which `p` points :: Yes.
- [ ] The age of the pointer :: A pointer has no members.
- [ ] `p` minus the size of `age` :: The arrow is one operator, although it looks like a minus and a greater-than sign.
why: Follow the address, then take the member.

Q: `struct person b = a;` and the structure contains `char *name` on the heap. What is the danger?
- [ ] The names are copied, and this takes time :: Exactly this does not happen.
- [ ] The compiler reports an error :: The assignment is allowed.
- [x] Both now lead to the same name, and it is unclear who frees it :: Yes, a shallow copy.
why: With an assignment, addresses are copied, and not what lies behind them.

Q: Which parameter do you choose for a function that only prints a large structure?
- [x] `const struct report *r` :: Yes: only an address, and the promise not to change anything.
- [ ] `struct report r` :: This copies everything with each call.
- [ ] `struct report *r` :: It would work, but the reader has to fear that something is changed.
why: Large and only reading: a pointer to `const`.
```

## Summary [Core]

::: summary
- A structure is handed over, assigned and handed back as a copy. To change the original, a function needs its address.
- `p->member` is short for `(*p).member`. Structure: dot. Pointer: arrow.
- Structures can contain structures. They lie completely inside.
- An assignment copies addresses, but not their targets. If a structure owns memory, write a copy function and a free function.
- One structure and a family of functions with a pointer to it as the first parameter: this is how larger programs are built.

| To do this | Write this |
|---|---|
| only read, small | `int f(struct point p)` |
| only read, large | `int f(const struct report *r)` |
| change | `void f(struct clock *c)`, call `f(&clock)` |
| several results | `return (struct division){a / b, a % b};` |
| empty list | `struct int_list list = {0};` |
| compare | a function that looks at each member |
:::

`struct` here, `struct` there: the code has become a bit wordy. And forms such as `(struct point){4, 3}` and `.name = ...` have simply appeared without much explanation. The next chapter tidies up: short names for types, and clean start values.
