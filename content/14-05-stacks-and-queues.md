# Stacks and queues

Which of these three lines has its brackets in order?

```
A   {[()()]}
B   {[(])}
C   {[()]
```

A is right, C lacks a bracket at the end. And B? There are as many closing brackets as opening ones, and of each kind. Still, it is wrong: inside of `[ ... ]`, a `(` is opened, but the `]` comes before the `)`.

How did you notice that? Counting is not enough. You looked at each closing bracket and asked: "does it fit to the one that was opened *last*?" The one that was opened last must be closed first. So a program needs something from which it always gets back what was put in last.

This is a stack. Its counterpart, from which one gets back first what was put in *first*, is a queue. Both are very simple. They are not a new way of storing data, but a *promise about the order*. And they occur in nearly every program.

::: goals
- Use a stack and a queue, and say which one a task needs
- Build both with an array, and a queue with a list
- Check brackets and calculate expressions with a stack
- Decide what happens when there is no more room
:::

## The stack: last in, first out [Core]

A **stack** has only two important operations: **push** puts something on top, and **pop** takes the topmost thing away. One cannot get at what lies underneath. The rule is called **LIFO**, *last in, first out*.

With an array, there is hardly anything to do. The top is at the end:

```c file=brackets.c flags="-Wshadow -Wconversion"
#include <stdbool.h>
#include <stdio.h>

enum { DEPTH = 100 };

struct stack {
    char items[DEPTH];
    int count;
};

static bool push(struct stack *s, char c)
{
    if (s->count == DEPTH) {
        return false;
    }
    s->items[s->count] = c;
    s->count++;
    return true;
}

static bool pop(struct stack *s, char *c)
{
    if (s->count == 0) {
        return false;
    }
    s->count--;
    *c = s->items[s->count];
    return true;
}

static char partner(char closing)
{
    switch (closing) {
    case ')': return '(';
    case ']': return '[';
    case '}': return '{';
    default:  return '\0';
    }
}

static bool brackets_fit(const char *text)
{
    struct stack open = {.count = 0};

    for (; *text != '\0'; text++) {
        if (*text == '(' || *text == '[' || *text == '{') {
            if (!push(&open, *text)) {
                return false;           /* nested too deeply */
            }
        } else if (partner(*text) != '\0') {
            char last = '\0';

            if (!pop(&open, &last) || last != partner(*text)) {
                return false;
            }
        }
    }
    return open.count == 0;
}

int main(void)
{
    const char *const lines[] = {"{[()()]}", "{[(])}", "{[()]", "a[i] = f(x, {1})", ")("};

    for (int i = 0; i < 5; i++) {
        printf("%-18s %s\n", lines[i], brackets_fit(lines[i]) ? "fits" : "wrong");
    }
    return 0;
}
```

```output for=brackets.c
{[()()]}           fits
{[(])}             wrong
{[()]              wrong
a[i] = f(x, {1})   fits
)(                 wrong
```

Every opening bracket is put on the stack. Every closing one takes the last one off, and compares. Follow line B:

| Character | What happens | Stack afterwards |
|---|---|---|
| `{` | push | `{` |
| `[` | push | `{ [` |
| `(` | push | `{ [ (` |
| `]` | pop gives `(`. This does not fit to `]`. | wrong |

There are three ways to be wrong, and each has its own place in the program: the wrong partner, a closing bracket when the stack is empty (the last line), and brackets that are left over at the end. The last check, `open.count == 0`, is forgotten most often.

Your compiler does exactly this with each of your programs. And the message "expected '}' at end of input" is the third case.

::: mental-model Plates and people
A **stack** is a pile of plates. The clean plate goes on top, and the next guest gets the one from the top. The plate at the bottom may stay there for weeks.

A **queue** is the queue at a till. Whoever came first is served first. Nobody pushes in, and nobody waits for ever.

**Where this breaks down:** with real plates, you can lift the pile and look at the lowest one. The point of a stack is that nobody does that. As soon as one part of the program reaches into the middle, the others can no longer rely on the order.
:::

### Calculating with a stack

