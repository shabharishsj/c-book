# Pointers to pointers

In January 2022, security researchers published a hole that existed on nearly every Linux computer, for more than twelve years. It was in a small program called `pkexec`. Its task: you give it the name of another program, and if you are allowed to, it starts this program with the rights of the administrator. For example, `pkexec ls` starts `ls`. With a trick, *every* user could become the administrator in less than a second.

The trick was to start the program with nothing: not even with its own name. A program gets a list of its arguments. `pkexec` began to read at the second entry, because the first one is normally the program's own name. But this list was empty. In memory, directly behind it, lies another list: *settings* of the user, texts such as `LANG=en`, which each program gets from the shell. The user can choose them freely. So `pkexec` took a setting for an argument, and it even changed it. What came of it, you will see at the end of this chapter.

Both lists are of the same kind: a row of addresses, each of which leads to a text. Their type is written `char **`. In this chapter, you learn how to deal with two stars.

::: goals
- Follow a pointer to a pointer, step by step
- Let a function change a pointer of its caller
- Store a list of texts as an array of pointers
- Decide between a grid of characters and an array of pointers
:::

## A second level [Core]

A pointer is a variable. So it lies somewhere in memory, and so it has an address of its own. You can store this address in another pointer:

```c file=levels.c
#include <stdio.h>

int main(void)
{
    int n = 5;
    int *p = &n;
    int **pp = &p;

    printf("%d %d %d\n", n, *p, **pp);
    **pp = 6;
    printf("%d\n", n);
    return 0;
}
```

```output for=levels.c
5 5 5
6
```

`int **pp` is read from right to left again: "pp is a pointer to a pointer to an int". Each star in an expression follows one arrow:

| Expression | Type | What it is |
|---|---|---|
| `pp` | `int **` | the address of `p` |
| `*pp` | `int *` | `p` itself, so the address of `n` |
| `**pp` | `int` | `n` itself |

```memory-diagram for=levels.c title="Two arrows"
# pp leads to p, and p leads to n | 9
[main]
n | 0x7fffffffe534 | 5
p | 0x7fffffffe538 | 0x7fffffffe534 -> n
pp | 0x7fffffffe540 | 0x7fffffffe538 -> p
```

::: mental-model A locker with a slip in it
You know the slip of paper with a [locker number](06-01-addresses-and-pointers.md). Now you have a slip with the number of a locker in which there is *another slip*. You go to the first locker, take out the number, and only with that do you go to the second locker, where the thing itself is.

If somebody exchanges the slip in the first locker, the same way suddenly leads to a different thing. That is exactly what pointers to pointers are for.

**Where this breaks down:** nobody would do that with real lockers for a single thing. In C, you hardly ever need it for a single `int` either. The use lies in the next two sections.
:::

## Changing a pointer of the caller [Core]

A function that should change an `int` of the caller needs its address, so an `int *`. A function that should change a *pointer* of the caller needs the address of this pointer, so one star more. It is the same rule as always.

Here is a function that cuts the next word off a text. The caller keeps a pointer that says how far one has read, and the function moves it on:

```c file=next-word.c
#include <stdbool.h>
#include <stdio.h>

/* Prints the next word at *position, and moves *position behind it.
   Hands back false if there is none left. */
bool print_next_word(const char **position)
{
    const char *p = *position;

    while (*p == ' ') {
        p++;
    }
    if (*p == '\0') {
        return false;
    }
    printf("[");
    while (*p != ' ' && *p != '\0') {
        printf("%c", *p);
        p++;
    }
    printf("]\n");
    *position = p;
    return true;
}

int main(void)
{
    const char *line = "  pointers to  pointers";
    const char *position = line;

    while (print_next_word(&position)) {
        /* nothing more to do here */
    }
    return 0;
}
```

```output for=next-word.c
[pointers]
[to]
[pointers]
```

Three steps, which you will find again in many functions of this kind:

1. **Fetch:** `const char *p = *position;` makes a local copy, so that you do not have to write two stars all the time.
2. **Work** with `p`, as usual.
3. **Store:** `*position = p;` writes the new place back to the caller.

If you forget step 3, the program prints the first word for ever. If the parameter were only `const char *position`, the same would happen: the function would move its own copy.

