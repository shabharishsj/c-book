# Arrays versus pointers

This program consists of two files. In one of them lies an array with three numbers. In the other one, it is used. You build them together, with `gcc data.c two-files.c -o two-files`, and there is no warning:

```c file=data.c part
int numbers[3] = {10, 20, 30};
```

```c file=two-files.c broken with="data.c" exit=SIGSEGV
#include <stdio.h>

extern int *numbers;    /* defined in data.c */

int main(void)
{
    printf("start\n");
    printf("%d\n", numbers[0]);
    return 0;
}
```

```output for=two-files.c exit=SIGSEGV
start
```

It crashes at `numbers[0]`, the most harmless access that there is. The only thing that is wrong is the star in line 3. `extern int numbers[];` would have been right. (`extern` says: "this exists, but it is made in another file." The size may be left out, because the other file has fixed it.)

But are an array and a pointer not the same? You can write `p[2]` and `a[2]`. You can hand both to a function. In many places, one takes the place of the other without anybody noticing. And yet they are two different things, and the processor does something different for each of them.

::: goals
- Say what an array is, what a pointer is, and what is different in memory
- Name the places in which an array turns into an address, and those in which it does not
- Choose between `char s[]` and `const char *s` with a reason
- Read an array parameter correctly, also with `static` in the brackets
:::

## Two different things [Core]

```c file=sizes.c
#include <stdio.h>

int main(void)
{
    int a[5] = {1, 2, 3, 4, 5};
    int *p = a;

    printf("a: %2zu bytes\n", sizeof a);
    printf("p: %2zu bytes\n", sizeof p);
    printf("%d %d\n", a[3], p[3]);
    return 0;
}
```

```output for=sizes.c
a: 20 bytes
p:  8 bytes
4 4
```

`a` **is** the five numbers. They lie directly where `a` lies. `p` is a small variable of its own, with 8 bytes. In it lies an *address*, and only there do you find the numbers:

```memory-diagram for=sizes.c title="An array, and a pointer to it"
# a is the numbers, p leads to them | 8
[main]
a[0] | 0x7fffffffe520 | 1
a[1] | 0x7fffffffe524 | 2
a[2] | 0x7fffffffe528 | 3
a[3] | 0x7fffffffe52c | 4
a[4] | 0x7fffffffe530 | 5
p | 0x7fffffffe518 | 0x7fffffffe520 -> a[0]
```

So the processor has to do different things for `a[3]` and `p[3]`:

- `a[3]`: the array lies at a fixed place, and the compiler knows this place. Go three elements further, and read. That is *one* reading from memory.
- `p[3]`: the compiler knows only where `p` itself lies. So *first read the address out of `p`*. Then go three elements further from there, and read. These are *two* readings.

Now you can explain the crash at the beginning. `extern int *numbers;` says: "at the place `numbers`, there lies an address". In truth, the numbers lie there. An address has 8 bytes. So the program read the first 8 bytes, and that is where the 10 and the 20 lie, with 4 bytes each. It put these 8 bytes together and treated them as one address:

```layers alt="The memory at the place numbers: 10, 20 and 30, each with 4 bytes. With int numbers[], the 10 is the first element. With int *numbers, the 10 and the 20 together are taken for one address."
In memory | 10 | 20 | 30
`int numbers[]` | element 0 | element 1 | element 2
`int *numbers` | half of an address | the other half | not used
```

Then it went to this place, where nothing of the program lies. The compiler could not notice it, because it sees only one file at a time. And the linker, which puts the two together, compares only the *names*, and not the types.

| | Array `int a[5]` | Pointer `int *p` |
|---|---|---|
| contains | the elements | one address |
| `sizeof` | all elements together | 8 bytes, or 4 on small chips |
| can lead to something else | no. `a = ...` is an error, because `a` is no variable for an address. | yes. `p = ...` |
| own memory for elements | yes, from the declaration on | no. It needs a target. |
| without a first value, in a function | the elements are random | the *address* is random, so it is wild |

::: mental-model A house and an address
An array is a row of houses. A pointer is a visiting card on which an address is printed. With both, you can say "the third house from here". But you can put things only into the houses, and not into the card. You can cross out the address on the card and write down another one. The houses stay where they are.

**Where this breaks down:** in a conversation, one says "I live in Mill Street 5", and means house and address at the same time. C does this, too: in most places, the name of an array is taken for its address. That is where the mix-up comes from.
:::

## When an array turns into an address [Core]

