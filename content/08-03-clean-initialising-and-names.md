# Clean initialising and names

Yesterday, a colleague added *one* member to a structure. The program compiles without any warning. But one line in it is wrong now. Which one?

```c file=settings.c broken
#include <stdio.h>

struct settings {
    int volume;
    int brightness;
    int contrast;       /* new since yesterday */
    int timeout;
};

int main(void)
{
    struct settings night = {2, 10, 300, 0};

    printf("volume %d\n", night.volume);
    printf("brightness %d\n", night.brightness);
    printf("contrast %d\n", night.contrast);
    printf("timeout %d s\n", night.timeout);
    return 0;
}
```

```output for=settings.c
volume 2
brightness 10
contrast 300
timeout 0 s
```

The line with `night` used to be `{2, 10, 300}`, and GCC warned that a value was missing. So your colleague wrote a 0 behind it, and the warning was gone. So the numbers moved into the wrong members:

```layers alt="The members in order: volume, brightness, contrast, timeout. Yesterday the values were 2, 10 and 300 for volume, brightness and timeout. Today, 2, 10, 300, 0 are given in order, so 300 goes to contrast, and timeout gets 0."
Member | `volume` | `brightness` | `contrast` | `timeout`
Yesterday: `{2, 10, 300}` | 2 | 10 | (did not exist) | 300
Today: `{2, 10, 300, 0}` | 2 | 10 | 300 | 0
```

Now the contrast is 300, and the screen switches off after 0 seconds.

A list of naked numbers says nothing about what it means. This chapter shows how to write start values and types so that such a thing cannot happen.

::: goals
- Give start values with the names of the members
- Create a structure in the middle of an expression
- Give types a short name, and know when this helps
- Know what is a tag, what is a type name, and why both may have the same name
:::

## Start values with names [Core]

```c file=designated.c
#include <stdio.h>

struct settings {
    int volume;
    int brightness;
    int contrast;
    int timeout;
};

int main(void)
{
    struct settings night = {
        .volume = 2,
        .brightness = 10,
        .timeout = 300
    };

    printf("%d %d %d %d\n", night.volume, night.brightness, night.contrast, night.timeout);
    return 0;
}
```

```output for=designated.c
2 10 0 300
```

A dot, the name of the member, an equals sign, and the value. In the standard, this is called a **designated initialiser**: it says for whom it is meant. The advantages:

- The reader sees what each number means.
- The order does not matter. If somebody adds or moves a member, everything stays right.
- Members that are not mentioned become 0. And here, GCC does not warn, because you have obviously decided it.

It also works for **arrays**, with the index in square brackets:

```c file=array-designated.c
#include <stdio.h>

enum { MONDAY, TUESDAY, WEDNESDAY, THURSDAY, FRIDAY, SATURDAY, SUNDAY, DAYS };

int main(void)
{
    static const int opens[DAYS] = {
        [TUESDAY] = 9,
        [WEDNESDAY] = 9,
        [SATURDAY] = 11
    };

    for (int day = 0; day < DAYS; day++) {
        printf("%d ", opens[day]);
    }
    printf("\n");
    return 0;
}
```

```output for=array-designated.c
0 9 9 0 0 11 0
```

You can hardly make a mistake with such a table: the value stands next to its name, and the order of the lines does not matter. (The names count up from 0 by themselves: `MONDAY` is 0, `SUNDAY` is 6, and so `DAYS` is 7, just the number of days. More about this in [the next chapter](08-04-enums-and-flags.md).)

Both together work as well. For the meeting from [the last chapter](08-02-structs-in-functions.md), with its two times inside, one can write `struct meeting m = {.title = "Planning", .start.hour = 9, .end.hour = 11};`. And for an array of runners: `struct runner race[10] = {[2] = {.name = "Mia", .number = 9}};`.

