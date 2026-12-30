# Structs

Three runners, three names, three times. The program sorts by time, so that the fastest one is at the front:

```c file=apart.c broken
#include <stdio.h>

int main(void)
{
    const char *names[] = {"Ada", "Bob", "Mia"};
    double seconds[] = {14.2, 12.9, 13.5};

    /* sort the times */
    for (int i = 0; i < 3; i++) {
        for (int k = i + 1; k < 3; k++) {
            if (seconds[k] < seconds[i]) {
                double kept = seconds[i];

                seconds[i] = seconds[k];
                seconds[k] = kept;
            }
        }
    }
    for (int i = 0; i < 3; i++) {
        printf("%d. %s %.1f\n", i + 1, names[i], seconds[i]);
    }
    return 0;
}
```

```output for=apart.c
1. Ada 12.9
2. Bob 13.5
3. Mia 14.2
```

Ada has won? She was the slowest! The sorting works: the times are in the right order. But *only* the times were sorted. The names stayed where they were:

```layers alt="Before sorting: index 0 is Ada with 14.2, 1 is Bob with 12.9, 2 is Mia with 13.5. After sorting, the names are still Ada, Bob, Mia, but the times are 12.9, 13.5, 14.2."
Index | 0 | 1 | 2
`names`, before and after | Ada | Bob | Mia
`seconds` before | 14.2 | 12.9 | 13.5
`seconds` after | 12.9 | 13.5 | 14.2
```

What belongs together was in two different arrays, and has fallen apart.

One could exchange the names as well each time. And if the club, the year of birth and the start number come on top of it? Then there are five arrays and five exchanges, and one day, somebody forgets one. It would be better if a runner were *one thing*.

::: goals
- Combine values that belong together in a structure
- Read and change single members
- Work with arrays of structures
- Decide which values belong into one structure
:::

## One thing with several parts [Core]

A **structure** is a type that you make yourself. It consists of several parts, its **members**. Each member has a name and a type, and the types may be different. (`number` is the start number of the runner.)

```c file=runner.c
#include <stdio.h>

struct runner {
    const char *name;
    int number;
    double seconds;
};

int main(void)
{
    struct runner ada = {"Ada", 7, 14.2};

    ada.seconds = 13.8;
    printf("%d %s %.1f\n", ada.number, ada.name, ada.seconds);
    return 0;
}
```

```output for=runner.c
7 Ada 13.8
```

There are two separate steps in it:

1. **`struct runner { ... };`** describes the *type*: every runner has a name, a number and a time. This creates no variable and uses no memory. It is a form, and nobody has filled it in yet. Do not forget the semicolon at the end.
2. **`struct runner ada`** creates a *variable* of this type. Now there is memory for all three members, and each of them behaves like a variable.

`runner` is called the **tag** of the structure. The type is called `struct runner`, with both words.

With the **dot**, you get to a member: `ada.seconds` is a perfectly normal `double`. You can do with it everything that you can do with a `double`: read, assign, add, or take its address with `&ada.seconds`.

```memory-diagram title="struct runner ada"
# One variable with three members
[main]
ada.name | 1000 | 5000 -> static.text
ada.number | 1008 | 7
ada.seconds | 1016 | 13.8
[static]
text | 5000 | "Ada"
```

The members lie in the memory in the order in which you wrote them. Between them, there may be small gaps. Here, `number` ends at 1011, and `seconds` begins only at 1016, so four bytes are unused. (You know the reason from [Alignment](07-07-alignment.md): a `double` needs an address divisible by 8. [Struct layout](08-06-struct-layout.md) goes into it.)

::: mental-model An index card
A structure type is a printed index card with empty fields: name, number, time. A variable is *one* such card, filled in. You can have as many cards as you like, and all of them have the same fields. If you hand somebody the card, they get everything at once, and nothing can get lost on the way.

**Where this breaks down:** on a card, you can write a note in the margin. A structure has exactly the fields that were printed on it, for ever.
:::

## Giving values [Core]

| Written | Result |
|---|---|
| `struct runner r = {"Ada", 7, 14.2};` | in the order of the members |
| `struct runner r = {"Ada"};` | the rest becomes 0. With `-Wextra`, GCC warns that something is missing. |
| `struct runner r = {0};` | everything 0, and pointers `NULL` |
| `struct runner r = {.number = 7, .name = "Ada"};` | with names, in any order. The rest becomes 0. |
| `struct runner r;` | in a function: anything at all. Outside of functions, or with `static`: everything 0. |