```quiz
Q: A function should make a `double *` of its caller point to something else. Which parameter does it need?
- [ ] `double *p` :: With this, it can change the `double` at the end, but not the pointer of the caller.
- [x] `double **p` :: Yes. The address of the thing that is to be changed, so one star more.
- [ ] `double p` :: This is a copy of a number.
why: To change something of the type T, a function needs a pointer to T. Here, T is `double *`.
```

## A list of texts [Core]

The most frequent use of two stars is a list of texts. For a fixed text, you store its address, in a `const char *`. So for a list of fixed texts, you take an array of such addresses:

```c file=list.c
#include <stdio.h>

int main(void)
{
    const char *planets[] = {"Mercury", "Venus", "Earth", "Mars"};
    size_t count = sizeof planets / sizeof planets[0];

    for (size_t i = 0; i < count; i++) {
        printf("%zu. %s\n", i + 1, planets[i]);
    }
    planets[1] = "Morning star";
    printf("%s, %c\n", planets[1], planets[2][0]);
    return 0;
}
```

```output for=list.c
1. Mercury
2. Venus
3. Earth
4. Mars
Morning star, E
```

`planets` is an array of 4 *pointers*. The letters do not lie in it. They lie somewhere else, each text in its own place, in the area for data that live as long as the program (*static*):

```memory-diagram title="Four addresses, and four texts somewhere else"
# The array contains only addresses
[main]
planets[0] | 1000 | 5000 -> static.m
planets[1] | 1008 | 5008 -> static.v
planets[2] | 1016 | 5014 -> static.e
planets[3] | 1024 | 5020 -> static.r
[static]
m | 5000 | "Mercury"
v | 5008 | "Venus"
e | 5014 | "Earth"
r | 5020 | "Mars"
```

- `planets[1]` is one of the addresses. You can print it with `%s`, or put another address in its place. No letter is copied for that.
- `planets[2][0]` first takes the address number 2 and from there the letter number 0.

If you hand this array to a function, it turns into the address of its first element, as always. The first element is a `const char *`. So its address is a `const char **`. There you have the two stars:

```c file=print-all.c
#include <stdio.h>

void print_all(const char *texts[], size_t count)    /* or: const char **texts */
{
    for (size_t i = 0; i < count; i++) {
        printf("%s%s", i > 0 ? ", " : "", texts[i]);
    }
    printf("\n");
}

int main(void)
{
    const char *days[] = {"Mon", "Tue", "Wed"};

    print_all(days, 3);
    print_all(days + 1, 2);
    return 0;
}
```

```output for=print-all.c
Mon, Tue, Wed
Tue, Wed
```

### Exchanging without copying

If you want to sort such a list, you do not move a single letter. You only exchange the addresses. For that, `swap` needs the address of two pointers:

```c file=swap-texts.c
#include <stdio.h>

void swap_texts(const char **a, const char **b)
{
    const char *kept = *a;

    *a = *b;
    *b = kept;
}

int main(void)
{
    const char *names[] = {"Christopher", "Al"};

    swap_texts(&names[0], &names[1]);
    printf("%s %s\n", names[0], names[1]);
    return 0;
}
```

```output for=swap-texts.c
Al Christopher
```

Compare this with [the class list in Part 5](05-06-strings-by-hand.md), where every exchange copied three complete rows.

## Grid or array of pointers? [Core]

You now know two ways to store several texts:

| | `char list[4][8]` | `const char *list[4]` |
|---|---|---|
| contains | the letters themselves | addresses of texts |
| memory | 4 rows of 8 letters: 32 bytes, always | 4 addresses of 8 bytes each, and the texts as well |
| length of a text | at most 7 letters | as long as you like, each one different |
| change letters | yes | no, if they are texts in quotes |
| exchange two entries | copy all letters | exchange two addresses |
| good for | texts that are typed in | fixed texts, long lists, sorting |

An array of pointers whose "rows" have different lengths is called **ragged**, like a sheet of paper with a torn edge. It works for numbers, too:

```c file=ragged.c
#include <stdio.h>

int main(void)
{
    const int first[] = {1};
    const int second[] = {1, 1};
    const int third[] = {1, 2, 1};
    const int *rows[] = {first, second, third};

    for (int r = 0; r < 3; r++) {
        for (int c = 0; c <= r; c++) {
            printf("%d ", rows[r][c]);
        }
        printf("\n");
    }
    return 0;
}
```