```quiz
Q: `struct settings s = {.timeout = 60};` What is `s.volume`?
- [ ] 60 :: The 60 is only for `timeout`.
- [ ] Anything at all :: This would be so only without any initialiser.
- [x] 0 :: Yes. Everything that is not mentioned becomes 0.
why: As soon as there is one start value, no member stays without a value.
```

## A structure without a variable [Core]

Often, you need a structure only for one single call. For that, you write the type in round brackets and the values behind it:

```c file=compound.c
#include <stdio.h>

struct point {
    int x;
    int y;
};

static void draw_line(struct point from, struct point to)
{
    printf("line from %d,%d to %d,%d\n", from.x, from.y, to.x, to.y);
}

int main(void)
{
    struct point p = {1, 1};

    draw_line(p, (struct point){.x = 5, .y = 3});
    p = (struct point){0};
    draw_line(p, (struct point){2, 2});
    return 0;
}
```

```output for=compound.c
line from 1,1 to 5,3
line from 0,0 to 2,2
```

This is a **compound literal**. It looks like a cast, but it is none: it creates a real, nameless variable of this type, with these start values. The three most common uses:

| Use | Example |
|---|---|
| hand over directly | `draw_line(p, (struct point){5, 3});` |
| hand back | `return (struct point){x, y};` |
| reset everything | `*list = (struct int_list){0};` |

The third one is particularly useful: `= {0}` alone is allowed only in a declaration. With the type in front, you can assign it at any time.

::: mental-model A form with labels
Without names, start values are like a form without labels: ten empty boxes, and you have to know that the third one is the date of birth. If the office moves a box, all old forms are wrong, and no one notices it.

With names, there is a label at each box. A compound literal is a filled-in slip of paper that you hand over straight away, without first putting it into a drawer with a name.

**Where this breaks down:** even such a slip lies somewhere. Within a function, it is on the stack, and disappears at the end of the block. Whoever keeps its address has the same problem as with a local variable.
:::

## typedef: a second name for a type [Core]

`struct point` is long, and `int (*)(const void *, const void *)` is even longer. With `typedef`, you give a type a name. In this program, `Point` is the name of a structure (which needs no tag of its own then), and `Compare` the name of a kind of function:

```c file=typedefs.c
#include <stdio.h>
#include <stdlib.h>

typedef struct {
    int x;
    int y;
} Point;

typedef int Compare(const void *, const void *);

static int by_x(const void *a, const void *b)
{
    const Point *p = a;
    const Point *q = b;

    return (p->x > q->x) - (p->x < q->x);
}

static void sort_points(Point *points, size_t count, Compare *compare)
{
    qsort(points, count, sizeof *points, compare);
}

int main(void)
{
    Point points[] = {{5, 1}, {2, 8}, {3, 3}};

    sort_points(points, 3, by_x);
    for (int i = 0; i < 3; i++) {
        printf("(%d, %d) ", points[i].x, points[i].y);
    }
    printf("\n");
    return 0;
}
```

```output for=typedefs.c
(2, 8) (3, 3) (5, 1)
```

You have already used such names: `size_t` and `uint8_t` were created with `typedef`.

**How to read it:** cover the word `typedef`. What is left looks like the declaration of a variable. `int number;` would create a variable `number` of the type `int`. `typedef int number;` makes `number` *another name for the type* `int`. The name stands exactly where the name of the variable would stand.

It works the same way for a function. `int compare(const void *, const void *);` is the prototype of one function `compare`. With `typedef` in front, `Compare` becomes the name for *all functions of this form*: two addresses in, one `int` out. And `Compare *compare` is a pointer to such a function. It means the same as `int (*compare)(const void *, const void *)`, but one can read it.

`typedef` does **not create a new type**. It is only a nickname. If you write `typedef int Metres; typedef int Seconds;`, then the compiler still lets you add metres and seconds without a word. If you want protection, take a structure with one member:

```c file=units.c should-fail
struct metres { double value; };
struct seconds { double value; };

static double speed(struct metres way, struct seconds time)
{
    return way.value / time.value;
}

int main(void)
{
    struct metres way = {100};
    struct seconds time = {9.58};

    return speed(time, way) > 10;
}
```

```output for=units.c tool=compiler lines=1-5
units.c: In function ‘main’:
units.c:14:18: error: incompatible type for argument 1 of ‘speed’
   14 |     return speed(time, way) > 10;
      |                  ^~~~
      |                  |
[...]
```

Swapped arguments are now an error. And it costs nothing: the structure is exactly as large as its `double`.

## Tag and type name [Core]

There are three ways to describe a structure:

| Written | You then write | Can it point to itself? |
|---|---|---|
| `struct point { ... };` | `struct point p;` | yes, `struct point *` |
| `typedef struct { ... } Point;` | `Point p;` | no, there is no tag |
| `typedef struct point { ... } Point;` | both | yes, with `struct point *` |

The compiler keeps two separate lists of names: one for the tags, and one for variables, functions and the names from `typedef`. (Such a list is called a **namespace**.) After the word `struct`, it looks in the list of the tags. Without `struct`, it looks in the other one. That is why the same name may be in both: `struct point point;` creates a variable `point`. And one may even write `typedef struct point point;`.

Which form is better? There are two schools:

- **Always `struct`**, as in the Linux kernel: you see at once that it is a structure, and not a number. This book mostly does it this way.
- **`typedef`**, as in the libraries of nearly all chip manufacturers: shorter, and good for types that one only hands on to functions without ever accessing their members.

Both are fine. Keep to what the project does, and do not mix them.

One thing, however, is discouraged by nearly everybody: **hiding a pointer in a `typedef`**. After `typedef struct point *PointPtr;`, one no longer sees that `PointPtr a = b;` copies only an address. And `const PointPtr p` does not mean what you think (see below).

```flow alt="Should I use typedef? For function pointers: yes. For a pointer to a structure: no. For an ordinary structure: do as the project does."
What should get a short name? -a structure-> Do it as the project does
What should get a short name? -a kind of function-> Use `typedef`: it is much easier to read [good]
What should get a short name? -a pointer to data-> No `typedef`: a pointer should look like a pointer [bad]
```

::: in-firmware Configurations in the program
In firmware, a large part of the code consists of settings: which pin, which speed, with parity or without. In good projects, these are constant tables with designated initialisers, for example `static const struct uart_config debug_port = {.baud = 115200, .data_bits = 8, .parity = PARITY_NONE};`. Because of `const`, they are in the flash memory and do not cost any RAM. And six months later, somebody still understands which number is the speed.
:::

## Mistakes everyone makes [Core]

::: mistake Naming the type in place of the variable
```c file=forgot-typedef.c should-fail
#include <stdio.h>

struct point {
    int x;
    int y;
} Point;

int main(void)
{
    Point p = {1, 2};

    printf("%d %d\n", p.x, p.y);
    return 0;
}
```

```output for=forgot-typedef.c tool=compiler
forgot-typedef.c: In function ‘main’:
forgot-typedef.c:10:5: warning: statement with no effect [-Wunused-value]
   10 |     Point p = {1, 2};
      |     ^~~~~
forgot-typedef.c:10:10: error: expected ‘;’ before ‘p’
   10 |     Point p = {1, 2};
      |          ^~
      |          ;
forgot-typedef.c:12:23: error: ‘p’ undeclared (first use in this function)
   12 |     printf("%d %d\n", p.x, p.y);
      |                       ^
forgot-typedef.c:12:23: note: each undeclared identifier is reported only once for each function it appears in
```

**What you see:** "expected ';' before 'p'" in a line that looks right.

**Why:** the word `typedef` is missing at the beginning. Without it, `Point` is a *variable*. Then `Point p` means as much as `7 p`.

**Fixed:** `typedef struct point { ... } Point;`