You already know the word **decay**. The complete rule is short: *wherever an array is used, the compiler puts the address of its first element in its place*. That holds for the name of an array, for a row of a grid, and also for a text in quotes, which is an array of characters. There are only three exceptions. In them, the array itself is meant:

| Exception | What you get |
|---|---|
| `sizeof a` | the size of the whole array |
| `&a` | the address of the array as a whole. It is the same number as the address of `a[0]`, but `&a + 1` would jump over the entire array. |
| `char s[] = "cat";` | the text in quotes is copied into the array |

Everything else is decay:

| Written | What happens |
|---|---|
| `int *p = a;` | `p` gets the address of `a[0]` |
| `a[3]` | becomes `*(a + 3)`. Even here, the address of `a[0]` is used. (It does not have to be read from memory. The compiler knows it.) |
| `f(a)` | the function gets the address of `a[0]` |
| `a == b` | two addresses are compared |
| `if (a)` | always true, because the address of an array is never `NULL` |

The array itself does not change. It does not "become" a pointer. Only in this one expression, its address is used. (The diagram is about names of arrays. The third exception is about a text in quotes, so it does not appear there.)

```flow alt="The name of an array stands in an expression. Does it stand after sizeof or after an ampersand? Then the whole array is meant. If not, the address of the first element is used."
The compiler meets the name of an array, `a` -> Does it stand directly after `sizeof` or `&`? -no-> The address of the first element is used, as in `a[3]`, `f(a)`, `p = a`
Does it stand directly after `sizeof` or `&`? -yes-> The whole array is meant
```

```quiz
Q: `int a[10]; int *p = a;` Which line is *not* allowed?
- [x] `a = p;` :: Yes, this is an error. An array cannot be assigned to.
- [ ] `p = a + 3;` :: A pointer can be moved at any time.
- [ ] `p[2] = 7;` :: That changes `a[2]`. It is allowed.
why: A pointer can lead somewhere else. An array is always in its place.
```

## Array parameters are pointers [Core]

There is one place where the two really *are* the same thing: in the list of parameters. These three lines mean exactly the same to the compiler:

```c
int total(const int list[], size_t count);
int total(const int list[10], size_t count);
int total(const int *list, size_t count);
```

A parameter can never be an array in C. If you write one, the compiler silently turns it into a pointer. That is why `sizeof list` gives 8 in the function, and why the 10 in the brackets changes nothing: you may hand over an array with 3 elements, and no one checks it.

Which form should you choose? Many programmers write `[]` if a whole array is expected, and `*` if the address leads to only *one* variable:

- `void sort(int list[], size_t count)`: a list
- `bool read_value(int *result)`: one result

This book does it in the same way. But if you read `int *data, size_t length` in other people's code, you know: that is an array, too.

And because it is a pointer, you can also hand over something other than a whole array:

```c file=parts.c
#include <stdio.h>

int total(const int list[], size_t count)
{
    int sum = 0;

    for (size_t i = 0; i < count; i++) {
        sum += list[i];
    }
    return sum;
}

int main(void)
{
    int a[6] = {1, 2, 3, 4, 5, 6};
    int single = 9;

    printf("%d\n", total(a, 6));
    printf("%d\n", total(a + 2, 3));
    printf("%d\n", total(&single, 1));
    return 0;
}
```

```output for=parts.c
21
12
9
```

A single variable is, for such a function, an array with one element.

## Two forms of a text [Core]

The difference is most visible with strings. You have already seen both forms [in Part 5](05-05-strings.md). Now you know what lies behind them:

```c file=texts.c
#include <stdio.h>

int main(void)
{
    char box[] = "north";
    const char *sign = "north";

    printf("%zu %zu\n", sizeof box, sizeof sign);

    box[0] = 'N';
    sign = "south";
    printf("%s %s\n", box, sign);
    return 0;
}
```

```output for=texts.c
6 8
North south
```

| | `char box[] = "north";` | `const char *sign = "north";` |
|---|---|---|
| where are the letters? | in the array itself, on the stack | in the read-only part of the program |
| can you change letters? | yes | no |
| can it get another text? | only by copying letter by letter | yes, with `=`. The `const` protects the letters, and not the variable `sign` |
| may a function hand back its address? | no: a local array ends with the function | yes: the text lives for the whole program |

The last line is important in practice:

```c file=size-name.c
#include <stdio.h>

const char *size_name(int litres)
{
    if (litres < 10) {
        return "small";
    }
    return litres < 100 ? "medium" : "large";
}

int main(void)
{
    printf("%s %s %s\n", size_name(5), size_name(50), size_name(500));
    return 0;
}
```

```output for=size-name.c
small medium large
```

Nothing is copied here, and nothing is dangling. The function only hands out one of three addresses.

::: in-firmware Where does the table lie?
A chip has a large memory for the program and a small one for variables. A table such as `const uint16_t sine[256] = {...};` is an array of constants, so it can stay in the large one.

Now suppose that somebody also writes `const uint16_t *p = sine;`, and uses `p[i]` everywhere. `p` is an additional variable. It needs 4 bytes in the small memory, and with each access, the address has to be read first. In a function that runs 20,000 times a second, one notices that. So use the array directly where you can see it.
:::

## Mistakes everyone makes [Core]

::: mistake A pointer without memory
```c file=no-memory.c broken exit=any
#include <stdio.h>

int main(void)
{
    char *name;

    name[0] = 'A';
    name[1] = '\0';
    printf("%s\n", name);
    return 0;
}
```

```output for=no-memory.c tool=compiler
no-memory.c: In function ‘main’:
no-memory.c:7:13: warning: ‘name’ is used uninitialized [-Wuninitialized]
    7 |     name[0] = 'A';
      |     ~~~~~~~~^~~~~
no-memory.c:5:11: note: ‘name’ was declared here
    5 |     char *name;
      |           ^~~~
```

**What you see:** a warning, and probably a crash.

**Why:** `char *name` creates room for an *address*, and not for letters. This address is random.

**Fixed:** `char name[20];`

**How to avoid it:** ask with every pointer: where is the memory to which it points? Who has created it? If you cannot answer, it is missing.
:::

::: mistake sizeof of a pointer to clear an array
```c file=clear.c broken
#include <stdio.h>

void clear(int *list)
{
    for (size_t i = 0; i < sizeof list / sizeof *list; i++) {
        list[i] = 0;
    }
}

int main(void)
{
    int a[5] = {1, 2, 3, 4, 5};

    clear(a);
    printf("%d %d %d %d %d\n", a[0], a[1], a[2], a[3], a[4]);
    return 0;
}
```

```output for=clear.c tool=compiler
clear.c: In function ‘clear’:
clear.c:5:40: warning: division ‘sizeof (int *) / sizeof (int)’ does not compute the number of array elements [-Wsizeof-pointer-div]
    5 |     for (size_t i = 0; i < sizeof list / sizeof *list; i++) {
      |                                        ^
clear.c:3:17: note: first ‘sizeof’ operand was declared here
    3 | void clear(int *list)
      |            ~~~~~^~~~
```

```output for=clear.c
0 0 3 4 5
```

**What you see:** only the first two elements are 0. GCC recognises the typical form with the division and warns. If you had written only `sizeof list`, there would be no warning, and the loop would write 8 elements into an array of 5.

**Why:** 8 bytes for the address, divided by 4 bytes for an `int`, makes 2, no matter how long the array is.

**Fixed:** hand over the length.

**How to avoid it:** use `sizeof x / sizeof x[0]` only where `x` was *created* as an array, so in the block with its declaration. Never use it for a parameter, even if it is written with brackets.
:::

Some shorter ones:

- **`extern int *a;` for an array.** This is the crash from the beginning. Write `extern int a[];`. Better still, put the declaration into a header file that both files read. Then the compiler notices contradictions. (That is a topic of [Part 9](09-09-sharing-names-between-files.md).)
- **`char *text = "abc"; text[0] = 'X';`.** A text in quotes must not be changed. Here, the program would crash when it runs. Write `const char *text`, and GCC reports the mistake already when compiling.
- **`a++` for an array.** This is an error, because an array cannot move. Make a pointer first, `int *p = a;`, and then write `p++`.
- **"Arrays are pointers."** The sentence is in many books and forums. Now you can disprove it with one line: `sizeof`.

::: wondering
**Why did C do it like this?** In the language B, the predecessor of C, an array really was a pointer: there was an additional variable with the address. Later, C was to describe data in memory exactly as they lie there, byte by byte, and such a hidden variable did not fit into that. So Dennis Ritchie had the idea: the address is not stored any more, but is formed whenever the name is used. In this way, the programs that people had already written still worked without a change.

**What is the difference between `a` and `&a`?** The number is the same, and the type is not. `a + 1` goes one element further, and `&a + 1` jumps over the whole array.