There is a way of writing calculations that needs no brackets at all. The operator stands *behind* its two numbers: `3 4 +` is 7. `3 4 + 2 *` is (3 + 4) * 2, and `3 4 2 * +` is 3 + 4 * 2. This is called **reverse Polish notation**. ("Polish", because the mathematician Jan Łukasiewicz from Poland invented the form with the operator in *front*.) For a program, it is ideal: numbers go onto the stack, and an operator takes two of them and puts back the result.

```c file=calculate.c flags="-Wshadow -Wconversion"
#include <stdbool.h>
#include <stdio.h>

enum { DEPTH = 10 };

struct stack {
    double items[DEPTH];
    int count;
};

static bool push(struct stack *s, double value)
{
    if (s->count == DEPTH) {
        return false;
    }
    s->items[s->count++] = value;
    return true;
}

static bool pop(struct stack *s, double *value)
{
    if (s->count == 0) {
        return false;
    }
    *value = s->items[--s->count];
    return true;
}

/* Carries out one operator. false if a number is missing or the sign is unknown. */
static bool operate(struct stack *s, char sign)
{
    double right = 0.0;
    double left = 0.0;

    if (!pop(s, &right) || !pop(s, &left)) {
        return false;
    }
    switch (sign) {
    case '+': return push(s, left + right);
    case '-': return push(s, left - right);
    case '*': return push(s, left * right);
    default:  return false;
    }
}

int main(void)
{
    const char *const parts[] = {"3", "4", "+", "2", "*", "5", "-"};
    struct stack s = {.count = 0};

    for (int i = 0; i < 7; i++) {
        double number = 0.0;
        bool ok = sscanf(parts[i], "%lf", &number) == 1 ? push(&s, number)
                                                        : operate(&s, parts[i][0]);

        if (!ok) {
            printf("error at %s\n", parts[i]);
            return 1;
        }
        printf("%-3s", parts[i]);
        for (int k = 0; k < s.count; k++) {
            printf(" %g", s.items[k]);
        }
        printf("\n");
    }
    return 0;
}
```

```output for=calculate.c
3   3
4   3 4
+   7
2   7 2
*   14
5   14 5
-   9
```

On the right, you see the stack after each step. Note the order in `operate`: the number that comes off *first* is the right one, because it was put on last. With `+`, one does not notice a mix-up, but with `-`, one does.

::: fun-fact The cellar of Munich
In the 1950s, Friedrich Bauer and Klaus Samelson in Munich thought about how a machine could understand formulas such as (a + b) * c. People see the whole formula at once. A machine reads one character after the other, and has to put aside what it cannot use yet.

Their idea was the stack. They called it a *cellar* ("Keller"): what was brought down last stands nearest to the stairs, and comes up first. In 1957, they applied for a patent on it. To this day, students in Germany learn the word "Kellerspeicher". In 1988, Bauer received an award of the IEEE, a large society of engineers, for the invention of the stack. Samelson did not live to see this.

As so often, others had similar ideas independently. Alan Turing had already described something like it in 1946. He spoke of "bury" and "unbury". This was about remembering where a program has to go on when a function is finished.
:::

### Stacks that you already use

- **The call stack.** Whichever function was called last returns first. So the frames of the functions lie in a stack. That is where its name comes from.
- **Undo.** Each change is pushed. "Undo" takes off the last one.
- **Going back.** The back button of a browser, or the menus of a device.
- **Recursion without recursion.** Whatever the call stack does for you, you can also do with a stack of your own, and then decide yourself how large it may become. You will need that for trees.

## The queue: first in, first out [Core]

A **queue** has two ends. At the back, things are put in (**enqueue**), and at the front, they are taken out (**dequeue**). The rule is called **FIFO**, *first in, first out*. A queue is right whenever one part of a program produces work and another one does it, and the order should remain: print jobs, messages, keys that were pressed.

With an array, there is a problem. Putting in at the end is O(1). But if one takes out the first element, all the others have to move forward: O(n). If one puts the new ones in at the front in place of that, and takes out at the end, the moving is only on the other side: then putting in is O(n).

One solution you already know: a linked list with an `end`. Appending at the back is O(1), and so is taking out at the front:

```c file=queue.c flags="-Wshadow -Wconversion"
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

struct job {
    int pages;
    struct job *next;
};

struct queue {
    struct job *first;
    struct job **end;
};

static void queue_begin(struct queue *q)
{
    q->first = NULL;
    q->end = &q->first;
}

static bool enqueue(struct queue *q, int pages)
{
    struct job *j = malloc(sizeof *j);

    if (j == NULL) {
        return false;
    }
    j->pages = pages;
    j->next = NULL;
    *q->end = j;
    q->end = &j->next;
    return true;
}

static bool dequeue(struct queue *q, int *pages)
{
    struct job *j = q->first;

    if (j == NULL) {
        return false;
    }
    *pages = j->pages;
    q->first = j->next;
    if (q->first == NULL) {
        q->end = &q->first;             /* it is empty again */
    }
    free(j);
    return true;
}

int main(void)
{
    struct queue q;
    int pages = 0;

    queue_begin(&q);
    if (!enqueue(&q, 3) || !enqueue(&q, 1) || !enqueue(&q, 8)) {
        printf("no memory\n");
    }
    while (dequeue(&q, &pages)) {
        printf("printing %d pages\n", pages);
        if (pages == 1 && !enqueue(&q, 5)) {
            printf("no memory\n");
        }
    }
    return 0;
}
```

```output for=queue.c
printing 3 pages
printing 1 pages
printing 8 pages
printing 5 pages
```

The job with 5 pages was put in while the program was already working, and it correctly came last.

One line needs attention: when the *last* job is taken out, `end` still points into this job, which is about to be freed. So it must be set back to `first`. This is the only special case of this queue, and a favourite place for mistakes.

The second solution is an array in which the front and the back both walk forward, and begin again from the start at the end of the array. That is the *ring buffer*. It is so important in firmware that it has a chapter of its own, the next one.

```quiz
Q: A program should print a text backwards, letter by letter. Which one fits?
- [ ] a queue :: It would give the letters back in the same order.
- [x] a stack :: Yes. What went in last comes out first, so the order is reversed.
- [ ] neither of them :: Pushing all of them and then popping all of them is enough.
why: A stack reverses the order, and a queue keeps it.
```

## Which one do I need? [Core]

```flow alt="Does the order of arrival have to be kept? If yes, a queue. If not: is what came last to be finished first? If yes, a stack. If not: does the most important one go first? Then a priority queue. If the order does not matter, take a stack."
Must the order of arrival be kept? -yes-> Queue [good]
Must the order of arrival be kept? -no-> Must the newest be finished first? -yes-> Stack [good]
Must the newest be finished first? -no-> Does the most important one go first? -yes-> Priority queue, a later chapter
Does the most important one go first? -no-> The order does not matter: take a stack, it is the simplest
```

Sometimes, the same program does something quite different depending on which one it uses. Imagine that a program searches a maze, and puts each junction that it finds aside for later. With a queue, it looks at all places nearby first, and then at those further away. With a stack, it runs along one way to its end, and only then goes back. You will see this in the chapter about graphs.

### What if it is full?

A queue connects two sides that are not equally fast. If the one that puts in is faster *for a short time*, the queue absorbs that. If it is faster *all the time*, every queue becomes full, however large it is. So one has to decide:

| Decision | Good for |
|---|---|
| refuse the new one, and tell the caller | orders, commands: nobody may lose something without noticing |
| throw away the oldest one | readings, pictures: the newest one counts |
| let the caller wait | two threads, if waiting is allowed |
| let the queue grow | only if it is certain that it will become empty again |

A queue without a limit is no solution. It only hides the problem until the memory is full. And long before that, everything in it is hopelessly out of date.

::: in-firmware Events for the main loop
A very common structure for firmware: interrupt functions only put a small message into a queue, "button 2 was pressed" or "a byte has arrived", and return at once. The main program takes out one message after the other, and does the work. So the interrupts stay short, and nothing is lost if two of them come quickly one after the other.

Another warning about stacks: the *call stack* of a chip has a fixed size, and mostly nobody checks whether it is full. If functions are nested too deeply, it writes over other variables. So estimate how deep it can become, as in [The stack up close](07-05-the-stack-up-close.md).
:::

## Mistakes everyone makes [Core]

::: mistake Not checking for empty
```c
double top = s.items[--s.count];        /* BROKEN if the stack is empty */
```