**How to avoid it:** if the compiler does not know a type, first look at its description, and not at the line that uses it.
:::

::: mistake const in front of a hidden pointer
```c file=hidden-pointer.c
#include <stdio.h>

struct point {
    int x;
    int y;
};
typedef struct point *PointPtr;

static void show(const PointPtr p)
{
    p->x = 99;
    printf("%d %d\n", p->x, p->y);
}

int main(void)
{
    struct point p = {1, 2};

    show(&p);
    printf("%d\n", p.x);
    return 0;
}
```

```output for=hidden-pointer.c
99 2
99
```

**What you see:** the function promises `const`, and changes the point all the same. No warning.

**Why:** `const PointPtr` is not `const struct point *`. The `const` belongs to the *whole* type, and that is the pointer. So the address is constant, and not the target: `struct point *const p`.

**Fixed:** `static void show(const struct point *p)`. Now the compiler reports the assignment.

**How to avoid it:** do not put a star into a `typedef` for data. A pointer should look like a pointer.
:::

Some shorter ones:

- **`p = {1, 2};`** outside of a declaration. Here, the type must stand in front: `p = (struct point){1, 2};`.
- **Setting a member twice**: `{.x = 1, .x = 2}`. The last one wins. `-Wextra` warns about it.
- **`(struct point){.x = 1}` and expecting that `y` is kept.** A compound literal is a *new* structure, and `y` becomes 0. If you want to change only one member, assign only this one.
- **Names ending in `_t`.** They are reserved by POSIX, the standard of the Unix systems. Many programs use them all the same. In your own code, take another ending, or capital letters.

::: wondering
**May I mix values with and without names?** Yes. After `.brightness = 10`, a value without a name goes into the *next* member. But nobody can read that quickly. Write either all of them with names or none.

**Is there a name for "all others"?** GCC knows `[0 ... 9] = 5` for arrays, but this is not standard C. For structures, there is nothing: the rest is always 0. So choose your members so that 0 is a sensible value.

**Does a compound literal cost time?** No more than a normal local variable. Mostly, the compiler puts the values straight into registers.
:::

::: tip Let 0 be the normal case
If the rest becomes 0 automatically, then design your structure so that 0 means "as usual". So call a member `disabled` or `muted`, and not `enabled`, if nearly everything is switched on. Then `= {0}` is always a valid, sensible state, and new members do not disturb old code.
:::

::: bug-story When the members were shuffled
Attackers who break into a program often need to know *where* something lies in memory: "the pointer to the function is the third member." In 2016, developers of the Linux kernel therefore tried out an unusual idea. While translating, the compiler should *shuffle* the members of important structures at random. Each kernel is then a bit different, and the attacker has to guess.

There was only one problem. In some places of the kernel, structures were still filled in the old way, `{open_file, read_file, close_file}`, without names. After shuffling, `read_file` would have ended up in the wrong place. So before it could begin, Kees Cook and others went through these places and sent in one small change after the other: "use designated initializers".

Code with names simply did not notice the shuffling. This is a good test for your own start values: would they still be right if somebody shuffled the members tonight?
:::

## Longer lives for nameless things [Deeper]

A compound literal in a function lives until the end of the *block* in which it stands. Outside of all functions, it lives as long as the program.

```c file=literal-life.c
#include <stdio.h>

struct node {
    const char *text;
    const int *numbers;
    int count;
};

static const struct node table[] = {
    {"primes", (const int[]){2, 3, 5, 7}, 4},
    {"squares", (const int[]){1, 4, 9}, 3}
};

int main(void)
{
    for (size_t i = 0; i < sizeof table / sizeof table[0]; i++) {
        printf("%-8s", table[i].text);
        for (int k = 0; k < table[i].count; k++) {
            printf(" %d", table[i].numbers[k]);
        }
        printf("\n");
    }
    return 0;
}
```

```output for=literal-life.c
primes   2 3 5 7
squares  1 4 9
```