The form with the names is the best one for all structures with more than two or three members. You see what the number means, and it stays right if somebody adds a member later. You will find more about it in [Clean initialising and names](08-03-clean-initialising-and-names.md).

`= {...}` is allowed only in the declaration. Later, you assign the members one by one, `r.number = 8;`, or a whole other structure of the same type, `r = other;`.

```quiz
Q: What does `struct point { int x; int y; };` do on a line of its own?
- [ ] It creates a variable `point` with two numbers :: No variable is created. `point` is the tag of the type.
- [ ] It creates two variables, `x` and `y` :: `x` and `y` exist only as members of a variable of this type.
- [x] It describes a new type :: Yes. Memory is needed only when a variable of this type is declared.
why: First the form, and then the cards.
```

## Arrays of structures [Core]

Structures really become useful in larger numbers. An array of runners is declared like every other one:

```c file=race.c
#include <stdio.h>

struct runner {
    const char *name;
    int number;
    double seconds;
};

int main(void)
{
    struct runner race[] = {
        {"Ada", 7, 14.2},
        {"Bob", 3, 12.9},
        {"Mia", 9, 13.5}
    };
    int count = (int)(sizeof race / sizeof race[0]);

    for (int i = 0; i < count; i++) {
        int first = i;

        for (int k = i + 1; k < count; k++) {
            if (race[k].seconds < race[first].seconds) {
                first = k;
            }
        }

        struct runner kept = race[i];

        race[i] = race[first];
        race[first] = kept;
    }

    for (int i = 0; i < count; i++) {
        printf("%d. %-5s (%d) %.1f\n", i + 1, race[i].name, race[i].number, race[i].seconds);
    }
    return 0;
}
```

```output for=race.c
1. Bob   (3) 12.9
2. Mia   (9) 13.5
3. Ada   (7) 14.2
```

This is selection sort: `first` is the index of the fastest runner among those that are not yet in their place. Bob has won, and his number is still with him. Look at the exchange with `kept`: a *whole* runner is exchanged, with everything that belongs to it. It no longer matters how many members there are. The mistake from the beginning is not possible any more.

`race[k].seconds` is read from left to right: from the array the element `k`, and of it the member `seconds`. Dot and square brackets both bind very tightly, and stand at the top of [the table of precedence](04-10-order-in-expressions.md).

## What belongs into a structure? [Core]

A structure is a decision about *meaning*. These questions help:

- **Do the values describe the same thing?** Name, number and time of a runner: yes. The time of a runner and the temperature on that day: no. The temperature belongs to the race.
- **Do they change together, and are they handed over together?** If three parameters always appear side by side, they want to be a structure.
- **Does one of them not make any sense without the others?** A list without its length, for example. Pointer, count and capacity from [Growing memory safely](07-03-growing-memory-safely.md) are the best example.

```flow alt="Do several values describe the same thing? If yes, make a structure out of them. If no, leave them apart. Are there many such things? Then an array of structures and not several arrays."
Do the values describe one and the same thing? -yes-> Make a structure out of them -> Do you need many of these things? -yes-> An array of structures
Do you need many of these things? -no-> A single variable
Do the values describe one and the same thing? -no-> Leave them apart
```

::: in-firmware One structure per sensor
A device with eight sensors has the number of its connection, a correction factor, the last value and the time of the last measurement for each of them. Beginners write `connection1`, `connection2`, `factor1`, `factor2` and so on: 32 variables. With an array `struct sensor sensors[] = {{1, 0.98}, {2, 1.03}, ...};`, one loop handles all of them. And if a ninth sensor is added, only one more pair of braces is needed. In [Part 16](16-05-register-structs-and-vendor-headers.md), you will see that even the hardware of a chip is described with structures.
:::

## Mistakes everyone makes [Core]

::: mistake Forgetting the semicolon after the type
```c file=semicolon.c should-fail
#include <stdio.h>

struct point {
    int x;
    int y;
}

int main(void)
{
    struct point p = {1, 2};

    printf("%d %d\n", p.x, p.y);
    return 0;
}
```

```output for=semicolon.c tool=compiler
semicolon.c:8:1: error: expected ‘;’, identifier or ‘(’ before ‘int’
    8 | int main(void)
      | ^~~
```

**What you see:** the message points to the innocent line with `main`, although the mistake is in the line before the empty one. (Some other compilers, such as Clang, point to the end of the structure.)

