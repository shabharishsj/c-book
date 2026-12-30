# Addresses and pointers

This program changes the variable `apples`. But look closely: after its declaration, there is no `apples = ...` anywhere:

```c file=other-way.c
#include <stdio.h>

int main(void)
{
    int apples = 3;
    int *place = &apples;

    *place = 10;
    *place = *place + 1;

    printf("%d\n", apples);
    return 0;
}
```

```output for=other-way.c
11
```

`place` is a **pointer**. It is the thing that C is famous for, and that people are afraid of. The fear is unnecessary. A pointer is a normal variable. Only its content is unusual: it contains no apples, no temperature and no letter, but a *place in memory*.

You have been using places for a long time. The `&` in `scanf`, the arrays that reach a function as an address, the `const char *` for texts: all of these were addresses at work. A pointer is a variable that can store one. Now you get to know both properly.

::: goals
- Say what an address is, and get one with `&`
- Follow a pointer with `*`, to read and to write
- Draw what a program with pointers does
- Recognise the pointers that lead nowhere, and protect yourself from them
:::

## Every variable has an address [Core]

Memory is a very long row of bytes, and they are numbered. The number of a byte is its **address**. A variable occupies one or more bytes, and the address of the variable is the number of the first one:

```layers alt="Eight bytes with the addresses 1000 to 1007. The int a occupies 1000 to 1003, so its address is 1000. The char c occupies 1004. The rest is free."
Address | 1000 | 1001 | 1002 | 1003 | 1004 | 1005 | 1006 | 1007
Belongs to | `a` | `a` | `a` | `a` | `c` | - | - | -
```

Here, `a` is an `int` with four bytes. Its address is 1000. `c` is a `char` with one byte, and its address is 1004. (Real addresses are much longer. The book uses short ones where only the idea matters.)

You get it with `&`, read as "address of":

```c file=addresses.c varying-output
#include <stdio.h>

int main(void)
{
    int a = 1;
    int b = 2;
    char c = 'x';

    printf("a: %p\n", (void *)&a);
    printf("b: %p\n", (void *)&b);
    printf("c: %p\n", (void *)&c);
    return 0;
}
```

```output for=addresses.c
a: 0x7fffa48c40e0
b: 0x7fffa48c40e4
c: 0x7fffa48c40df
```

`%p` prints an address, usually in [hex](01-06-binary-and-hex.md). It expects an address of a certain kind, and `(void *)` in front turns yours into this kind. You will understand it soon. For now, simply copy it.

Start the program again, and you will get other numbers. At each start, the operating system chooses other addresses for the program, to make it harder for attackers. Also, the compiler decides in which order the variables lie. (Here, `c` came first, although it was declared last.) So the number itself is of no interest. You never have to write one down. What matters is only *what lies there*.

## A pointer stores an address [Core]

A variable for an address needs a type. The type says *what* lies at this address. For an `int`, it is called `int *`, "pointer to int":

```c
int *p;         /* p: address of an int */
double *q;      /* q: address of a double */
char *r;        /* r: address of a char */
```

`int *p` is read from right to left: "p is a pointer to an int". Then you give it a value, and use it:

| Written | Read | Is |
|---|---|---|
| `p` | "p" | the address that is stored in `p` |
| `&a` | "address of a" | where `a` lies |
| `*p` | "what p points to" | the variable that lies at this address |

With `*p`, you follow the address. This is called **dereferencing** the pointer. And `*p` is not a copy. It *is* the variable. So it can also stand to the left of a `=`:

```c file=follow.c
#include <stdio.h>

int main(void)
{
    int a = 5;
    int b = 7;
    int *p = &a;

    printf("%d\n", *p);
    *p = 6;
    p = &b;
    *p = 8;
    printf("%d %d\n", a, b);
    return 0;
}
```

```output for=follow.c
5
6 8
```

Go through it with the picture. There are two different kinds of assignment here, and everything depends on keeping them apart:

- `*p = 6;` changes the variable **that p points to**.
- `p = &b;` changes **p itself**. From now on, it points somewhere else. `a` and `b` notice nothing.