```output for=ragged.c
1
1 1
1 2 1
```

`rows[r][c]` looks exactly like an access to a grid. But something different happens: first an address is fetched, and then one goes there. In a grid, there are no addresses at all. That is why you cannot hand a grid to a function that expects a `const int **`, and vice versa.

```flow alt="Which form for a list of texts? Do the texts come from the user, or do their letters change? Then a grid of characters. If they are fixed, an array of pointers."
Do the letters come from the user, or do they change while the program runs? -yes-> A grid of characters: `char list[10][16]`
Do the letters come from the user, or do they change while the program runs? -no, they are fixed texts-> An array of pointers: `const char *list[]`
```

## The arguments of a program [Core]

When you type `gcc hello.c -o hello`, GCC gets the words that stand behind its name. Your own program can get them, too. For that, `main` has a second form:

```c file=args.c args="red 42"
#include <stdio.h>

int main(int argc, char *argv[])
{
    for (int i = 0; i < argc; i++) {
        printf("%d: %s\n", i, argv[i]);
    }
    printf("the end is NULL: %d\n", argv[argc] == NULL);
    return 0;
}
```

For this recording, it was started with `./prog red 42`:

```output for=args.c
0: ./prog
1: red
2: 42
the end is NULL: 1
```

`argc` says how many texts there are. `argv` is an array of pointers to them, so it is a `char **`. The first one is normally the name under which the program was started. And behind the last one stands `NULL`, so that you can also find the end without `argc`.

Everything arrives as text, the 42 as well. How to make numbers out of it safely comes in [Safe input](06-13-safe-input.md), and [Part 9](09-20-arguments-and-environment.md) shows how real programs deal with options.

Now you can understand the story from the beginning. Normally, `argc` is at least 1. But a program that starts another one may hand over an *empty* list:

```layers alt="The memory at the start. In the normal case: argv 0 is the name, argv 1 is an argument, argv 2 is NULL, and then come the settings. With an empty list: argv 0 is NULL, and where the program looks for argv 1, there is already the first setting."
In memory | place 0 | place 1 | place 2 | place 3
Normally | `argv[0]`: the name | `argv[1]`: an argument | `NULL`: the end | first setting
Empty list | `NULL`: the end | first setting | second setting | third setting
```

So this happened, step by step:

1. The attacker started `pkexec` with an empty list. `argc` was 0.
2. `pkexec` did not check `argc`. It read `argv[1]`, which lies outside of the array. There, it found the first setting, which the attacker had chosen.
3. It took this text for the name of the program that it should start. It searched the folders for a program with this name, and wrote the name *with its folder* back to `argv[1]`, for example `/usr/bin/ls` in place of `ls`. But this was the place of the first setting. So `pkexec` had put a new text into the list of its own settings.
4. By choosing the names of folders and files cleverly, the attacker decided what this new text was. It was a setting that says: "in this folder, you find ready-made code that you may need." It is so dangerous that Linux removes it before it starts a program such as `pkexec`. But now it was there again.
5. A moment later, `pkexec` wanted to print an error message, needed some of this ready-made code, and fetched it from the attacker's folder. So the attacker's code ran with the rights of the administrator.

(Today, Linux no longer allows an empty list.) So: never touch `argv[i]` without having compared `i` with `argc`.

::: in-firmware Tables of texts in a menu
A device with a small display often has a menu: `static const char *const menu[] = {"Start", "Settings", "Info"};`. It contains two `const`. The first one says that the letters do not change, and the second one that the addresses in the table do not change either. A chip has a large memory for the program and a small one for variables. With both `const`, the whole table can stay in the large one. Without the second `const`, the addresses could change. So the table must be copied into the small memory when the device starts. With hundreds of texts in five languages, that makes several kilobytes.
:::

## Mistakes everyone makes [Core]

::: mistake Forgetting to store the result
```c file=forgot-star.c broken
#include <stdio.h>

void skip_spaces(const char **position)
{
    const char *p = *position;

    while (*p == ' ') {
        p++;
    }
}

int main(void)
{
    const char *text = "   hi";

    skip_spaces(&text);
    printf("[%s]\n", text);
    return 0;
}
```

```output for=forgot-star.c
[   hi]
```