**What you see:** for the input `3 +`, the first pop gives the 3, and the second one reads `items[-1]`. The result is some number.

**Why:** the program assumed that there were two numbers. But the input comes from a person.

**How to avoid it:** `pop` returns whether there was something. And with `[[nodiscard]]`, or in GCC with `__attribute__((warn_unused_result))`, the compiler reminds everybody to look at it.
:::

::: mistake left and right mixed up
```c
pop(s, &left);                          /* BROKEN for - and / */
pop(s, &right);
```

**What you see:** `5 3 -` gives -2.

**Why:** the first one that comes off is the one that was put on *last*, so the right one.

**How to avoid it:** always test with an operation in which the order matters. A test with `+` and `*` says nothing here.
:::

Some shorter ones:

- **The queue as an array that is moved.** It works, and with ten elements it is even fine. With a hundred thousand, it is O(n²).
- **`end` after the last removal.** See above. Test: put in, take out, *put in again*.
- **Pushing addresses of local variables.** When the function returns, they are invalid. Push the values.
- **A queue for something in which only the newest value counts.** Then a single variable is better.

::: tip Test the borders
For stacks and queues, a few tests are enough, but these must be there: take out of an empty one; fill it until it is full, and one more; empty it completely and use it again; put in and take out alternately, more often than there are places.
:::

::: wondering
**Why should I use a stack if an array can do more?** Because it can do less. Whoever reads `push` and `pop` knows at once in which order things happen. With `items[i]`, they would have to read the whole program.

**Is there a stack or a queue in the C library?** No. There are only `qsort` and `bsearch`. But both are only a few lines, as you see.

**What is a deque?** A "double-ended queue", in which one can put in and take out at both ends. The doubly linked ring from the last chapter is one.
:::

## A queue made of two stacks [Deeper]

It is a well-known puzzle: how do you build a queue if you only have stacks? One puts things in on the stack `in`. If something is to be taken out and the second stack, `out`, is empty, one moves everything from `in` to `out`. This reverses the order, and the oldest one is on top.

```c file=two-stacks.c flags="-Wshadow -Wconversion"
#include <stdbool.h>
#include <stdio.h>

enum { ROOM = 100 };

struct stack {
    int items[ROOM];
    int count;
};

struct queue {
    struct stack in;
    struct stack out;
};

static bool enqueue(struct queue *q, int value)
{
    if (q->in.count == ROOM) {
        return false;
    }
    q->in.items[q->in.count++] = value;
    return true;
}

static bool dequeue(struct queue *q, int *value)
{
    if (q->out.count == 0) {
        while (q->in.count > 0) {
            q->out.items[q->out.count++] = q->in.items[--q->in.count];
        }
    }
    if (q->out.count == 0) {
        return false;
    }
    *value = q->out.items[--q->out.count];
    return true;
}

int main(void)
{
    static struct queue q;
    int value = 0;

    for (int i = 1; i <= 6; i++) {
        enqueue(&q, i);
        if (i % 3 == 0 && dequeue(&q, &value)) {
            printf("%d ", value);
        }
    }
    while (dequeue(&q, &value)) {
        printf("%d ", value);
    }
    printf("\n");
    return 0;
}
```

```output for=two-stacks.c
1 2 3 4 5 6
```

A single `dequeue` can be expensive. But each value is moved only once from `in` to `out`. So it is amortised O(1), as with the growing array. In practice, a ring buffer is simpler.

## Exercises [Core]

Save your answers in `my-work/14-05/`, and check them from there with
`python3 ../../tools/try.py 14-05 1`.

::: exercise 1 Predict, then calculate it yourself
What does this program print?

```c file=ex1-start.c
#include <stdio.h>

int main(void)
{
    int items[10];
    int count = 0;

    items[count++] = 1;
    items[count++] = 2;
    items[count++] = 3;
    int a = items[--count];
    items[count++] = 4;
    int b = items[--count];
    int c = items[--count];

    printf("%d %d %d, left: %d\n", a, b, c, count);
    return 0;
}
```

```output for=ex1-start.c predict
3 4 2, left: 1
```