```memory-diagram for=follow.c title="follow.c, step by step"
# p points to a | 9
[main]
a | 0x7fffffffe528 | 5
b | 0x7fffffffe52c | 7
p | 0x7fffffffe530 | 0x7fffffffe528 -> a
# After *p = 6: a has changed | 11
[main]
a | 0x7fffffffe528 | 6
b | 0x7fffffffe52c | 7
p | 0x7fffffffe530 | 0x7fffffffe528 -> a
# After p = &b: p points to b | 12
[main]
a | 0x7fffffffe528 | 6
b | 0x7fffffffe52c | 7
p | 0x7fffffffe530 | 0x7fffffffe52c -> b
# After *p = 8: b has changed | 13
[main]
a | 0x7fffffffe528 | 6
b | 0x7fffffffe52c | 8
p | 0x7fffffffe530 | 0x7fffffffe52c -> b
```

::: mental-model The slip of paper with a locker number
A variable is a [locker](02-01-variables-and-int.md) with something in it. A pointer is a slip of paper with the *number of a locker*. With the slip, you can go there, open the door, look inside and put in something else. `p = &b` means: cross out the number and write down another one. `*p = 8` means: go to the locker whose number is on the slip, and put an 8 in it.

Several people can have slips with the same number. If one of them changes the content, all the others find the new one.

**Where this breaks down:** the slip of paper itself also has to be kept somewhere. A pointer lies in memory, too, in a locker of its own, and so it has an address of its own. (There are pointers to pointers. They come [later in this part](06-06-pointers-to-pointers.md).)
:::

```quiz
Q: After `int n = 7; int *p = &n;`, what is `*p`?
- [ ] The address of `n` :: That is `p` itself, without the star.
- [x] The value 7 :: Yes. `*p` means "the variable that `p` points to", and that is `n`.
- [ ] The address of `p` :: That would be `&p`.
why: `&` gives you an address. `*` goes from an address to the variable stored there.
```

### The two meanings of the star

One thing causes nearly all the confusion at the beginning: the `*` has two different tasks.

- In a **declaration**, `int *p = &a;` says "p is a pointer". The value `&a` is stored in `p`, and not in `*p`!
- In an **expression**, `*p = 6;` says "go there".

So `int *p = &a;` is short for `int *p;` and then `p = &a;`. (And the `*` for multiplication is a third task, but it stands between two values.)

## What is it good for? [Core]

So far, `*p = 6` is only a more complicated form of `a = 6`. Pointers become useful where you cannot use the name, or do not know it:

- A **function** should change a variable of its caller. It cannot use the name of this variable, but it can use the address. This is the topic of [the next chapter](06-02-the-swap-example.md).
- A function should work with **large data**, and they should not be copied. That is what happens with every array: only the address is handed over.
- You do not know in advance *which* variable is meant:

```c file=which.c
#include <stdio.h>

int main(void)
{
    int left = 40;
    int right = 65;
    int *winner = left > right ? &left : &right;

    printf("The winner has %d points", *winner);
    *winner += 10;
    printf(" and gets 10 more.\n");
    printf("%d %d\n", left, right);
    return 0;
}
```

```output for=which.c
The winner has 65 points and gets 10 more.
40 75
```

- **Memory that has no name at all**, because you ask for it only while the program is running. This is [Part 7](07-02-dynamic-memory.md).

## Pointers to nowhere [Core]

A pointer can be wrong in three ways. In all three, `*p` is undefined behaviour.

**1. The pointer has no value yet.** Like every local variable, it then contains something random. If you follow it, the program goes to this random place. This is called a **wild pointer**:

```c file=wild.c broken exit=any
#include <stdio.h>

int main(void)
{
    int *p;

    *p = 5;
    printf("still here\n");
    return 0;
}
```

```output for=wild.c tool=compiler
wild.c: In function ‘main’:
wild.c:7:8: warning: ‘p’ is used uninitialized [-Wuninitialized]
    7 |     *p = 5;
      |     ~~~^~~
wild.c:5:10: note: ‘p’ was declared here
    5 |     int *p;
      |          ^
```