So there are compound literals for arrays as well, and here, they give each line of the table an array of its own length. If this table stood *inside* a function, its arrays would live only until the end of the block. You could use them there, but you must not hand back an address of them.

With them, one can also imitate something that C does not have: parameters with names.

```c file=named-arguments.c
#include <stdio.h>

struct beep {
    int hertz;
    int milliseconds;
    int repeat;
};

static void beep(const struct beep *b)
{
    printf("%d Hz, %d ms, %d times\n", b->hertz, b->milliseconds, b->repeat);
}

int main(void)
{
    beep(&(struct beep){.hertz = 440, .milliseconds = 200, .repeat = 3});
    return 0;
}
```

```output for=named-arguments.c
440 Hz, 200 ms, 3 times
```

`&(struct beep){...}` is allowed, because there really is a variable. If a function has more than four parameters, this form is often better to read than a row of numbers.

## The exact rules [Expert]

- A compound literal is an *lvalue*: one may take its address and assign to it. In a function, it has automatic storage duration, bound to the surrounding block. Outside, it has static storage duration, and then the values must be constants. C23 also allows `(static const struct point){1, 2}`.
- Within the initialiser list, the order in which the expressions are *evaluated* is not fixed. So do not write two calls with side effects into one list.
- If a member is set twice, whether the first expression is evaluated at all is not fixed either.
- There are four namespaces: labels for `goto`, tags (of `struct`, `union` and `enum` together), the members of each structure separately, and all the rest (variables, functions, `typedef` names, enumeration constants). So `struct colour` and `enum colour` in the same block are an error.
- A `typedef` obeys the same scopes as a variable. In an inner block, a variable can hide it.
- Since C11, the same `typedef` may be repeated with the same type. Before that, it was an error.
- C++ knows designated initialisers only since C++20, and there, they must be in the order of the members.

## Exercises [Core]

Save your answers in `my-work/08-03/`, and check them from there with
`python3 ../../tools/try.py 08-03 1`.

::: exercise 1 Predict, then change
What does this program print?

```c file=ex1-start.c
#include <stdio.h>

struct colour {
    int red;
    int green;
    int blue;
};

int main(void)
{
    struct colour c = {.blue = 9, .red = 1};
    int steps[6] = {[4] = 7, [1] = 3};

    printf("%d %d %d\n", c.red, c.green, c.blue);
    c = (struct colour){.green = 5};
    printf("%d %d %d\n", c.red, c.green, c.blue);
    for (int i = 0; i < 6; i++) {
        printf("%d ", steps[i]);
    }
    printf("\n");
    return 0;
}
```

```output for=ex1-start.c predict
1 0 9
0 5 0
0 3 0 0 7 0
```

Save it as `ex1.c`. Change one line so that the second line of the output is `1 5 9`.

::: hint
What does the compound literal do with `red` and `blue`?
:::

::: hint
Change only the one member, with a dot.
:::

::: solution
```c file=ex1.c
#include <stdio.h>

struct colour {
    int red;
    int green;
    int blue;
};

int main(void)
{
    struct colour c = {.blue = 9, .red = 1};
    int steps[6] = {[4] = 7, [1] = 3};

    printf("%d %d %d\n", c.red, c.green, c.blue);
    c.green = 5;
    printf("%d %d %d\n", c.red, c.green, c.blue);
    for (int i = 0; i < 6; i++) {
        printf("%d ", steps[i]);
    }
    printf("\n");
    return 0;
}
```

```output for=ex1.c
1 0 9
1 5 9
0 3 0 0 7 0
```
:::
:::

::: exercise 2 Complete the menu
Two things are missing: the type names, and the table with designated initialisers. Every key has a text and a function. For the keys `h`, `t` and `q`, fill the table so that the program works. Save it as `ex2.c`.