Now the same with a queue. `items[count++]` stays for putting in. For taking out, use a second variable `first`, which begins at 0. So `count` never becomes smaller. The order of putting in and taking out stays as it is, and `left` is again the number of values that are still in the queue. It should print `1 2 3, left: 1`. Save it as `ex1.c`.

::: hint
`items[first++]` takes out the first one. How many are left then?
:::

::: solution
```c file=ex1.c flags="-Wshadow -Wconversion"
#include <stdio.h>

int main(void)
{
    int items[10];
    int count = 0;
    int first = 0;

    items[count++] = 1;
    items[count++] = 2;
    items[count++] = 3;
    int a = items[first++];
    items[count++] = 4;
    int b = items[first++];
    int c = items[first++];

    printf("%d %d %d, left: %d\n", a, b, c, count - first);
    return 0;
}
```

```output for=ex1.c
1 2 3, left: 1
```

`first` runs after `count`. But the places in front of `first` are never used again, and after ten values the array is full, although it is nearly empty. The ring buffer solves this.
:::
:::

::: exercise 2 Undo
Complete `change` and `undo`. The program stores a temperature. Each change remembers the *old* value on a stack with room for 5. If the stack is full, the *oldest* entry is thrown away. `undo` brings back the last value, and returns `false` if there is nothing to undo. Save it as `ex2.c`.

```c file=ex2-starter.c starter
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

enum { STEPS = 5 };

static int temperature = 20;
static int old[STEPS];
static int count = 0;

static void change(int value)
{
    /* your code here */
    (void)old;
    (void)count;
    temperature = value;
}

static bool undo(void)
{
    /* your code here */
    return false;
}

int main(void)
{
    for (int t = 21; t <= 27; t++) {
        change(t);
    }
    printf("%d\n", temperature);
    while (undo()) {
        printf("%d ", temperature);
    }
    printf("\n%d\n", undo());
    return 0;
}
```

It should print `27`, then `26 25 24 23 22 `, then `0`.

::: hint
Throwing away the oldest one: move the other four forward with `memmove`. With 5 entries, this is nothing.
:::

::: solution
```c file=ex2.c flags="-Wshadow -Wconversion"
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

enum { STEPS = 5 };

static int temperature = 20;
static int old[STEPS];
static int count = 0;

static void change(int value)
{
    if (count == STEPS) {
        memmove(&old[0], &old[1], (STEPS - 1) * sizeof old[0]);
        count--;
    }
    old[count] = temperature;
    count++;
    temperature = value;
}

static bool undo(void)
{
    if (count == 0) {
        return false;
    }
    count--;
    temperature = old[count];
    return true;
}

int main(void)
{
    for (int t = 21; t <= 27; t++) {
        change(t);
    }
    printf("%d\n", temperature);
    while (undo()) {
        printf("%d ", temperature);
    }
    printf("\n%d\n", undo());
    return 0;
}
```

```output for=ex2.c
27
26 25 24 23 22
0
```

20 and 21 are lost, because there is only room for five steps. That is the third way of dealing with "full": the oldest one is the least important here.
:::
:::

::: exercise 3 The queue that works only once
The queue works in the first round. In the second one, all values are lost. Repair `dequeue`. Save it as `ex3.c`.

```c file=ex3-starter.c starter
#include <stdbool.h>
#include <stdio.h>

struct item {
    int value;
    struct item *next;
};

struct queue {
    struct item *first;
    struct item **end;
};

static void enqueue(struct queue *q, struct item *i)
{
    i->next = NULL;
    *q->end = i;
    q->end = &i->next;
}

static struct item *dequeue(struct queue *q)
{
    struct item *i = q->first;

    if (i != NULL) {
        q->first = i->next;
    }
    return i;
}

int main(void)
{
    static struct item items[3] = {{1, NULL}, {2, NULL}, {3, NULL}};
    struct queue q = {.first = NULL, .end = &q.first};

    for (int round = 1; round <= 2; round++) {
        for (int k = 0; k < 3; k++) {
            enqueue(&q, &items[k]);
        }
        printf("round %d:", round);
        for (struct item *i = dequeue(&q); i != NULL; i = dequeue(&q)) {
            printf(" %d", i->value);
        }
        printf("\n");
    }
    return 0;
}
```