Perhaps it crashes. Perhaps it changes a variable of yours, somewhere. With `-Wall`, GCC finds the simple cases.

**2. The pointer deliberately points to nothing.** For this, there is the value `NULL`. It means "no address". (On all usual computers, it is stored as the address 0.) It is defined in `stdio.h`, `stddef.h` and other headers. Nothing of yours ever lies there. So you can ask before you use it:

```c file=null.c
#include <stdio.h>

int main(void)
{
    int score = 12;
    int *best = NULL;

    printf("%s\n", best == NULL ? "nobody yet" : "somebody");

    best = &score;
    if (best != NULL) {
        printf("%d\n", *best);
    }
    return 0;
}
```

```output for=null.c
nobody yet
12
```

If you follow `NULL` nevertheless, the behaviour is undefined, but on a PC, it practically always crashes at once with a "Segmentation fault". That is good for you: a crash at the right place is easy to find. So give a pointer that has no target yet the value `NULL`, and never leave it wild.

**3. The target no longer exists.** The pointer was right, but the variable has ended in the meantime. This is a **dangling pointer**:

```c file=dangling.c broken exit=any
#include <stdio.h>

int main(void)
{
    int *p = NULL;

    {
        int inside = 42;
        p = &inside;
    }
    printf("%d\n", *p);
    return 0;
}
```

```output for=dangling.c tool=compiler
dangling.c: In function ‘main’:
dangling.c:11:5: warning: using dangling pointer ‘p’ to ‘inside’ [-Wdangling-pointer=]
   11 |     printf("%d\n", *p);
      |     ^~~~~~~~~~~~~~~~~~
dangling.c:8:13: note: ‘inside’ declared here
    8 |         int inside = 42;
      |             ^~~~~~
```

```output for=dangling.c tool=sanitizer match="stack-use-after-scope" lines=2-3
[...]
==133681==ERROR: AddressSanitizer: stack-use-after-scope on address 0x720feecf0020 at pc 0x62a4d622b3b3 bp 0x7ffdaf5245d0 sp 0x7ffdaf5245c0
READ of size 4 at 0x720feecf0020 thread T0
[...]
```

