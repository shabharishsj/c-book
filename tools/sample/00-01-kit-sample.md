# Kit sample: every block once

This page is not part of the book. It uses every block type, so that a change to the
tools or the design can be tested in one place. Characters to escape: `<`, `>` and `&`.

::: goals
- See every block type once
- Test the check, build and try scripts
:::

## A program and its output [Core]

```c file=hello.c
#include <stdio.h>

int main(void)
{
    /* A comment that
       takes two lines */
    printf("Hello, <C> & \"you\"!\n");
    return 0;
}
```

```output for=hello.c
Hello, <C> & "you"!
```

Notice the text between the quotes. Read more in [the swap chapter](06-02-the-swap-example.md).

A snippet on its own is shown but not tested:

```c
int x = 5;
```

## Typed input and more than one test [Core]

```c file=double.c input="21\n"
#include <stdio.h>

int main(void)
{
    int n = 0;

    printf("Number: ");
    if (scanf("%d", &n) != 1) {
        printf("That is not a number.\n");
        return 1;
    }
    printf("Twice that is %d\n", n * 2);
    return 0;
}
```

```output for=double.c
Number: 21
Twice that is 42
```

```output for=double.c input="cat\n" exit=1
Number: cat
That is not a number.
```

## Predict the output [Core]

```c file=predict.c
#include <stdio.h>

int main(void)
{
    int a = 7;
    int b = 2;

    printf("%d\n", a / b);
    return 0;
}
```

```output for=predict.c predict
3
```

## Memory and steps [Core]

::: mental-model A row of boxes
Memory is a row of numbered boxes. **Where this breaks down:** real boxes hold one byte each.
:::

```c file=swap.c
#include <stdio.h>

static void swap(int *x, int *y)
{
    int temp = *x;
    *x = *y;
    *y = temp;
}

int main(void)
{
    int a = 3;
    int b = 5;

    swap(&a, &b);
    printf("a = %d, b = %d\n", a, b);
    return 0;
}
```

```output for=swap.c
a = 5, b = 3
```

```memory-diagram for=swap.c title="Memory while swap runs"
# Just after the call | 5
[main]
a | 0x7fffffffe5e0 | 3
b | 0x7fffffffe5e4 | 5
[swap]
x | 0x7fffffffe5b8 | 0x7fffffffe5e0 -> a
y | 0x7fffffffe5b0 | 0x7fffffffe5e4 -> b
temp | 0x7fffffffe5cc | ?
# After *x = *y | 7
[main]
a | 0x7fffffffe5e0 | 5
b | 0x7fffffffe5e4 | 5
[swap]
x | 0x7fffffffe5b8 | 0x7fffffffe5e0 -> a
y | 0x7fffffffe5b0 | 0x7fffffffe5e4 -> b
temp | 0x7fffffffe5cc | 3
```

```memory-diagram title="A simplified picture"
# Two variables
a | 1000 | 3
p | 1008 | 1000 -> a
```

```step-through for=swap.c vars="main::a, main::b, *x, *y, temp"
5 | `x` and `y` hold the addresses of `a` and `b`. | main::a = 3 ; main::b = 5 ; *x = 3 ; *y = 5 ; temp = ?
6 | `temp` keeps a copy of the first value. | main::a = 3 ; main::b = 5 ; *x = 3 ; *y = 5 ; temp = 3
7 | The first variable has changed. | main::a = 5 ; main::b = 5 ; *x = 5 ; *y = 5 ; temp = 3
8 | Both have changed. | main::a = 5 ; main::b = 3 ; *x = 5 ; *y = 3 ; temp = 3
```

A loop stops at its condition each time round:

```c file=loop.c
#include <stdio.h>

int main(void)
{
    int n = 2;

    while (n > 0) {
        n--;
    }
    printf("%d\n", n);
    return 0;
}
```

```output for=loop.c
0
```