```c file=ex2-starter.c starter
#include <stdio.h>

/* Your code here: Action as a name for "function without parameters and result",
   and Entry for a structure with the members text and action */

static void help(void)
{
    printf("Nobody can help you.\n");
}

static void tea(void)
{
    printf("Milk or lemon?\n");
}

static void quit(void)
{
    printf("Bye.\n");
}

static const Entry menu[128] = {
    /* your code here */
};

int main(void)
{
    const char *typed = "txhq";

    for (int i = 0; typed[i] != '\0'; i++) {
        const Entry *entry = &menu[(unsigned char)typed[i]];

        if (entry->action == NULL) {
            printf("%c?\n", typed[i]);
        } else {
            printf("[%s] ", entry->text);
            entry->action();
        }
    }
    return 0;
}
```

The output should be:

```
[tea] Milk or lemon?
x?
[help] Nobody can help you.
[quit] Bye.
```

::: hint
`typedef void Action(void);` In the structure, the member is a pointer: `Action *action;`.
:::

::: hint
A character is a number, and so also an index: `['h'] = {.text = "help", .action = help},`
:::

::: solution
```c file=ex2.c
#include <stdio.h>

typedef void Action(void);

typedef struct {
    const char *text;
    Action *action;
} Entry;

static void help(void)
{
    printf("Nobody can help you.\n");
}

static void tea(void)
{
    printf("Milk or lemon?\n");
}

static void quit(void)
{
    printf("Bye.\n");
}

static const Entry menu[128] = {
    ['h'] = {.text = "help", .action = help},
    ['q'] = {.text = "quit", .action = quit},
    ['t'] = {.text = "tea", .action = tea}
};

int main(void)
{
    const char *typed = "txhq";

    for (int i = 0; typed[i] != '\0'; i++) {
        const Entry *entry = &menu[(unsigned char)typed[i]];

        if (entry->action == NULL) {
            printf("%c?\n", typed[i]);
        } else {
            printf("[%s] ", entry->text);
            entry->action();
        }
    }
    return 0;
}
```

```output for=ex2.c
[tea] Milk or lemon?
x?
[help] Nobody can help you.
[quit] Bye.
```

All other 125 entries are 0, so their pointers are `NULL`. That is how the program recognises unknown keys. (For typed input, you would also have to check that the character is below 128.)
:::
:::

::: exercise 3 Repair the drawing
The program should print `circle at 3,4 radius 5`, then `circle at 0,0 radius 5`. It has three mistakes that the compiler finds, and one that it does not find. Save it as `ex3.c`.

```c file=ex3-starter.c starter
#include <stdio.h>

struct point {
    int x;
    int y;
};

struct circle {
    struct point centre;
    int radius;
} Circle;

static void show(const Circle *c)
{
    printf("circle at %d,%d radius %d\n", c->centre.x, c->centre.y, c->radius);
}

int main(void)
{
    Circle c = {.centre = {.y = 3, .x = 4}, .radius = 5};

    show(&c);
    c.centre = {0};
    show(c);
    return 0;
}
```

::: hint
What is `Circle`: a type or a variable?
:::

::: hint
Outside of a declaration, start values need a type in front of them. And compare the first line of the output with the task.
:::

::: solution
```c file=ex3.c
#include <stdio.h>

struct point {
    int x;
    int y;
};

typedef struct circle {
    struct point centre;
    int radius;
} Circle;

static void show(const Circle *c)
{
    printf("circle at %d,%d radius %d\n", c->centre.x, c->centre.y, c->radius);
}

int main(void)
{
    Circle c = {.centre = {.x = 3, .y = 4}, .radius = 5};

    show(&c);
    c.centre = (struct point){0};
    show(&c);
    return 0;
}
```

```output for=ex3.c
circle at 3,4 radius 5
circle at 0,0 radius 5
```
:::
:::

::: exercise 4 From an empty file
Write a program `ex4.c` with a function `void print_box(const Box *box)` that draws a frame made of characters. The type `Box` has the members `width`, `height`, `fill` and `border` (both `char`) and `title` (`const char *`). 0 or `NULL` always means "as usual":