(The first output is GCC's warning, and the second one the beginning of the report of AddressSanitizer. `stack-use-after-scope` means: a local variable was used after its block had ended.)

`inside` lives only until the closing brace. After it, `p` contains the number of a locker that already belongs to somebody else. GCC sees it in this small example. In larger programs, it often does not. Without the warning and the sanitizer, you would probably see 42, and believe that everything is fine.

```flow alt="Before you follow a pointer, ask three questions. Has it got a value? Is it different from NULL? Does its target still exist? Only then follow it."
Has `p` ever got a value? -yes-> Is it different from `NULL`? -yes-> Does the variable it points to still exist? -yes-> `*p` is allowed [good]
Has `p` ever got a value? -no-> Wild pointer: undefined behaviour [bad]
Is it different from `NULL`? -no-> It points to nothing: undefined behaviour, on a PC nearly always a crash [bad]
Does the variable it points to still exist? -no-> Dangling pointer: undefined behaviour [bad]
```

The program can check only the second question by itself. The first and the third are up to you. That is why the most important rule for pointers is: **know what they point to, and how long it lives.**

::: in-firmware Addresses with a fixed meaning
On a PC, addresses are different each time. On a chip, some are printed in the manual, and they always mean the same. For example: "at address 0x40020014 lie the 16 output pins". A *pin* is a small metal leg of the chip, and one can connect something to it, such as a lamp. Each bit at this address belongs to one pin. A program writes a number to this place, and a lamp goes on. It does this with nothing but a pointer:

`*(volatile uint32_t *)0x40020014 = 1U << 5;`

You do not have to understand each part of this line yet. Read it from right to left. `0x40020014` is only a number. The cast in round brackets says: "this number is an address of a `uint32_t`". (The word `volatile` in it is a topic of its own, in Part 13.) And the star at the very front says: "go there". So the line goes to this address and writes a number there in which bit 5 is set. With that, you have seen the heart of all firmware.
:::

## Mistakes everyone makes [Core]

::: mistake Star or no star
```c file=star.c should-fail
#include <stdio.h>

int main(void)
{
    int n = 5;
    int *p;

    *p = &n;
    p = 7;
    printf("%d\n", *p);
    return 0;
}
```

```output for=star.c tool=compiler
star.c: In function ‘main’:
star.c:8:8: error: assignment to ‘int’ from ‘int *’ makes integer from pointer without a cast [-Wint-conversion]
    8 |     *p = &n;
      |        ^
star.c:9:7: error: assignment to ‘int *’ from ‘int’ makes pointer from integer without a cast [-Wint-conversion]
    9 |     p = 7;
      |       ^
```

**What you see:** two errors. "makes integer from pointer" and "makes pointer from integer".

**Why:** in line 8, an address is to be stored in an `int`, because `*p` is an `int`. In line 9, it is the other way round: a number is to become an address.

**Fixed:** `p = &n;` and `*p = 7;`

(GCC speaks of a cast. But a cast is not the solution here. It would only make GCC silent.)

**How to avoid it:** both sides must be of the same kind. On the left and on the right, there is either an address or a value. `p` and `&n` are addresses. `*p` and `n` are values.
:::

::: mistake Two pointers in one line
```c file=two.c should-fail
#include <stdio.h>

int main(void)
{
    int a = 1;
    int *p, q;

    p = &a;
    q = &a;
    printf("%d %d\n", *p, q);
    return 0;
}
```

```output for=two.c tool=compiler
two.c: In function ‘main’:
two.c:9:7: error: assignment to ‘int’ from ‘int *’ makes integer from pointer without a cast [-Wint-conversion]
    9 |     q = &a;
      |       ^
```

**What you see:** an error for `q`, although you wanted two pointers.

**Why:** in a declaration with several names, the star counts only for the *name* directly behind it. So `p` is a pointer, and `q` is a normal `int`.

**Fixed:** two lines, `int *p = &a;` and `int *q = &a;`. The two assignments are then no longer needed, and the `printf` prints `*p` and `*q`.

**How to avoid it:** one declaration per line. For this reason, this book writes the star next to the name.
:::

Some shorter ones:

- **`p == q` and `*p == *q`.** The first one asks: is it the same place? The second one: is there the same value? Two different variables can contain the same value.
- **`*p++` for "increase the value".** The `++` binds more tightly than the star, so it moves the *pointer* and leaves the value alone. (What it means to move a pointer comes in [a later chapter](06-03-pointer-arithmetic.md).) Write `*p += 1`.
- **`printf("%d", p)`.** Prints nonsense. `%d` needs `*p`.
- **The wrong type.** `int *p = &x;` with a `double x` would read the bytes wrongly. GCC reports it.

::: wondering
**How large is a pointer?** On a 64-bit PC, 8 bytes, no matter what it points to. On a small 32-bit chip, 4 bytes.

**Why does a pointer need a type, if all addresses look alike?** So that `*p` knows how many bytes to read and what they mean. With an `int *`, `*p` reads four bytes and takes them for a whole number. With a `double *`, it reads eight bytes from the same place and takes them for a number with a point. The address itself does not say which of the two is right.

**Can I simply write a number as an address?** With a cast, yes. On a PC, this is practically always wrong. On a chip, it is daily work.
:::

::: tip Draw arrows
Nobody can work out pointers in their head, at least not at the beginning. Take a sheet of paper. Each variable is a box with a name. Each pointer is a box from which an arrow goes to another box. `p = ...` moves an arrow. `*p = ...` changes the box at its tip. If you do this for ten programs, you will not need it for the eleventh.
:::

::: fun-fact The billion-dollar mistake
In 1965, the British computer scientist Tony Hoare was designing a language with *references*. A reference is like a pointer that you cannot calculate with: it only leads to something. His plan was: each reference always leads to something that exists. Then nobody would ever have to check it, and following one could never go wrong.

But then he added a special value for "nothing", simply because it was so easy to do. With that, the promise was gone. From now on, each reference could be "nothing", and each program had to ask before it followed one. People forget to ask, and then the program crashes.

In 2009, he apologised for it in a talk. He called this value his "billion-dollar mistake", because of all the crashes and security holes that have come from it. Many newer languages can do without it, or they force you to check. In C, it is up to you.
:::

## A look at the machine [Deeper]

How does the processor deal with `*p`? It has instructions for exactly that: "load the value from the address that is in register 5". Other languages hide this. C shows it, and that is why it can be so close to the hardware.

The addresses that you see on a PC are not those of the memory chips. Each running program gets addresses of its own, and the processor translates them on the way. So two programs can use the same address and still not disturb each other. This is called virtual memory, and you will find out more in [Part 7](07-08-virtual-memory-and-cache.md).

It also explains the crash with `NULL`. The area around the address 0 is never assigned to anything. If a program touches it, the translation fails, and the operating system sends the signal SIGSEGV.

## The exact rules [Expert]

- `NULL` is a name made with [`#define`](04-11-values-and-constants.md). In C17, the library may define it as `0` or as `((void *)0)`, and both work. A whole-number constant 0 in a place where a pointer is needed becomes the "null pointer". Its bits do not have to be zeros, though practically everywhere they are. C23 also has the keyword `nullptr`.
- `if (p)` and `if (!p)` are allowed and common. They mean `p != NULL` and `p == NULL`.
- If the target of a pointer ends, the *value of the pointer* is no longer valid by the standard. Strictly speaking, you must not even compare it any more, for example with `NULL`. So set it to `NULL` yourself.
- `&*p` means the same as `p`. (You meet it mostly as `&p[0]`.) The standard says that nothing is read there, so it is allowed even if `p` is `NULL`.
- You cannot take the address of a constant such as `5`, or of a result such as `a + b`. For `&`, you need a place in memory. (Functions have an address, too. More about it in [Function pointers](06-08-function-pointers.md).)
- Pointers to different types may have different sizes and forms. On common computers, all of them are equal. A `void *` can hold any address of a variable, and gives it back unchanged.
- An address must fit its type: an `int` often has to lie at an address that can be divided by 4. This is called alignment, and has [a chapter of its own](07-07-alignment.md).

## Exercises [Core]

Save your answers in `my-work/06-01/`, and check them from there with
`python3 ../../tools/try.py 06-01 1`.

::: exercise 1 Predict, then change
What does this program print? Draw boxes and arrows.

```c file=ex1-start.c
#include <stdio.h>

int main(void)
{
    int a = 1;
    int b = 2;
    int *p = &a;
    int *q = &b;

    *p = *q + 10;
    q = p;
    *q = *q + 1;
    printf("%d %d\n", a, b);
    printf("%d\n", p == q);
    return 0;
}
```

```output for=ex1-start.c predict
13 2
1
```

Save it as `ex1.c`, and change only the line `q = p;`, so that it prints `12 13` and `0`.

::: hint
Which arrow does `q = p;` move? And what would `*q = *p;` do instead?
:::

::: hint
At the end, `b` must be one larger than `a`, and the two pointers must still point to different variables.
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

    *p = *q + 10;
    *q = *p;
    *q = *q + 1;
    printf("%d %d\n", a, b);
    printf("%d\n", p == q);
    return 0;
}
```

```output for=ex1.c
12 13
0
```
:::
:::

::: exercise 2 Complete the search for the smaller one
The program should store the address of the variable with the *smallest* value in `smallest`, and then set exactly this variable to 0. It should print `8 0 5`. Save it as `ex2.c`, and add the missing lines. In your own lines, do not change `a`, `b` or `c` by name. Use them only in comparisons with `*smallest`, or with a `&` in front. The last change must go through the pointer.

```c file=ex2-starter.c starter
#include <stdio.h>