**What you see:** the spaces are still there.

**Why:** `p` is a local copy. It has walked on, but nobody has told the caller.

**Fixed:** at the end `*position = p;`

**How to avoid it:** fetch, work, *store*. Look for the third step in every function with two stars.
:::

::: mistake A forgotten comma
```c file=comma.c broken
#include <stdio.h>

int main(void)
{
    const char *colours[] = {
        "red",
        "green"
        "blue",
        "yellow"
    };

    printf("%zu colours\n", sizeof colours / sizeof colours[0]);
    printf("%s\n", colours[1]);
    return 0;
}
```

```output for=comma.c
3 colours
greenblue
```

**What you see:** three colours in place of four, and one is called "greenblue".

**Why:** two texts directly next to each other are [joined](05-05-strings.md). It is correct C, and GCC does not warn here.

**Fixed:** the missing comma behind `"green"`.

**How to avoid it:** put a comma behind *every* entry, also behind the last one. That is allowed, and new lines can then be added without danger. And let the compiler check the number: `_Static_assert(sizeof colours / sizeof colours[0] == 4, "four colours");`
:::

Some shorter ones:

- **`char *names[3];` and then `scanf("%s", names[0])`.** The array contains three wild addresses, and no room for letters.
- **`planets[1][0] = 'v';`.** The texts in quotes must not be changed. With `const char *`, the compiler notices.
- **`argv[1]` without a check.** If the user types only `./prog`, `argc` is 1 and `argv[1]` is `NULL`. If you print it or follow it, that is undefined behaviour.
- **`*pp++`.** The `++` is stronger than the star. So this moves `pp` itself. To move the pointer to which `pp` points, you need `(*pp)++`.

::: wondering
**Are there three stars?** It is possible, but rare. Suppose that a function should create a whole list of texts and store its address in a variable `char **list` of the caller. Then it needs the address of this variable, a `char ***`. Four or more are a sign that something should be built differently.

**Does it have to be `char *argv[]`, or may I write `char **argv`?** For a parameter, both mean the same. You will see both.

**Is `int **` the same as `int [3][4]`, then?** No. In a grid, there are only numbers, and no addresses. Remember [the last but one chapter](06-04-arrays-versus-pointers.md): an array contains its elements.
:::

::: tip One star at a time
If you meet an expression such as `*list[i]`, write the type next to each step. `list` is a `char **`. `list[i]` is a `char *`, the text number `i`. `*list[i]` is a `char`, the first letter of this text. Each star and each pair of brackets takes away exactly one star from the type. `(*list)[i]` is something else. Here, the star comes first. `*list` is the first text, and `(*list)[i]` is the letter number `i` in this first text.
:::

::: fun-fact A question of good taste
At the TED conference in 2016, Linus Torvalds was asked what he understands by "good taste" in programming. He showed two versions of the same function. It works on a chain of entries: a variable `first` contains the address of the first entry, and each entry contains the address of the next one. To remove an entry, you must change the address that leads to it. For most entries, this address is in the entry before. But for the first one, it is in the variable `first`. So the first version, the one that every student learns, has an extra `if` for this case.

The second version uses a pointer to a pointer. It remembers only *where the address lies* that leads to the entry. Whether that is inside another entry or in the variable `first`, does not matter any more. The special case has disappeared. For him, seeing a problem in such a way is good taste. In [Part 14](14-03-linked-list.md), you will write this function yourself.
:::

## Lists that know their end [Deeper]

`argv` ends with `NULL`, as a string ends with `'\0'`. You can do the same with your own lists. Then you need no count:

```c file=null-end.c
#include <stdio.h>

void print_all(const char *const *texts)
{
    for (; *texts != NULL; texts++) {
        printf("%s\n", *texts);
    }
}

int main(void)
{
    const char *const menu[] = {"Start", "Settings", "Info", NULL};

    print_all(menu);
    return 0;
}
```

```output for=null-end.c
Start
Settings
Info
```

`const char *const *texts`: a pointer to constant pointers to constant characters. (In the `for`, the first part is empty, because `texts` already has its first value.) The function changes neither the texts nor the list. Only `texts` itself walks.

This has the same strength and the same weakness as with strings: no number has to be handed over, but if somebody forgets the `NULL`, the loop runs on.

## The exact rules [Expert]