**Why:** the description of a type is a declaration, and it ends with a semicolon. Between the brace and the semicolon, one may write the names of variables of this type, `} p, q;`. So GCC still expected something of this kind when it came to `int`.

**Fixed:** `};`

**How to avoid it:** if GCC complains about a line in which everything is right, look at the line above it.
:::

::: mistake Comparing with ==
```c file=compare.c should-fail
#include <stdio.h>

struct point {
    int x;
    int y;
};

int main(void)
{
    struct point a = {1, 2};
    struct point b = {1, 2};

    printf("%d\n", a == b);
    return 0;
}
```

```output for=compare.c tool=compiler
compare.c: In function ‘main’:
compare.c:13:22: error: invalid operands to binary == (have ‘struct point’ and ‘struct point’)
   13 |     printf("%d\n", a == b);
      |                      ^~
```

**What you see:** "invalid operands to binary ==".

**Why:** C can assign structures, but not compare them. It does not know what "equal" means for you. Are two runners equal if they have the same number, or only if everything is the same?

**Fixed:** `a.x == b.x && a.y == b.y`

**How to avoid it:** decide for each type which members count, and compare these. (How to put this into a function, you will see in the next chapter.)
:::

Some shorter ones:

- **`runner ada;` without `struct`.** In C, the word belongs to the name of the type. (In C++, one may leave it out.)
- **`struct runner.seconds`.** The dot needs a *variable*, and not a type.
- **A local structure without start values.** Its members contain anything at all. `= {0}` costs nothing.
- **Texts in structures.** `const char *name` stores only the address. For a text in quotes, that is enough. A name that the user types is different: it is read into an array, and the next name is read into the *same* array. Then all structures would contain the same address, and so the same name. In this case, the structure needs an array of its own, or a copy on the heap with a clear owner.

::: wondering
**Can a structure contain an array?** Yes, `char name[32];` as a member is very common. Then the letters lie *in* the structure, and are copied together with it. At the start, you can fill it as usual: `struct person p = {"Ada"};`. Later, `p.name = "Bob";` is an error, as with every array. Copy the letters, for example with `snprintf(p.name, sizeof p.name, "%s", "Bob");`, or read directly into it: `scanf("%31s", p.name)`.

**Can a structure contain another one?** Yes, and that is a topic of [the next chapter](08-02-structs-in-functions.md).

**Can two structures have members with the same name?** Yes. `x` in `struct point` has nothing to do with `x` in another one. Each structure is a world of its own.
:::

::: tip Give the type a name in the singular
`struct runner`, not `struct runners`: a variable of this type is *one* runner. The array may then have the plural: `struct runner runners[20];`. If you cannot find a simple noun for a structure, then perhaps things have been put into it that do not belong together.
:::

::: bug-story One line too low
Around 2006, scientists at a well-known university in the USA published something that gave hope to people with cancer. In the cells of a tumour, some genes are more active than others. From this, the scientists wanted to predict which drug would help. Soon, the first patients were being treated on the basis of it.

Two statisticians, Keith Baggerly and Kevin Coombes, tried to repeat the calculation. But with the same data, they did not get the results that had been published. After a long search, they found one of the reasons. The names of the genes were in one list and the measurements in another. One of the lists had a heading, and the program did not expect it. So everything was shifted by *one line*:

```layers alt="The list of names begins with a heading, then gene A, gene B. The list of measurements begins directly with the values of gene A, then of gene B. Put side by side, gene A gets the values of gene B."
Line | 1 | 2 | 3
List of names | heading | gene A | gene B
List of measurements | values of A | values of B | values of C
```

The program put line 2 next to line 2. So gene A got the values of gene B, and each gene had the values of its neighbour.

There were more mistakes of this kind, and nobody could rely on the predictions. In 2010, the treatment of patients by this method was stopped for good, and later, many of the scientific papers were withdrawn.

What belongs together should be stored together. Two lists that match only by their position fall apart silently, as in the first program of this chapter.
:::

## Structures without a name [Deeper]

The tag may be missing if you need the type only once. Then the name of the variable stands directly behind the closing brace, here `months`:

```c file=no-tag.c
#include <stdio.h>

static const struct {
    const char *name;
    int days;
} months[] = {
    {"January", 31}, {"February", 28}, {"March", 31}
};

int main(void)
{
    int total = 0;

    for (size_t i = 0; i < sizeof months / sizeof months[0]; i++) {
        total += months[i].days;
    }
    printf("%s to %s: %d days\n", months[0].name, months[2].name, total);
    return 0;
}
```