It should print `round 1: 1 2 3` and `round 2: 1 2 3`.

::: hint
Where does `end` point after the last item was taken out? And who still looks there?
:::

::: solution
```c file=ex3.c flags="-Wshadow -Wconversion"
#include <stdbool.h>
#include <stdio.h>

struct item {
    int value;
    struct item *next;
};

struct queue {
    struct item *first;
    struct item **end;
};

static void enqueue(struct queue *q, struct item *i)
{
    i->next = NULL;
    *q->end = i;
    q->end = &i->next;
}

static struct item *dequeue(struct queue *q)
{
    struct item *i = q->first;

    if (i != NULL) {
        q->first = i->next;
        if (q->first == NULL) {
            q->end = &q->first;
        }
    }
    return i;
}

int main(void)
{
    static struct item items[3] = {{1, NULL}, {2, NULL}, {3, NULL}};
    struct queue q = {.first = NULL, .end = &q.first};

    for (int round = 1; round <= 2; round++) {
        for (int k = 0; k < 3; k++) {
            enqueue(&q, &items[k]);
        }
        printf("round %d:", round);
        for (struct item *i = dequeue(&q); i != NULL; i = dequeue(&q)) {
            printf(" %d", i->value);
        }
        printf("\n");
    }
    return 0;
}
```

```output for=ex3.c
round 1: 1 2 3
round 2: 1 2 3
```

`end` still pointed into item 3. So the new items were hung behind item 3, while `first` stayed `NULL`. A test with only one round never finds this.
:::
:::

::: exercise 4 From an empty file
Write `ex4.c`, a calculator for reverse Polish notation. It reads lines until the end of the input. Each line contains numbers and the operators `+`, `-`, `*`, `/`, separated by spaces (at most 198 characters). For each line, it prints the result with `%g`, or one of these messages: `number missing`, `too many numbers` (if more than one is left at the end), `division by zero`, `unknown: WORD`. The stack has room for 20 numbers. If this is not enough, it prints `too deep`. Lines without any word are ignored. For the input

```
3 4 + 2 *
10 2 8 * + 3 -
1 +
1 2
8 0 /
2 x
```

it prints

```
14
23
number missing
too many numbers
division by zero
unknown: x
```

::: hint
Take the line apart with `strtok`. `strtod` tells you whether a word is completely a number.
:::

::: hint
Let a function calculate one line and return the message as a `const char *`, or `NULL` if all is well.
:::

::: solution
```c file=ex4.c flags="-Wshadow -Wconversion" input="3 4 + 2 *\n10 2 8 * + 3 -\n1 +\n1 2\n8 0 /\n2 x\n"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { DEPTH = 20 };

/* Calculates one word. Returns a message, or NULL if all is well. */
static const char *step(double *stack, int *count, const char *word)
{
    char *end = NULL;
    double number = strtod(word, &end);

    if (end != word && *end == '\0') {
        if (*count == DEPTH) {
            return "too deep";
        }
        stack[(*count)++] = number;
        return NULL;
    }
    if (strlen(word) != 1 || strchr("+-*/", word[0]) == NULL) {
        return "unknown";
    }
    if (*count < 2) {
        return "number missing";
    }

    double right = stack[--*count];
    double *left = &stack[*count - 1];

    switch (word[0]) {
    case '+': *left += right; break;
    case '-': *left -= right; break;
    case '*': *left *= right; break;
    default:
        if (right == 0.0) {
            return "division by zero";
        }
        *left /= right;
    }
    return NULL;
}

int main(void)
{
    char line[200] = "";

    while (fgets(line, sizeof line, stdin) != NULL) {
        double stack[DEPTH];
        int count = 0;
        const char *message = NULL;
        const char *word = strtok(line, " \n");

        if (word == NULL) {
            continue;
        }
        while (word != NULL && message == NULL) {
            message = step(stack, &count, word);
            if (message == NULL) {
                word = strtok(NULL, " \n");
            }
        }
        if (message != NULL && strcmp(message, "unknown") == 0) {
            printf("unknown: %s\n", word);
        } else if (message != NULL) {
            printf("%s\n", message);
        } else if (count > 1) {
            printf("too many numbers\n");
        } else {
            printf("%g\n", stack[0]);
        }
    }
    return 0;
}
```