int main(void)
{
    int a = 8;
    int b = 3;
    int c = 5;
    int *smallest = &a;

    /* your lines */

    printf("%d %d %d\n", a, b, c);
    return 0;
}
```

::: hint
It is the pattern "find the largest", only that you remember a place and not a value.
:::

::: hint
`if (b < *smallest) { smallest = &b; }`, and the same for `c`. How do you set the variable to which it points to 0?
:::

::: solution
```c file=ex2.c
#include <stdio.h>

int main(void)
{
    int a = 8;
    int b = 3;
    int c = 5;
    int *smallest = &a;

    if (b < *smallest) {
        smallest = &b;
    }
    if (c < *smallest) {
        smallest = &c;
    }
    *smallest = 0;

    printf("%d %d %d\n", a, b, c);
    return 0;
}
```

```output for=ex2.c
8 0 5
```
:::
:::

::: exercise 3 Repair the bank account
This program should pay 50 into the account that is chosen: 1 stands for the savings, and 2 for the salary. It should print `150 200`. There are three mistakes. Save it as `ex3.c`.

```c file=ex3-starter.c starter
#include <stdio.h>

int main(void)
{
    int savings = 100;
    int salary = 200;
    int *account;
    int choice = 1;

    if (choice = 2) {
        account = &salary;
    } else {
        *account = &savings;
    }
    account += 50;
    printf("%d %d\n", savings, salary);
    return 0;
}
```

::: hint
One mistake has nothing to do with pointers. GCC warns about it. You know it from Part 2.
:::

::: hint
For the other two, ask in each line: do I want to change the arrow, or the box at its tip?
:::

::: solution
```c file=ex3.c
#include <stdio.h>