```output for=no-tag.c
January to March: 90 days
```

This is a common form for small tables: the type, the variable and the data in one declaration. In the same way, the table of commands from [Function pointers](06-08-function-pointers.md) can now be written in a better way. There, the names and the functions were in two arrays that had to match. Now each entry has two members, `const char *name;` and `bool (*run)(void);`, and the table begins with `{"up", up}, {"down", down}`.

## The exact rules [Expert]

- Two structures with the same members, but with different tags, are *different* types. They cannot be assigned to each other. Two without a tag are always different from each other, too.
- A structure must have at least one member. GCC allows an empty one as well, but that is not standard C.
- The members lie in the order of the declaration, with increasing addresses. In front of the first one, there is never a gap, so the address of the structure is also that of its first member.
- With `= {0}`, all members get the value 0 of their type. What is in the gaps between the members is not fixed in C17. That is why `memcmp` is not suitable for comparing.
- If a structure is declared inside a function, its tag is known only there.
- A structure can be the element of an array, and an array can be a member of a structure. But a structure cannot contain itself, only a *pointer* to its own type.

## Exercises [Core]

Save your answers in `my-work/08-01/`, and check them from there with
`python3 ../../tools/try.py 08-01 1`.

::: exercise 1 Predict, then change
What does this program print?

```c file=ex1-start.c
#include <stdio.h>

struct box {
    int width;
    int height;
    int depth;
};

int main(void)
{
    struct box a = {.width = 2, .height = 3};
    struct box b = a;

    b.width = 10;
    b.depth = a.depth + 5;
    printf("%d %d %d\n", a.width, a.height, a.depth);
    printf("%d %d %d\n", b.width, b.height, b.depth);
    return 0;
}
```

```output for=ex1-start.c predict
2 3 0
10 3 5
```

Save it as `ex1.c`, and change only the declaration of `a`, so that the first line is `0 3 4`. Do not write any 0.

::: hint
What do members get that are missing in the braces?
:::

::: hint
`{.height = 3, .depth = 4}`
:::

::: solution
```c file=ex1.c
#include <stdio.h>

struct box {
    int width;
    int height;
    int depth;
};

int main(void)
{
    struct box a = {.height = 3, .depth = 4};
    struct box b = a;

    b.width = 10;
    b.depth = a.depth + 5;
    printf("%d %d %d\n", a.width, a.height, a.depth);
    printf("%d %d %d\n", b.width, b.height, b.depth);
    return 0;
}
```

```output for=ex1.c
0 3 4
10 3 9
```

`b = a` copies everything. After that, the two have nothing to do with each other any more.
:::
:::

::: exercise 2 Complete the shopping list
In the table, the two numbers behind each name say how many pieces are to be bought, and what *one* piece costs, in cents. Complete the structure `item` and the loop. The program should print a line for each item, with the price for all its pieces, and the total. Save it as `ex2.c`.

```
2 x bread     500
1 x cheese    430
6 x eggs      210
total        1140
```

```c file=ex2-starter.c starter
#include <stdio.h>

struct item {
    const char *name;
    /* two members are missing here */
};

int main(void)
{
    const struct item list[] = {
        {"bread", 2, 250},
        {"cheese", 1, 430},
        {"eggs", 6, 35}
    };
    int total = 0;

    for (size_t i = 0; i < sizeof list / sizeof list[0]; i++) {
        /* your code here */
    }
    printf("total       %5d\n", total);
    return 0;
}
```

::: hint
In which order do the values stand in the table? The members must have the same order.
:::

::: hint
Per line: `count * cents`. The format is `"%d x %-8s%5d\n"`.
:::

::: solution
```c file=ex2.c
#include <stdio.h>

struct item {
    const char *name;
    int count;
    int cents;
};

int main(void)
{
    const struct item list[] = {
        {"bread", 2, 250},
        {"cheese", 1, 430},
        {"eggs", 6, 35}
    };
    int total = 0;

    for (size_t i = 0; i < sizeof list / sizeof list[0]; i++) {
        int price = list[i].count * list[i].cents;

        printf("%d x %-8s%5d\n", list[i].count, list[i].name, price);
        total += price;
    }
    printf("total       %5d\n", total);
    return 0;
}
```

```output for=ex2.c
2 x bread     500
1 x cheese    430
6 x eggs      210
total        1140
```
:::
:::

::: exercise 3 Repair the weather station
The program should print the warmest of three days, `Tuesday 24.5`. It has four mistakes. Save it as `ex3.c`.