**Can I force that a function gets an array of exactly 10 elements?** Yes, with a pointer to a whole array: `void f(int (*a)[10])`. It comes in [Reading declarations](06-07-reading-declarations.md).
:::

::: tip Ask sizeof
If you are not sure whether something is an array or a pointer at a certain place, print `sizeof`. If you get 8, it is a pointer (or an array of exactly 8 bytes). If you get the size of the whole, it is the array itself.
:::

::: bug-story Even in the heart of Linux
In September 2015, somebody found a mistake in the part of the Linux kernel (the heart of the operating system) for wireless networks. A loop went through an array, and it used `sizeof` to know how far to go. The array was a parameter, and there was a size in its brackets. So the author believed that `sizeof` gives the size of the array. But a parameter is a pointer. So `sizeof` gave the size of an address, always the same number, and the loop went through the wrong number of elements. GCC did not say anything about it at that time. Only a newer version had learned to warn about this mistake, and so it came out.

Linus Torvalds, who started Linux, answered with a very long and very angry message. His point: array parameters do not exist in C. Whoever writes one deceives the reader. The parameter should have been declared as what it is, a pointer.

You need not share this opinion. But if even kernel developers fall into this trap, you may forgive yourself for it.
:::

## static in the brackets [Deeper]

Since C99, you can make a promise in the parameter:

```c file=static-param.c
#include <stdio.h>

int first_three(const int list[static 3])
{
    return list[0] + list[1] + list[2];
}

int main(void)
{
    const int a[4] = {1, 2, 3, 4};

    printf("%d\n", first_three(a));
    return 0;
}
```

```output for=static-param.c
6
```

`static 3` means here: "the caller hands over an array with *at least* 3 elements". It has nothing to do with the other meanings of `static`. If the promise is broken, the behaviour is undefined. The compiler may use it for optimising, and it can warn if it sees a wrong call. GCC warns, for example, if you hand over `NULL`.

This also makes `static 1` interesting: it is a short way to say "never `NULL`". The related language C++ does not know this notation. So you hardly find it in files that are used by both languages.

## More about the types [Expert]

- `a` in an expression has the type `int *`. `&a` has the type `int (*)[5]`, "pointer to an array of 5 `int`". If you follow it with a star, you get the whole array again. So `sizeof *&a` is 20.
- A *string literal*, a text in quotes, is an array as well: `sizeof "north"` is 6. It decays like every other one, except after `sizeof`, after `&`, and when you initialise an array with it.
- For a grid `int g[3][4]`, only the first dimension, the 3, disappears. It becomes `int (*)[4]`, the address of a row with 4 `int`s. It does *not* become `int **`, a pointer to a pointer. (That is a topic of [a later chapter](06-06-pointers-to-pointers.md).) In a grid, there are only numbers and no pointers.
- In parameters, a `const` may stand in the brackets: `int f(int a[const])` is the same as `int f(int *const a)`. The next chapter explains this form.
- Functions behave similarly: the name of a function turns into its address, except behind `sizeof` and `&`. You will use that in [Function pointers](06-08-function-pointers.md).
- Two files that declare the same name with different types violate a rule of the standard, and the behaviour is undefined. No message is required. GCC can find such cases with `-flto`, which looks at all files together.

## Exercises [Core]

Save your answers in `my-work/06-04/`, and check them from there with
`python3 ../../tools/try.py 06-04 1`.

::: exercise 1 Predict, then change
Which numbers does this program print? (An `int` has 4 bytes, and a pointer 8.)

```c file=ex1-start.c
#include <stdio.h>

int main(void)
{
    char a[] = "tree";
    const char *b = "tree";
    int c[3] = {0};
    int *d = c;

    printf("%zu %zu\n", sizeof a, sizeof b);
    printf("%zu %zu\n", sizeof c, sizeof d);
    printf("%zu %zu\n", sizeof c[0], sizeof *b);
    printf("%d\n", d == c);
    return 0;
}
```

```output for=ex1-start.c predict
5 8
12 8
4 1
1
```

Save it as `ex1.c`, and change only the declarations of `a` and `c`, so that the first two lines are `8 8` and `8 8`, although both stay arrays.

::: hint
How many letters fit into an array of 8 `char`s? You may also write the size into the brackets.
:::

::: hint
How many `int`s make 8 bytes?
:::