```output for=ex4.c
3 4 + 2 *
14
10 2 8 * + 3 -
23
1 +
number missing
1 2
too many numbers
8 0 /
division by zero
2 x
unknown: x
```

```output for=ex4.c input="7\n\n1 1 1 1 1 1 1 1 1 1 1 1 1 1 1 1 1 1 1 1 1\n-3 -4 *\n"
7
7

1 1 1 1 1 1 1 1 1 1 1 1 1 1 1 1 1 1 1 1 1
too deep
-3 -4 *
12
```

`left` is the address of the new top of the stack. So the result is written there directly, and no `push` is needed. `strtod` also accepts `-3`, but not a lonely `-`, because no digit follows.
:::
:::

::: challenge 5 The way people write
Now for normal formulas. Write `ex5.c`, which reads lines such as `(1 + 2) * 3 - 4` and prints the result. Allowed are whole numbers without a sign, `+`, `-`, `*`, brackets and spaces. `*` goes before `+` and `-`, and for the rest, one calculates from left to right. If a bracket is missing, or if a number or an operator stands where the other one is expected (`1 2`, or `1 + * 2`), print `error`. The results fit into a `long`, lines have at most 98 characters.

For the input

```
1 + 2 * 3
(1 + 2) * 3 - 4
10 - 3 - 2
2 * (3 + 4) * 5
(1 + 2
1 + * 2
```

it prints 7, 5, 5, 70, `error`, `error`.

Use *two* stacks: one for numbers, and one for operators and opening brackets. The method was described by Edsger Dijkstra in 1961. It is called *shunting-yard*, because it reminded him of a railway yard, where waggons wait on a side track:

- A number goes onto the stack of numbers.
- Before an operator is put on its stack, all operators on top that are *at least as strong* are carried out.
- `(` is put on the stack of operators. At `)`, everything down to the `(` is carried out, and the `(` is removed. If there is no `(`, the line is wrong.
- At the end, all remaining operators are carried out. If there is still a `(` among them, the line is wrong.

::: hint
Keep a variable that says what is expected next: a number (or an opening bracket), or an operator (or a closing one). Then `1 + * 2` is found at once.
:::

::: hint
Give `+` and `-` the strength 1, `*` the strength 2, and `(` the strength 0. Then a bracket stops the carrying out by itself.
:::

::: solution
```c file=ex5.c flags="-Wshadow -Wconversion" input="1 + 2 * 3\n(1 + 2) * 3 - 4\n10 - 3 - 2\n2 * (3 + 4) * 5\n(1 + 2\n1 + * 2\n"
#include <ctype.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

enum { DEPTH = 100 };           /* a line is shorter, so both stacks have room */

struct state {
    long numbers[DEPTH];
    int number_count;
    char signs[DEPTH];
    int sign_count;
};

static int strength(char sign)
{
    switch (sign) {
    case '*': return 2;
    case '+':
    case '-': return 1;
    default:  return 0;         /* the opening bracket */
    }
}

static void carry_out_top(struct state *s)
{
    long right = s->numbers[--s->number_count];
    long *left = &s->numbers[s->number_count - 1];

    switch (s->signs[--s->sign_count]) {
    case '*': *left *= right; break;
    case '+': *left += right; break;
    default:  *left -= right; break;
    }
}

static bool calculate(const char *p, long *result)
{
    struct state s = {.number_count = 0};
    bool number_expected = true;

    for (; *p != '\0'; p++) {
        if (isspace((unsigned char)*p)) {
            continue;
        }
        if (number_expected && isdigit((unsigned char)*p)) {
            char *end = NULL;

            s.numbers[s.number_count++] = strtol(p, &end, 10);
            p = end - 1;
            number_expected = false;
        } else if (number_expected && *p == '(') {
            s.signs[s.sign_count++] = '(';
        } else if (!number_expected && *p == ')') {
            while (s.sign_count > 0 && s.signs[s.sign_count - 1] != '(') {
                carry_out_top(&s);
            }
            if (s.sign_count == 0) {
                return false;
            }
            s.sign_count--;
        } else if (!number_expected && strength(*p) > 0) {
            while (s.sign_count > 0
                   && strength(s.signs[s.sign_count - 1]) >= strength(*p)) {
                carry_out_top(&s);
            }
            s.signs[s.sign_count++] = *p;
            number_expected = true;
        } else {
            return false;
        }
    }
    if (number_expected) {
        return false;
    }
    while (s.sign_count > 0) {
        if (s.signs[s.sign_count - 1] == '(') {
            return false;
        }
        carry_out_top(&s);
    }
    *result = s.numbers[0];
    return true;
}

int main(void)
{
    char line[100] = "";

    while (fgets(line, sizeof line, stdin) != NULL) {
        long result = 0;

        if (calculate(line, &result)) {
            printf("%ld\n", result);
        } else {
            printf("error\n");
        }
    }
    return 0;
}
```