```c file=ex3-starter.c starter
#include <stdio.h>

struct day {
    const char *name;
    double degrees;
}

int main(void)
{
    struct day week[3] = {{"Monday", 19.0}, {24.5, "Tuesday"}, {"Wednesday", 21.0}};
    day warmest = week[0];

    for (int i = 1; i < 3; i++) {
        if (week.degrees[i] > warmest.degrees) {
            warmest = week[i];
        }
    }
    printf("%s %.1f\n", warmest.name, warmest.degrees);
    return 0;
}
```

::: hint
Repair one message of the compiler after the other, beginning at the top.
:::

::: hint
`week` is an array, and it has no members. Its *elements* have some.
:::

::: solution
```c file=ex3.c
#include <stdio.h>

struct day {
    const char *name;
    double degrees;
};

int main(void)
{
    struct day week[3] = {{"Monday", 19.0}, {"Tuesday", 24.5}, {"Wednesday", 21.0}};
    struct day warmest = week[0];

    for (int i = 1; i < 3; i++) {
        if (week[i].degrees > warmest.degrees) {
            warmest = week[i];
        }
    }
    printf("%s %.1f\n", warmest.name, warmest.degrees);
    return 0;
}
```

```output for=ex3.c
Tuesday 24.5
```
:::
:::

::: exercise 4 From an empty file
Write a program `ex4.c` that reads up to 20 books: the title as one word (at most 30 letters), the year and the number of pages. It stops at the end of the input, or when `scanf` cannot read the three values any more. Then it prints the oldest book, the thickest one, and the average number of pages, rounded down.

```
Moby 1851 635
Dracula 1897 418
Emma 1815 474
oldest: Emma (1815)
thickest: Moby (635)
average: 509
```

(The first three lines are typed.) Without any book, it prints `no books`. If two books are equally old or equally thick, take the one that was typed first. After 20 books, it stops reading.

::: hint
Here, the title comes from the user. So the structure needs an array: `char title[31];`.
:::

::: hint
Read into a separate variable first: `scanf("%30s %d %d", b.title, &b.year, &b.pages) == 3`. Then `books[count] = b;`. Remember the *index* of the oldest one, and of the thickest one.
:::

::: solution
```c file=ex4.c input="Moby 1851 635\nDracula 1897 418\nEmma 1815 474\n"
#include <stdio.h>

enum { MAX = 20 };

struct book {
    char title[31];
    int year;
    int pages;
};

int main(void)
{
    struct book books[MAX] = {0};
    struct book b = {0};
    int count = 0;
    int oldest = 0;
    int thickest = 0;
    long pages = 0;

    while (count < MAX && scanf("%30s %d %d", b.title, &b.year, &b.pages) == 3) {
        books[count] = b;
        if (b.year < books[oldest].year) {
            oldest = count;
        }
        if (b.pages > books[thickest].pages) {
            thickest = count;
        }
        pages += b.pages;
        count++;
    }
    if (count == 0) {
        printf("no books\n");
        return 0;
    }
    printf("oldest: %s (%d)\n", books[oldest].title, books[oldest].year);
    printf("thickest: %s (%d)\n", books[thickest].title, books[thickest].pages);
    printf("average: %ld\n", pages / count);
    return 0;
}
```

```output for=ex4.c
Moby 1851 635
Dracula 1897 418
Emma 1815 474
oldest: Emma (1815)
thickest: Moby (635)
average: 509
```

```output for=ex4.c input=""
no books
```

`books[count] = b;` also copies the letters of the title, because the array lies inside of the structure. With `const char *title`, all books would have the same address, and so the same title.
:::
:::

::: challenge 5 The timetable
A bus stop has a timetable. Each entry has a line (a number), a destination, and a time as hour and minute. Create a fixed table with these entries, in this order:

| Number of the bus line | Destination | Time |
|---|---|---|
| 5 | Harbour | 14:50 |
| 12 | Airport | 14:07 |
| 5 | Harbour | 15:20 |
| 7 | Museum | 14:35 |

The program reads a time such as `14:30` (`scanf` with `%d:%d` does it), and prints the next *two* buses from this time on, in the right order, with the waiting time:

```
Time: 14:30
7 Museum in 5 min
5 Harbour in 20 min
```

If there is only one left, it prints only this one. If there is none, `No more buses today.` For a wrong time, such as `25:00`, `14:75` or `abc`, it prints nothing more and returns 1.