::: solution
```c file=ex1.c
#include <stdio.h>

int main(void)
{
    char a[8] = "tree";
    const char *b = "tree";
    int c[2] = {0};
    int *d = c;

    printf("%zu %zu\n", sizeof a, sizeof b);
    printf("%zu %zu\n", sizeof c, sizeof d);
    printf("%zu %zu\n", sizeof c[0], sizeof *b);
    printf("%d\n", d == c);
    return 0;
}
```

```output for=ex1.c
8 8
8 8
4 1
1
```

So "8" alone does not prove that something is a pointer.
:::
:::

::: exercise 2 Complete the two halves
`print_list` prints a list. Use it to print the first half of the array, then the second half, and then only the last element, each on a line of its own. No new array may be created. Save the program as `ex2.c`.

```c file=ex2-starter.c starter
#include <stdio.h>

void print_list(const int list[], size_t count)
{
    for (size_t i = 0; i < count; i++) {
        printf("%d ", list[i]);
    }
    printf("\n");
}

int main(void)
{
    int a[] = {2, 3, 5, 7, 11, 13, 17, 19};
    size_t count = sizeof a / sizeof a[0];

    print_list(a, count);
    return 0;
}
```

::: hint
The function gets an address and a number. Which address does the second half begin at?
:::

::: hint
`a + count / 2`. And the last element has the address `a + count - 1`, or `&a[count - 1]`.
:::

::: solution
```c file=ex2.c
#include <stdio.h>

void print_list(const int list[], size_t count)
{
    for (size_t i = 0; i < count; i++) {
        printf("%d ", list[i]);
    }
    printf("\n");
}

int main(void)
{
    int a[] = {2, 3, 5, 7, 11, 13, 17, 19};
    size_t count = sizeof a / sizeof a[0];

    print_list(a, count / 2);
    print_list(a + count / 2, count - count / 2);
    print_list(a + count - 1, 1);
    return 0;
}
```

```output for=ex2.c
2 3 5 7
11 13 17 19
19
```

`count - count / 2` for the second half is right even if the number is odd.
:::
:::

::: exercise 3 Repair the greeting
This program should print `Good morning, Ada!` and then `Good evening, Ada!`. It has three mistakes. Save it as `ex3.c`.

```c file=ex3-starter.c starter
#include <stdio.h>

void make_name(char *name)
{
    name = "Ada";
}

int main(void)
{
    char name[10] = "";
    char greeting[] = "Good morning";

    make_name(name);
    printf("%s, %s!\n", greeting, name);
    greeting = "Good evening";
    printf("%s, %c!\n", greeting, name);
    return 0;
}
```

::: hint
`name = "Ada";` in the function changes only the copy of the address. What does it have to do if the letters should arrive in the array of `main`?
:::

::: hint
`greeting` gets *another* fixed text later. Which of the two forms allows that with `=`? The third mistake is in a format, and GCC reports it.
:::

::: solution
```c file=ex3.c
#include <stdio.h>

void make_name(char *name)
{
    name[0] = 'A';
    name[1] = 'd';
    name[2] = 'a';
    name[3] = '\0';
}

int main(void)
{
    char name[10] = "";
    const char *greeting = "Good morning";

    make_name(name);
    printf("%s, %s!\n", greeting, name);
    greeting = "Good evening";
    printf("%s, %s!\n", greeting, name);
    return 0;
}
```

```output for=ex3.c
Good morning, Ada!
Good evening, Ada!
```

You could also let the function hand back `const char *`, with `return "Ada";`. Then no array is needed at all.
:::
:::

::: exercise 4 From an empty file
Write a function `const char *weekday(int number)` that hands back the name of the day for 1 to 7, beginning with `Monday`, and `NULL` for every other number. `main` reads a number and prints the name. For all other input, it prints `No such day.` and returns 1.

```
Day: 3
Wednesday
```

Save it as `ex4.c`. Explain to yourself for each version why the text still exists after the function has ended.

::: hint
With a `switch` and seven `return`s, it is simple. Another way is a grid `static const char names[7][10]`.
:::

::: hint
Without `static`, the grid would end together with the function, and the address would be dangling. With `return "Monday";`, this problem does not exist.
:::

::: solution
```c file=ex4.c input="3\n"
#include <stdio.h>

const char *weekday(int number)
{
    static const char names[7][10] = {
        "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday", "Sunday"
    };

    if (number < 1 || number > 7) {
        return NULL;
    }
    return names[number - 1];
}

int main(void)
{
    int number = 0;

    printf("Day: ");
    if (scanf("%d", &number) != 1 || weekday(number) == NULL) {
        printf("No such day.\n");
        return 1;
    }
    printf("%s\n", weekday(number));
    return 0;
}
```