int main(void)
{
    int savings = 100;
    int salary = 200;
    int *account = NULL;
    int choice = 1;

    if (choice == 2) {
        account = &salary;
    } else {
        account = &savings;
    }
    *account += 50;
    printf("%d %d\n", savings, salary);
    return 0;
}
```

```output for=ex3.c
150 200
```
:::
:::

::: exercise 4 From an empty file
Write a program `ex4.c` with two variables `red` and `blue`, both 0, and a pointer `active` that points to `red` at first. The program reads single characters up to the end of the line. A `+` adds 1 to the active variable, a `-` takes 1 away, and an `x` switches to the other one. All other characters are ignored. At the end, it prints both.

```
Input: ++x+-+++x-
red 1, blue 3
```

In the loop, there must be no `if` that asks which colour is active when it adds or subtracts.

::: hint
Only the switching has to compare: if `active` is `&red`, it becomes `&blue`, and otherwise `&red`.
:::

::: hint
Read with `getchar` into an `int`, as in [the chapter on `while`](03-05-repeating-with-while.md), until `'\n'` or `EOF` comes. Adding is `*active += 1`.
:::

::: solution
```c file=ex4.c input="++x+-+++x-\n"
#include <stdio.h>

int main(void)
{
    int red = 0;
    int blue = 0;
    int *active = &red;
    int c = 0;

    printf("Input: ");
    c = getchar();
    while (c != '\n' && c != EOF) {
        if (c == '+') {
            *active += 1;
        } else if (c == '-') {
            *active -= 1;
        } else if (c == 'x') {
            active = active == &red ? &blue : &red;
        }
        c = getchar();
    }
    printf("red %d, blue %d\n", red, blue);
    return 0;
}
```

```output for=ex4.c
Input: ++x+-+++x-
red 1, blue 3
```

```output for=ex4.c input="x x-- ?x+\n"
Input: x x-- ?x+
red -2, blue 1
```
:::
:::

::: challenge 5 The treasure hunt
An array of whole numbers is a treasure map: each number says at which index the hunt goes on. You begin at index 0. The number -1 means: the treasure is here.

Write a function `int count_steps(const int map[], int size)`. It follows the trail and hands back the number of steps to the treasure. It must also survive bad maps: if a number leads out of the array, it hands back -1, and also if the trail goes round in a circle for ever. How can you notice a circle without remembering where you have been?

Test it with `assert` for a map with the treasure at the start, for `{3, 4, -1, 1, 2}` (4 steps), for one that leads outside, and for a circle. Then print `All tests passed.`

::: hint
In a map with 5 places, how many steps can a trail have at most, without coming to one place twice?
:::

::: hint
Count the steps. As soon as you have made as many steps as there are places, you must have been somewhere twice.
:::

::: solution
```c file=ex5.c
#include <assert.h>
#include <stdio.h>