::: hint
Convert times into minutes since midnight. Then comparing and subtracting are easy.
:::

::: hint
Sort a copy of the table by time. After that, go through it and take the first two that are not earlier than the time that was typed.
:::

::: solution
```c file=ex5.c input="14:30\n"
#include <stdio.h>

struct departure {
    int line;
    const char *destination;
    int hour;
    int minute;
};

static int minutes(int hour, int minute)
{
    return hour * 60 + minute;
}

int main(void)
{
    struct departure table[] = {
        {5, "Harbour", 14, 50},
        {12, "Airport", 14, 7},
        {5, "Harbour", 15, 20},
        {7, "Museum", 14, 35}
    };
    const int count = (int)(sizeof table / sizeof table[0]);
    int hour = 0;
    int minute = 0;
    int shown = 0;

    printf("Time: ");
    if (scanf("%d:%d", &hour, &minute) != 2
        || hour < 0 || hour > 23 || minute < 0 || minute > 59) {
        return 1;
    }

    /* insertion sort by time */
    for (int i = 1; i < count; i++) {
        struct departure d = table[i];
        int k = i;

        while (k > 0 && minutes(table[k - 1].hour, table[k - 1].minute)
                        > minutes(d.hour, d.minute)) {
            table[k] = table[k - 1];
            k--;
        }
        table[k] = d;
    }

    for (int i = 0; i < count && shown < 2; i++) {
        int wait = minutes(table[i].hour, table[i].minute) - minutes(hour, minute);

        if (wait >= 0) {
            printf("%d %s in %d min\n", table[i].line, table[i].destination, wait);
            shown++;
        }
    }
    if (shown == 0) {
        printf("No more buses today.\n");
    }
    return 0;
}
```

```output for=ex5.c
Time: 14:30
7 Museum in 5 min
5 Harbour in 20 min
```

```output for=ex5.c input="15:00\n"
Time: 15:00
5 Harbour in 20 min
```

```output for=ex5.c input="23:59\n"
Time: 23:59
No more buses today.
```

```output for=ex5.c input="25:00\n" exit=1
Time: 25:00
```

Hour and minute also belong together. In the next chapter, they get a structure of their own, inside of the other one.
:::
:::

## Quiz [Core]

```quiz
Q: What is the difference between an array and a structure?
- [ ] A structure can only contain numbers :: It can contain anything, even arrays.
- [ ] A structure lies on the heap :: It lies where you declare it, like every variable.
- [x] The elements of an array all have the same type, and one reaches them by an index. The members of a structure can have different types, and one reaches them by their names :: Yes.
why: The one is a row of equal things, and the other one is one thing with several properties.

Q: `struct point p = {3};` What is `p.y`?
- [ ] 3 :: The 3 is only for the first member.
- [ ] Anything at all :: This would be so without any initialiser.
- [x] 0 :: Yes. Members that are missing in the braces become 0.
why: The same rule as for arrays.

Q: `struct runner a = race[0]; a.seconds = 0;` What has changed in `race`?
- [ ] `race[0].seconds` is 0 now :: `a` is a copy.
- [ ] The whole element was removed from the array :: Elements cannot be taken out by copying.
- [x] Nothing :: Yes. An assignment copies all members.
why: Structures behave like an `int` when you assign them.

Q: How do you get the name of the third runner in `struct runner race[10]`?
- [ ] `race.name[2]` :: `race` is an array and has no members.
- [ ] `race[3].name` :: This is the fourth one.
- [x] `race[2].name` :: Yes. First the element, and then the member.
why: From the outside to the inside: which one, and what of it.
```

## Summary [Core]

::: summary
- A structure combines values that belong together into one type of your own.
- `struct point { ... };` describes the type, and `point` is its tag. `struct point p;` creates a variable.
- The dot leads to a member: `x.member`. It behaves like a normal variable.
- Assigning copies everything. Comparing with `==` is not possible.
- For many equal things: *one* array of structures, and not several arrays side by side.

| To do this | Write this |
|---|---|
| describe a type | `struct point { int x; int y; };` |
| create and fill | `struct point p = {.x = 1, .y = 2};` |
| everything 0 | `struct point p = {0};` |
| read, change | `p.x`, `p.x = 5;` |
| array of them | `struct point path[100];`, `path[i].x` |
:::

So far, everything has happened in `main`. How does one hand a runner over to a function? As a copy, like an `int`, or as an address, like an array? Both are possible, and that is the first question of the next chapter.