```output for=ex5.c
1 + 2 * 3
7
(1 + 2) * 3 - 4
5
10 - 3 - 2
5
2 * (3 + 4) * 5
70
(1 + 2
error
1 + * 2
error
```

```output for=ex5.c input="((2))\n1 2\n3 )\n2 * 3 + 4 * 5\n()\n"
((2))
2
1 2
error
3 )
error
2 * 3 + 4 * 5
26
()
error
```

`>=` makes sure that `10 - 3 - 2` is calculated from the left. With `>`, the second minus would be carried out first, and the result would be 9. A compiler has to solve the same task, with 15 strengths in place of 2.
:::
:::

## Quiz [Core]

```quiz
Q: Onto an empty stack: push 1, push 2, pop, push 3, pop, pop. In which order do the numbers come out?
- [ ] 1, 2, 3 :: That would be a queue.
- [x] 2, 3, 1 :: Yes. The 1 lies at the bottom the whole time.
- [ ] 3, 2, 1 :: The first pop comes before the 3 is pushed.
why: Each pop takes what is on top at that moment.

Q: Why is a simple array bad as a queue for many elements?
- [ ] Putting in at the end is O(n) :: This is amortised O(1).
- [x] When the first one is taken out, all others have to move :: Yes. O(n) for each removal.
- [ ] An array cannot have two ends :: It has, but one of them is expensive.
why: One needs either a list with `end`, or a ring.

Q: Two sides put messages into a queue faster than they are read, day and night. What helps?
- [ ] a queue that is ten times as large :: It is full ten times as late.
- [ ] a queue without a limit :: Then the memory is full one day.
- [x] deciding which messages may be dropped or refused :: Yes. No queue can help against being too slow all the time.
why: A queue evens out short peaks, and nothing more.

Q: Which part of a running C program is a stack?
- [x] the frames of the functions that have been called :: Yes. The last one that was called returns first.
- [ ] the heap :: There, pieces can be freed in any order.
- [ ] the global variables :: They have a fixed place.
why: Calls and returns are always nested, like brackets.

Q: `8 2 -` in reverse Polish notation. Which number does the first `pop` give?
- [ ] 8 :: It was put on first, so it lies at the bottom.
- [x] 2 :: Yes. So the 2 is the right-hand side, and the result is 6.
- [ ] 6 :: This is the result, which is pushed afterwards.
why: Last in, first out.
```

## Summary [Core]

::: summary
- A stack gives back the newest one first (LIFO), and a queue the oldest one (FIFO).
- Both are a promise about the order. How they are stored is a second question.
- A stack is an array with a count. A queue needs a list with `end`, or a ring buffer (next chapter).
- Everything that is nested needs a stack: brackets, calls, undo.
- Decide what happens when it is full, and always check whether it is empty.

| To do this | Write this |
|---|---|
| push | `if (count == ROOM) return false; items[count++] = x;` |
| pop | `if (count == 0) return false; x = items[--count];` |
| enqueue (list) | `*q->end = n; q->end = &n->next;` |
| dequeue (list) | `n = q->first; q->first = n->next;`, and if it is empty now, `q->end = &q->first;` |
| `a b -` with a stack | the first `pop` is `b` |
:::

In exercise 1, there was a queue in an array, and its places could be used only once. If the two indexes were allowed to begin again at the front, a small array would be enough for ever. But then, a strange question arises: if both indexes are equal, is the queue empty, or is it full?