| Member | Usual value |
|---|---|
| `width` | 10 |
| `height` | 3 |
| `fill` | a space |
| `border` | `#` |
| `title` | no title |

If there is a title, it stands in a line of its own above the box. Call it three times with compound literals: with everything as usual, then with `width` 5 and `fill` `.`, and then with the title `Hi`, `height` 2 and `border` `*`.

```
##########
#        #
##########
#####
#...#
#####
Hi
**********
**********
```

::: hint
The first call: `print_box(&(Box){0});`
:::

::: hint
Make a copy at the beginning of the function: `Box b = *box;`. Then put in the usual value for each member that is 0. After that, you only work with `b`.
:::

::: solution
```c file=ex4.c
#include <stdio.h>

typedef struct {
    int width;
    int height;
    char fill;
    char border;
    const char *title;
} Box;

static void print_box(const Box *box)
{
    Box b = *box;

    if (b.width == 0) {
        b.width = 10;
    }
    if (b.height == 0) {
        b.height = 3;
    }
    if (b.fill == '\0') {
        b.fill = ' ';
    }
    if (b.border == '\0') {
        b.border = '#';
    }

    if (b.title != NULL) {
        printf("%s\n", b.title);
    }
    for (int row = 0; row < b.height; row++) {
        for (int col = 0; col < b.width; col++) {
            int edge = row == 0 || row == b.height - 1 || col == 0 || col == b.width - 1;

            putchar(edge ? b.border : b.fill);
        }
        putchar('\n');
    }
}

int main(void)
{
    print_box(&(Box){0});
    print_box(&(Box){.width = 5, .fill = '.'});
    print_box(&(Box){.title = "Hi", .height = 2, .border = '*'});
    return 0;
}
```

```output for=ex4.c
##########
#        #
##########
#####
#...#
#####
Hi
**********
**********
```

If the function gets a sixth property one day, none of the three calls has to be changed.
:::
:::

::: challenge 5 Units that cannot be mixed
Write the types `Celsius` and `Fahrenheit` as structures with one `double value`, and:

- `Fahrenheit to_fahrenheit(Celsius c)` and `Celsius to_celsius(Fahrenheit f)`
- `Celsius celsius_average(const Celsius *values, size_t count)`; for 0 values, the result is 0

Test one of the two conversions with `assert`. Create a table for the seven days with designated initialisers and the `enum` from the beginning of this chapter, in which only Monday (18.0), Wednesday (21.5) and Friday (24.5) have been measured. But now there is a problem: 0 degrees is a real temperature. So how do you recognise a day without a measurement? Find a solution in which the unmentioned days are automatically "not measured".

The program prints the average of the measured days in both units:

```
3 days, average 21.3 C = 70.4 F
```

(Fahrenheit = Celsius × 9 / 5 + 32.)

::: hint
Which value do unmentioned members get? Then give each day a second member for which this value means "not measured".
:::

::: hint
`typedef struct { bool measured; Celsius temperature; } Day;` (with `stdbool.h`) and `[MONDAY] = {true, {18.0}}`. Collect the measured ones in an array.
:::