enum { TREASURE = -1, LOST = -1 };

int count_steps(const int map[], int size)
{
    int place = 0;

    for (int steps = 0; steps < size; steps++) {
        if (map[place] == TREASURE) {
            return steps;
        }
        if (map[place] < 0 || map[place] >= size) {
            return LOST;
        }
        place = map[place];
    }
    return LOST;    /* as many steps as places: a circle */
}

int main(void)
{
    const int at_start[] = {-1, 5};
    const int normal[] = {3, 4, -1, 1, 2};
    const int outside[] = {1, 7, -1};
    const int circle[] = {1, 2, 0, -1};
    const int itself[] = {0};

    assert(count_steps(at_start, 2) == 0);
    assert(count_steps(normal, 5) == 4);
    assert(count_steps(outside, 3) == LOST);
    assert(count_steps(circle, 4) == LOST);
    assert(count_steps(itself, 1) == LOST);
    printf("All tests passed.\n");
    return 0;
}
```

```output for=ex5.c
All tests passed.
```

The numbers in the map are something like pointers: each says where to go next. With real pointers in place of the numbers, this becomes a *linked list*, one of the most important structures of all. It comes in Part 14.
:::
:::

## Quiz [Core]

```quiz
Q: `int a = 1; int b = 2; int *p = &a; p = &b; *p = 9;` What do `a` and `b` contain?
- [ ] 9 and 2 :: `p` pointed to `a` only at the beginning.
- [ ] 9 and 9 :: Only one variable is changed.
- [x] 1 and 9 :: Yes. First the arrow was moved to `b`, and then the box at its tip was changed.
why: `p = ...` moves the arrow, and `*p = ...` changes the target.

Q: What is a wild pointer?
- [ ] A pointer with the value `NULL` :: This one is tame: you can check for it.
- [x] A pointer that never got a value :: Yes. It contains something random, and `*p` is undefined.
- [ ] A pointer to a variable of another function :: This can be perfectly right.
why: Always give it a value: an address, or `NULL`.

Q: What is the difference between `p == q` and `*p == *q`?
- [ ] None :: Two variables at different places can have the same value.
- [x] The first one compares places, and the second one values :: Yes.
- [ ] The first one is not allowed :: It is allowed, and often useful.
why: Same place always means same value. The other way round, it does not.

Q: What does `int *p, q;` declare?
- [ ] Two pointers to `int` :: The star belongs only to `p`.
- [x] A pointer `p` and an `int` `q` :: Yes. That is why one declares each on its own line.
- [ ] Two `int`s :: `p` has a star.
why: The star belongs to the name.
```

## Summary [Core]

::: summary
- Each variable lies at an address. `&a` is the address of `a`.
- A pointer is a variable that contains an address. `int *p` points to an `int`.
- `*p` is the variable that `p` points to, for reading and for writing.
- `p = ...` moves the arrow. `*p = ...` changes the target.
- Wild, `NULL` and dangling pointers must not be followed. Give each pointer a value at once.

| To do this | Write this |
|---|---|
| declare and connect | `int *p = &a;` |
| read the target | `x = *p;` |
| change the target | `*p = 5;` |
| no target yet | `int *p = NULL;` |
| check first | `if (p != NULL) { ... *p ... }` |
| print an address | `printf("%p\n", (void *)p);` |
:::

With this, you have the tool. Now for the first real task: a function is to exchange two variables of its caller. That sounds simple. The first attempt fails for nearly everybody.