- The standard names two forms of `main`: `int main(void)` and `int main(int argc, char *argv[])`. Compilers may allow others, such as a third parameter for the settings of the user. (They are called *environment variables*.)
- `argc` may be 0, and `argv[argc]` is always a null pointer. Since 2022, Linux makes sure that a program is never started with an empty list: it puts an empty text in there.
- The texts in `argv` may be changed, and the parameters `argc` and `argv` themselves as well. The standard guarantees it.
- A `char **` does not turn into a `const char **` by itself. The reason was in [the last chapter](06-05-const-correctness.md). For a function with the parameter `const char *texts[]`, the call with `argv` would need a cast.

## Exercises [Core]

Save your answers in `my-work/06-06/`, and check them from there with
`python3 ../../tools/try.py 06-06 1`.

::: exercise 1 Predict, then change
What does this program print? Draw the arrows.

```c file=ex1-start.c
#include <stdio.h>

int main(void)
{
    int a = 1;
    int b = 2;
    int *p = &a;
    int *q = &b;
    int **pp = &p;

    **pp = 10;
    *pp = q;
    **pp = 20;
    pp = &q;
    *q = **pp + 1;
    printf("%d %d %d\n", a, b, *p);
    return 0;
}
```

```output for=ex1-start.c predict
10 21 21
```

Save it as `ex1.c`, and change only the line `*pp = q;`, so that it prints `20 3 20`.

::: hint
Which variable does the line `**pp = 20;` have to change in the new version?
:::

::: hint
Without this line, `p` would still point to `a`. You can delete it, or replace it by something that has no effect, such as `*pp = &a;`.
:::

::: solution
```c file=ex1.c
#include <stdio.h>

int main(void)
{
    int a = 1;
    int b = 2;
    int *p = &a;
    int *q = &b;
    int **pp = &p;

    **pp = 10;
    *pp = &a;
    **pp = 20;
    pp = &q;
    *q = **pp + 1;
    printf("%d %d %d\n", a, b, *p);
    return 0;
}
```

```output for=ex1.c
20 3 20
```
:::
:::

::: exercise 2 Complete the reading of numbers
`read_digits` should read a whole number (only digits) from a text, hand it back, and move the pointer of the caller behind it. Then `main` can read `"12+345"`: a number, the sign, and another number. Save the program as `ex2.c`, and complete the function.

```c file=ex2-starter.c starter
#include <assert.h>
#include <stdio.h>

int read_digits(const char **position)
{
    return 0;
}

int main(void)
{
    const char *text = "12+345";
    int a = read_digits(&text);

    assert(a == 12);
    assert(*text == '+');
    text++;

    int b = read_digits(&text);

    assert(*text == '\0');
    printf("%d + %d = %d\n", a, b, a + b);
    return 0;
}
```

::: hint
Fetch, work, store. And how does "12" become the number 12? First 1, then 1 * 10 + 2.
:::

::: hint
As long as `*p` is from `'0'` to `'9'`: `number = number * 10 + (*p - '0')`, and go on by one.
:::

::: solution
```c file=ex2.c
#include <assert.h>
#include <stdio.h>

int read_digits(const char **position)
{
    const char *p = *position;
    int number = 0;

    while (*p >= '0' && *p <= '9') {
        number = number * 10 + (*p - '0');
        p++;
    }
    *position = p;
    return number;
}

int main(void)
{
    const char *text = "12+345";
    int a = read_digits(&text);

    assert(a == 12);
    assert(*text == '+');
    text++;

    int b = read_digits(&text);

    assert(*text == '\0');
    printf("%d + %d = %d\n", a, b, a + b);
    return 0;
}
```

```output for=ex2.c
12 + 345 = 357
```

For very long numbers, this would overflow. In [Safe input](06-13-safe-input.md), you get a tool that notices it.
:::
:::

::: exercise 3 Repair the search for the shortest one
The program should print the shortest name, `Bo`. It has three mistakes. Save it as `ex3.c`.

```c file=ex3-starter.c starter
#include <stdio.h>

size_t text_length(const char *text)
{
    size_t n = 0;

    while (text[n] != '\0') {
        n++;
    }
    return n;
}

void find_shortest(const char *names[], size_t count, const char *result)
{
    result = names[0];
    for (size_t i = 1; i < count; i++) {
        if (sizeof names[i] < sizeof result) {
            result = names[i];
        }
    }
}

int main(void)
{
    const char *names[] = {"Anna", "Christopher", "Bo", "Dora"};
    const char *shortest = "nobody";

    find_shortest(names, sizeof names, shortest);
    printf("%s\n", shortest);
    return 0;
}
```