```output for=ex4.c
Day: 3
Wednesday
```

```output for=ex4.c input="8\n" exit=1
Day: 8
No such day.
```
:::
:::

::: challenge 5 Cutting a line into pieces
A line such as `"red;green;;blue"` consists of fields, separated by `;`. Write a function that prints each field between brackets, without copying a single character:

```
[red]
[green]
[]
[blue]
```

The line is a `const char *`, so you must not put any end marks into it. Then use the function for `""` as well: this is one empty field, so `[]`.

`printf` helps you with a format that you have not seen yet: `%.*s` prints at most a given number of characters of a text. It needs two arguments, first the number as an `int`, and then the address: `printf("%.*s", 3, "redhead")` prints `red`.

::: hint
Two pointers are enough: `start` stands at the first letter of the field, and `p` walks to the next `;` or to the end mark. How many letters lie between them?
:::

::: hint
After each field: if `*p` is the end mark, you are finished. Otherwise, the next field begins at `p + 1`. A loop with the test in the middle or at the end is suitable here.
:::

::: solution
```c file=ex5.c
#include <stdio.h>

void print_fields(const char *line, char separator)
{
    const char *start = line;
    const char *p = line;

    while (*p != '\0') {
        if (*p == separator) {
            printf("[%.*s]\n", (int)(p - start), start);
            start = p + 1;
        }
        p++;
    }
    printf("[%.*s]\n", (int)(p - start), start);    /* the last field */
}

int main(void)
{
    print_fields("red;green;;blue", ';');
    print_fields("", ';');
    return 0;
}
```

```output for=ex5.c
[red]
[green]
[]
[blue]
[]
```

An address and a length describe a piece of a text without copying it. Modern languages call this a *slice* or a *string view*.
:::
:::

## Quiz [Core]

```quiz
Q: What is the most important difference between `int a[5]` and `int *p`?
- [ ] `p` is faster :: Mostly, there is no difference, and if there is one, `a` has the advantage.
- [x] `a` contains the numbers, and `p` contains only an address :: Yes. That is why `sizeof` gives different results.
- [ ] `a` can only be used with brackets, and `p` only with a star :: Both forms work for both.
why: One is the houses, and the other one is a visiting card.

Q: `void f(int list[100])` contains `sizeof list`. What does it give on a 64-bit PC?
- [ ] 400 :: This would be so for a real array. A parameter is never one.
- [x] 8 :: Yes, the size of a pointer.
- [ ] 100 :: `sizeof` never counts elements.
why: The compiler turns every array parameter into a pointer.

Q: Which form do you choose for a text that a function should hand back, chosen from three fixed ones?
- [ ] `char text[20]` in the function, and `return text;` :: The array ends with the function, and the address is dangling.
- [x] `return "small";` with the type `const char *` :: Yes. Texts in quotes live for the whole program.
- [ ] A global `char` array :: It works, but it is not needed, and everybody could change it.
why: Handing back an address is only allowed if the target continues to exist.

Q: Why is `a = b;` an error for two arrays?
- [ ] Because they could have different sizes :: It is an error even if they are equally large.
- [x] The name of an array is not a variable for an address that could be changed :: Yes. And C does not copy arrays by itself.
- [ ] Because `b` has no value :: The content plays no role.
why: Copy the elements one by one, or use a function for it.
```

## Summary [Core]

::: summary
- An array contains its elements. A pointer contains an address.
- In nearly all expressions, the name of an array turns into the address of its first element. The exceptions are `sizeof`, `&`, and a text in quotes that fills a new array.
- As a parameter, an array is always a pointer. The size in the brackets has no effect.
- `char s[]` for a text that you change, and `const char *s` for a text that is only read.
- A pointer has no memory for elements. Always ask who has created the target.

| To do this | Write this |
|---|---|
| hand over a part | `f(a + 2, 3)` |
| hand over a single variable as a list | `f(&x, 1)` |
| announce an array of another file | `extern int a[];` |
| at least 3 elements | `int f(const int a[static 3])` |
| print the first n characters | `printf("%.*s", n, text)` |
:::

The word `const` has appeared again and again in this chapter, sometimes in front of the star and sometimes behind it. That is not a matter of taste. In the next chapter, you find out what it protects in which place.