::: solution
```c file=ex5.c
#include <assert.h>
#include <stdbool.h>
#include <stdio.h>

enum { MONDAY, TUESDAY, WEDNESDAY, THURSDAY, FRIDAY, SATURDAY, SUNDAY, DAYS };

typedef struct {
    double value;
} Celsius;

typedef struct {
    double value;
} Fahrenheit;

typedef struct {
    bool measured;
    Celsius temperature;
} Day;

static Fahrenheit to_fahrenheit(Celsius c)
{
    return (Fahrenheit){c.value * 9.0 / 5.0 + 32.0};
}

static Celsius to_celsius(Fahrenheit f)
{
    return (Celsius){(f.value - 32.0) * 5.0 / 9.0};
}

static Celsius celsius_average(const Celsius *values, size_t count)
{
    double sum = 0.0;

    if (count == 0) {
        return (Celsius){0.0};
    }
    for (size_t i = 0; i < count; i++) {
        sum += values[i].value;
    }
    return (Celsius){sum / (double)count};
}

int main(void)
{
    static const Day week[DAYS] = {
        [MONDAY] = {.measured = true, .temperature = {18.0}},
        [WEDNESDAY] = {.measured = true, .temperature = {21.5}},
        [FRIDAY] = {.measured = true, .temperature = {24.5}}
    };
    Celsius values[DAYS];
    size_t count = 0;

    assert(to_celsius((Fahrenheit){212.0}).value == 100.0);

    for (int day = 0; day < DAYS; day++) {
        if (week[day].measured) {
            values[count] = week[day].temperature;
            count++;
        }
    }

    Celsius average = celsius_average(values, count);

    printf("%zu days, average %.1f C = %.1f F\n",
           count, average.value, to_fahrenheit(average).value);
    return 0;
}
```

```output for=ex5.c
3 days, average 21.3 C = 70.4 F
```

`to_fahrenheit(to_fahrenheit(x))` is now an error of the compiler. With two `typedef double`, it would simply be a wrong number.
:::
:::

## Quiz [Core]

```quiz
Q: What is the greatest advantage of `{.width = 5, .height = 3}` over `{5, 3}`?
- [ ] The program becomes faster :: The machine code is the same.
- [x] It stays right if the members are moved or added to :: Yes. And the reader sees what is meant.
- [ ] It needs less memory :: The structure has the same size.
why: The name says for whom the value is meant, and not the position.

Q: What is `(struct point){1, 2}`?
- [x] A nameless variable with start values :: Yes, a compound literal. You can even take its address.
- [ ] A cast of two numbers :: It looks like it, but round brackets with a type *in front of braces* are something else.
- [ ] A new type :: The type `struct point` must already exist.
why: Practical for handing over, handing back and resetting.

Q: What does `typedef int Metres;` do?
- [x] It gives `int` a second name :: Yes, and nothing more. `Metres` and `int` can be mixed at will.
- [ ] It creates a new type that cannot be mixed with `int` :: For that, you need a structure.
- [ ] It creates a variable `Metres` :: This would be so without the word `typedef`.
why: A nickname, and not a new person.

Q: Why should you not hide the star of a pointer in a `typedef`?
- [x] One no longer sees that it is an address, and `const` takes effect in another place than expected :: Yes.
- [ ] It is forbidden :: It is allowed, and you will find it in some libraries.
- [ ] The program becomes slower :: Names have no influence on this.
why: `const PointPtr p` protects the address, and not the target.
```

## Summary [Core]

::: summary
- `.member = value` and `[index] = value` say for whom a start value is meant. Everything not mentioned becomes 0.
- `(type){...}` creates a nameless structure in the middle of an expression. It lives until the end of the block.
- `typedef` gives an existing type a second name. It creates no new type and no protection.
- Real protection against mixing things up is given by a structure with one member.
- Tags have a namespace of their own. With a `typedef`, one can do without the word `struct`.
- Do not hide pointers to data in a `typedef`.

| To do this | Write this |
|---|---|
| start values with names | `struct s x = {.a = 1, .b = 2};` |
| table with an index | `int t[DAYS] = {[MONDAY] = 9};` |
| reset everything later | `x = (struct s){0};` |
| hand over directly | `f(&(struct s){.a = 1});` |
| short type name | `typedef struct s { ... } S;` |
| name for a function type | `typedef void Action(void);`, then `Action *a;` |
:::

In this chapter, the line `enum { MONDAY, TUESDAY, ... }` has done more than you perhaps noticed: it gave names to seven numbers. What else an `enum` can do, and how one packs several yes-no answers into a single number, comes next.