::: hint
The function should change a pointer of `main`. How many stars does the parameter need?
:::

::: hint
The other two mistakes both have to do with `sizeof`. One should be a length of a text, and the other one a number of elements.
:::

::: solution
```c file=ex3.c
#include <stdio.h>

size_t text_length(const char *text)
{
    size_t n = 0;

    while (text[n] != '\0') {
        n++;
    }
    return n;
}

void find_shortest(const char *names[], size_t count, const char **result)
{
    *result = names[0];
    for (size_t i = 1; i < count; i++) {
        if (text_length(names[i]) < text_length(*result)) {
            *result = names[i];
        }
    }
}

int main(void)
{
    const char *names[] = {"Anna", "Christopher", "Bo", "Dora"};
    const char *shortest = "nobody";

    find_shortest(names, sizeof names / sizeof names[0], &shortest);
    printf("%s\n", shortest);
    return 0;
}
```

```output for=ex3.c
Bo
```

With only one result, it would be simpler to hand it back: `const char *find_shortest(...)`.
:::
:::

::: exercise 4 From an empty file
Write a program `ex4.c` that prints its arguments in *reverse* order, without its own name, all on one line with one space between them, and on a second line how many letters they have together. Without any argument, it prints `Nothing to do.` and returns 1.

`./ex4 one two three` prints:

```
three two one
11 letters
```

::: hint
The last argument has the index `argc - 1`. Where must the loop stop, so that the name of the program does not appear?
:::

::: hint
With a space *between* the words, the first one that is printed is a special case: print the space in front of each word, except for the first.
:::

::: solution
```c file=ex4.c args="one two three"
#include <stdio.h>

size_t text_length(const char *text)
{
    size_t n = 0;

    while (text[n] != '\0') {
        n++;
    }
    return n;
}

int main(int argc, char *argv[])
{
    size_t letters = 0;

    if (argc < 2) {
        printf("Nothing to do.\n");
        return 1;
    }
    for (int i = argc - 1; i >= 1; i--) {
        printf("%s%s", i < argc - 1 ? " " : "", argv[i]);
        letters += text_length(argv[i]);
    }
    printf("\n%zu letters\n", letters);
    return 0;
}
```

```output for=ex4.c
three two one
11 letters
```

```output for=ex4.c args="" exit=1
Nothing to do.
```

```output for=ex4.c args="'two words' x"
x two words
10 letters
```

The last test was started with `./ex4 'two words' x`. The quotes in the shell make one argument out of two words.
:::
:::

::: challenge 5 Sorting without copying
You have a list of fixed texts, and you want to print it in two orders: once by the alphabet, and once by length. The original list must stay as it is.

Create a second array of *pointers*, fill it with the same addresses, and sort only that one. Write one function `void sort_texts(const char *list[], size_t count, bool by_length)`, which exchanges addresses with `swap_texts`. If two texts have the same length, the alphabet decides.

For the list `pear`, `fig`, `banana`, `kiwi`, `apple`, print:

```
alphabet: apple banana fig kiwi pear
length:   fig kiwi pear apple banana
original: pear fig banana kiwi apple
```

::: hint
Write a function `bool comes_before(const char *a, const char *b, bool by_length)`, so that `sort_texts` does not have to know anything about the rules.
:::

::: hint
For the comparison, copy `compare_texts` from [Strings by hand](05-06-strings-by-hand.md). Its result is below 0 if the first text comes first in the alphabet. The sorting itself is the selection sort that you know: look for the first one among the remaining ones, and exchange.
:::