```step-through for=loop.c vars="n"
7 | The first test. | n = 2
8 |  | n = 2
7 | The second test. | n = 1
8 |  | n = 1
7 | The last test. | n = 0
10 |  | n = 0
```

## Bits [Core]

```bits
prompt: Turn on bit 3 and leave the others alone.
width: 8
value: 0x41
mask: 0x08
goal: 0x49
names: EN IE - - ST - CK GO
```

## Diagrams [Core]

```flow alt="hello.c goes into the compiler, which makes a program that you run"
hello.c -> Compiler -> Program -> x > 3?
x > 3? -yes-> Print "big" -> End
x > 3? -no-> End
```

```flow alt="A value is used only if it is inside of the range"
value -> below the smallest? -yes-> refuse it [bad]
below the smallest? -no-> above the largest? -yes-> refuse it
above the largest? -no-> use it [good]
```

```memory-map key alt="The stack above, free space, the heap below"
stack grows | Stack | local variables | x = 5; p | int x = 5; / int *p;
free | free space
heap grows | Heap | memory that you ask for | | malloc(100)
static | Data | static variables | | static int n = 1;
```

```layers alt="Memory from high to low addresses: stack, heap, global data, code"
Stack | local variables | grows down
Heap | memory from malloc | grows up
Global data | static variables
Code | your instructions
```

```timeline alt="The main loop pauses from 4 to 6 milliseconds while the interrupt runs"
unit: ms
main loop | 0-4 working, 6-10 working
interrupt | 4-6 handler
```

## Mistakes [Core]

::: mistake Reading past the end
```c file=past-end.c broken exit=any
#include <stdio.h>

int main(void)
{
    int marks[3] = {1, 2, 3};
    int i = 3;

    printf("%d\n", marks[i]);
    return 0;
}
```

The compiler may stay quiet. The sanitizer does not:

```output for=past-end.c tool=sanitizer match="index 3 out of bounds" lines=1-1
past-end.c:8:25: runtime error: index 3 out of bounds for type 'int [3]'
```
:::

::: mistake A missing semicolon
```c file=semicolon.c should-fail
int main(void)
{
    return 0
}
```

```output for=semicolon.c tool=compiler
semicolon.c: In function ‘main’:
semicolon.c:3:13: error: expected ‘;’ before ‘}’ token
    3 |     return 0
      |             ^
      |             ;
    4 | }
      | ~
```
:::

```c file=uninit.c broken varying-output hidden
#include <stdio.h>

int main(void)
{
    int marks[3];
    volatile int filled = 2;
    int sum = 0;

    for (int i = 0; i < filled; i++) {
        marks[i] = i;
    }
    for (int i = 0; i <= filled; i++) {
        sum += marks[i];
    }
    printf("%d\n", sum);
    return 0;
}
```

```output for=uninit.c tool=valgrind match="depends on uninitialised value" lines=13-15
[...]
==7025== Conditional jump or move depends on uninitialised value(s)
==7025==    at 0x48D20A9: _itoa_word (_fitoa_word.c:38)
==7025==    by 0x48DD65C: __printf_buffer (vfprintf-process-arg.c:155)
[...]
```

```find-bug for=uninit.c line=13
line 13: Right. This loop goes one step further than the first one, so it reads `marks[2]`, which was never given a value.
line 5: This line is fine. Making an array without values is allowed; reading them too early is not.
```

## Other files and shell sessions [Core]

```c file=util.h
#ifndef UTIL_H
#define UTIL_H

int add(int a, int b);

#endif
```

```c file=util.c part
#include "util.h"

int add(int a, int b)
{
    return a + b;
}
```

```c file=app.c with="util.c" args="4 5" env="MODE=test" std=gnu17
#include <stdio.h>
#include <stdlib.h>
#include "util.h"

int main(int argc, char **argv)
{
    const char *mode = getenv("MODE");

    if (argc != 3) {
        fprintf(stderr, "usage: app A B\n");
        return 2;
    }
    printf("%s: %d\n", mode ? mode : "normal", add(atoi(argv[1]), atoi(argv[2])));
    return 0;
}
```