::: solution
```c file=ex5.c
#include <stdbool.h>
#include <stdio.h>

enum { COUNT = 5 };

size_t text_length(const char *text)
{
    size_t n = 0;

    while (text[n] != '\0') {
        n++;
    }
    return n;
}

int compare_texts(const char *a, const char *b)
{
    while (*a != '\0' && *a == *b) {
        a++;
        b++;
    }
    return (unsigned char)*a - (unsigned char)*b;
}

bool comes_before(const char *a, const char *b, bool by_length)
{
    if (by_length && text_length(a) != text_length(b)) {
        return text_length(a) < text_length(b);
    }
    return compare_texts(a, b) < 0;
}

void swap_texts(const char **a, const char **b)
{
    const char *kept = *a;

    *a = *b;
    *b = kept;
}

void sort_texts(const char *list[], size_t count, bool by_length)
{
    for (size_t i = 0; i < count; i++) {
        size_t first = i;

        for (size_t k = i + 1; k < count; k++) {
            if (comes_before(list[k], list[first], by_length)) {
                first = k;
            }
        }
        swap_texts(&list[i], &list[first]);
    }
}

void print_all(const char *title, const char *list[], size_t count)
{
    printf("%-9s", title);
    for (size_t i = 0; i < count; i++) {
        printf(" %s", list[i]);
    }
    printf("\n");
}

int main(void)
{
    const char *fruit[COUNT] = {"pear", "fig", "banana", "kiwi", "apple"};
    const char *sorted[COUNT] = {NULL};

    for (size_t i = 0; i < COUNT; i++) {
        sorted[i] = fruit[i];
    }

    sort_texts(sorted, COUNT, false);
    print_all("alphabet:", sorted, COUNT);
    sort_texts(sorted, COUNT, true);
    print_all("length:", sorted, COUNT);
    print_all("original:", fruit, COUNT);
    return 0;
}
```

```output for=ex5.c
alphabet: apple banana fig kiwi pear
length:   fig kiwi pear apple banana
original: pear fig banana kiwi apple
```

Databases do the same: the data stay where they are, and for each order there is a list of addresses, an *index*. And the `bool` parameter for the order is a bit clumsy. In the chapter on function pointers, you will hand over the rule itself.
:::
:::

## Quiz [Core]

```quiz
Q: `int n = 3; int *p = &n; int **pp = &p;` What is `*pp`?
- [x] The address of `n` :: Yes. `*pp` is `p`, and `p` contains the address of `n`.
- [ ] 3 :: For that, you need a second star.
- [ ] The address of `p` :: This is `pp` itself.
why: Each star follows exactly one arrow.

Q: `const char *list[10];` What does this array contain?
- [ ] 10 characters :: This would be `char list[10]`.
- [ ] 10 texts of equal length :: The letters are not in the array at all.
- [x] 10 addresses of texts :: Yes. The texts lie somewhere else, and each can have a different length.
why: Read from right to left: list is an array of 10 pointers to constant characters.

Q: What is the advantage of an array of pointers when you sort long texts?
- [ ] The texts are compared faster :: Comparing takes just as long.
- [x] Only addresses are exchanged, and no letters are copied :: Yes. That is fast, and independent of the length.
- [ ] It needs no memory :: The addresses need 8 bytes each.
why: The texts stay where they are. Only the order of the addresses changes.

Q: A program is started with `./prog a b`. What are `argc` and `argv[2]`?
- [ ] 2 and `NULL` :: The name of the program is counted, too.
- [ ] 3 and `"a"` :: `"a"` is `argv[1]`.
- [x] 3 and `"b"` :: Yes. `argv[0]` is the name, then come `"a"` and `"b"`.
why: The first entry is the name of the program itself.
```

## Summary [Core]

::: summary
- A pointer is a variable, too, so it has an address. `int **` is the address of an `int *`.
- To change a pointer of the caller, a function needs its address: one star more. Fetch, work, store.
- A list of fixed texts is an array of pointers: `const char *list[]`. As a parameter, it is a `const char **`.
- A grid contains the letters themselves. An array of pointers contains only addresses.
- `argv` is an array of pointers to texts, with `NULL` at the end. Check `argc` first.

| To do this | Write this |
|---|---|
| list of fixed texts | `const char *list[] = {"a", "b"};` |
| number of entries | `sizeof list / sizeof list[0]` |
| hand it over | `void f(const char *list[], size_t count)` |
| move the pointer of the caller | `*position = p;` |
| arguments of the program | `int main(int argc, char *argv[])` |
:::

`const char *list[10]`, `int (*row)[4]`, `char **`: the declarations are becoming difficult. There is a simple rule with which you can read *every* one of them, however wild it looks. That is what comes next.