```output for=app.c
test: 9
```

```output for=app.c args="" exit=2 stream=stderr
usage: app A B
```

```make file=Makefile
app: app.c util.c util.h
	gcc -std=gnu17 -Wall -Wextra -Wpedantic app.c util.c -o app
```

```console
$ make
gcc -std=gnu17 -Wall -Wextra -Wpedantic app.c util.c -o app
$ ./app 1 2
normal: 3
$ ./app; echo "status $?"
usage: app A B
status 2
```

```console continue
$ make
make: 'app' is up to date.
```

```c file=blink.c compiler=arm-none-eabi-gcc
#include <stdint.h>

void set_bit(volatile uint32_t *reg, unsigned bit)
{
    *reg |= UINT32_C(1) << bit;
}
```

```c file=board.c not-tested="needs a real board"
int main(void)
{
    return 0;
}
```

```c file=future.c needs="gcc>=99"
int main(void)
{
    return 0;
}
```

```cpp file=plus.cpp
#include <iostream>

int main()
{
    std::cout << "C++ too\n";
}
```

```output for=plus.cpp
C++ too
```

```c file=workers.c threads std=gnu17
#include <pthread.h>
#include <stdio.h>

static void *work(void *arg)
{
    int *n = arg;
    *n += 1;
    return NULL;
}

int main(void)
{
    pthread_t t;
    int n = 1;

    if (pthread_create(&t, NULL, work, &n) != 0) {
        return 1;
    }
    pthread_join(t, NULL);
    printf("%d\n", n);
    return 0;
}
```

```output for=workers.c
2
```

::: under-the-hood
A box about what the machine does.
:::

::: in-firmware
A box about chips.
:::

::: tip
A useful tip.
:::

::: fun-fact
A small surprise.
:::

::: bug-story
A story about a real bug.
:::

::: wondering
**Why?** Because.
:::

| Table | Works |
|---|---|
| a | `b` |
| or | `c \|\| d` |

## A longer look [Deeper]

This section is closed until you open it.

### Inside it

Still part of the section above.

## For experts [Expert]

Rare details.

## Exercises [Core]

::: exercise 1 Put the lines in order
```reorder for=ex1.c lines=5-8
Build a program that adds two numbers and prints 7.
```

::: solution
```c file=ex1.c
#include <stdio.h>

int main(void)
{
    int a = 3;
    int b = a + 1;
    int sum = a + b;
    printf("%d\n", sum);
    return 0;
}
```

```output for=ex1.c
7
```
:::
:::

::: exercise 2 Fix the sum
This program should add the numbers from 1 to `n`.

```c file=ex2-starter.c starter
#include <stdio.h>

int main(void)
{
    int n = 0;
    int sum = 0;

    if (scanf("%d", &n) != 1) {
        return 1;
    }
    for (int i = 1; i < n; i++) {
        sum += i;
    }
    printf("%d\n", sum);
    return 0;
}
```

::: hint
Which numbers does the loop visit?
:::

::: hint
Look at the condition in the `for` line.
:::

::: solution
```c file=ex2.c input="4\n"
#include <stdio.h>

int main(void)
{
    int n = 0;
    int sum = 0;

    if (scanf("%d", &n) != 1) {
        return 1;
    }
    for (int i = 1; i <= n; i++) {
        sum += i;
    }
    printf("%d\n", sum);
    return 0;
}
```

```output for=ex2.c
4
10
```

```output for=ex2.c input="1\n"
1
1
```
:::
:::

::: challenge 3 A thinking challenge
No program here, so there is nothing to check by script.
:::

::: project 4 A tiny project
Print a card.

::: solution
```c file=ex4.c
#include <stdio.h>

int main(void)
{
    puts("card");
    return 0;
}
```

```output for=ex4.c
card
```
:::
:::

::: summary
- Every block was used once.
:::
