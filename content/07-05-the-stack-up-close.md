# The stack up close

You call a function, it works, and then your program goes on in exactly the right line. How does it know where to go back to? The function was written long ago. It can be called from a hundred places. In its source code, there is not a word about who has called it.

The answer lies on the stack, and you can look at it. This session stops in the middle of `square` and asks GDB for everything that it knows. (Behind each `-ex` stands a command that you would otherwise type into GDB: stop in `square`, run, show the calls, and `info frame`, "tell me about the present call". `-q -batch` means: say little, and end by itself.)

```c file=calls.c
#include <stdio.h>

int square(int x)
{
    int result = x * x;
    return result;
}

int sum_of_squares(int a, int b)
{
    int sum = square(a);
    sum += square(b);
    return sum;
}

int main(void)
{
    printf("%d\n", sum_of_squares(3, 4));
    return 0;
}
```

```output for=calls.c
25
```

```console setup="export DEBUGINFOD_URLS=" match="saved rip"
$ gcc -std=c17 -g calls.c -o calls
$ gdb -q -batch -ex "break square" -ex run -ex backtrace -ex "info frame" ./calls
Breakpoint 1 at 0x1154: file calls.c, line 5.
[Thread debugging using libthread_db enabled]
Using host libthread_db library "/usr/lib/x86_64-linux-gnu/libthread_db.so.1".

Breakpoint 1, square (x=3) at calls.c:5
5	    int result = x * x;
#0  square (x=3) at calls.c:5
#1  0x000055555555517e in sum_of_squares (a=3, b=4) at calls.c:11
#2  0x00005555555551aa in main () at calls.c:18
Stack level 0, frame at 0x7fffffffe4d8:
 rip = 0x555555555154 in square (calls.c:5); saved rip = 0x55555555517e
 called by frame at 0x7fffffffe500
 source language c.
 Arglist at 0x7fffffffe4c8, args: x=3
 Locals at 0x7fffffffe4c8, Previous frame's sp is 0x7fffffffe4d8
 Saved registers:
  rbp at 0x7fffffffe4c8, rip at 0x7fffffffe4d0
```

Look for the words `saved rip`. (`rip` is the name of the register that contains the address of the next instruction. You need not understand the other lines.) The number behind them is an address in the machine code of `sum_of_squares`, the **return address**. It was put on the stack when the call was made. When `square` is finished, the processor fetches it and goes on there. That is the whole secret.

::: goals
- Say what a stack frame contains
- Explain how a call and a return work
- Recognise a stack overflow, and prevent it
- Say why `alloca` and large local arrays are dangerous
:::

## The frame of a function [Core]

Each running call has a piece of the stack for itself, its **stack frame**. In it lie:

| What | Why |
|---|---|
| the **return address** | where does it go on after the call? |
| saved registers | The processor has only a few registers, and all functions share them. If a function needs one that its caller is still using, it stores the old value here, and puts it back at the end. |
| local variables | your own |
| arguments | On a 64-bit PC, the first six arrive in registers, and further ones on the stack. Without optimising, the function puts copies of the first six into its frame. |

The frames lie one next to the other, in the order of the calls. While `square` is running, there are three:

```memory-map alt="Three stack frames. At the top, with the highest addresses, main. Below it sum_of_squares, with a, b and sum. At the bottom square, with x and result. Below that is free space, into which the stack grows."
stack | main | return address into the C library; no variables
stack | sum_of_squares | return address into main | a = 3; b = 4; sum
stack grows | square | return address into sum_of_squares | x = 3; result
free | free space | the next call would go here
```

(`main` is called, too: by a small piece of code from the C library that starts your program.)

The list that `backtrace` prints is nothing but a walk through these frames, from the newest one to `main`. GDB finds each return address. With [`-g`](05-01-find-your-crash.md), the compiler has stored a table in the program that says which line belongs to which address, and there, GDB looks it up.

## Call and return [Core]

Two registers of the processor are important for this. One contains the address of the next instruction. The other one, the **stack pointer**, contains the address of the end of the stack that is in use. A call goes like this:

1. The arguments are put into the agreed registers.
2. The instruction `call` puts the return address on the stack and jumps to the function.
3. The function makes room for its frame. The stack grows towards *smaller* addresses, so it makes the stack pointer smaller by the size of the frame. With this, all its local variables have a place.
4. It does its work, and puts the result into an agreed register.
5. It sets the stack pointer back. The frame is free. *Nothing is deleted.*
6. The instruction `ret` fetches the return address and jumps there.

```flow alt="The caller puts the arguments into registers, then call stores the return address and jumps. The function makes room for its frame, works, gives the room back, and ret jumps to the return address."
The caller puts the arguments into registers -> `call`: puts the return address on the stack, and jumps to the function -> The function makes room for its frame -> It works, and puts its result into a register -> It gives the room back -> `ret`: takes the return address from the stack, and jumps back
```

Now you can explain a few things that you had simply accepted until now:

- **Local variables have no start value**, because step 3 only changes one number. Nobody writes anything into the room.
- **They cost nothing.** Ten variables or a hundred: it is the same single instruction.
- **A pointer to a local variable is dangling** after step 5. The value is still there. The next call writes over it.
- **Each recursive call has its own variables**, because it has its own frame.

Which registers are used for what, which one contains the result, and who has to save what: this agreement is called the **calling convention**. It depends on the processor and the system. All functions must keep to it, also those from libraries and in other languages.

::: mental-model Bookmarks and slips
You are reading a book and come to a word that you do not know. You put in a bookmark and fetch the dictionary. In the explanation, there is again a word that you do not know. So: a bookmark, the next book. When you have understood it, you close the book on top, and find your bookmark in the one below it.

The pile of open books is the stack, and each bookmark is a return address.

**Where this breaks down:** if you close a book, everything in it remains. If a function ends, its frame is free to be overwritten.
:::

```quiz
Q: What does the return address in the frame of `square` say?
- [x] At which instruction in the caller it goes on :: Yes.
- [ ] Where the result of `square` lies :: The result is handed back in a register.
- [ ] Where `square` begins :: The caller knows that already. It is in its machine code.
why: Without it, a function could be called from only one place.
```

## Stack overflow [Core]

The stack has a limit. On Linux, it is normally 8 MB. `ulimit -s` shows it in KB. What fills it up?

**1. Recursion that is too deep, or that never ends.** Each call needs a frame. 100 bytes do not sound like much, but with 100,000 calls, that is 10 MB:

```c file=deep.c broken exit=SIGSEGV
#include <stdio.h>

long count_down(long n)
{
    char room[100];

    room[n % 100] = 1;
    if (n == 0) {
        return room[0];
    }
    return count_down(n - 1) + room[n % 100];
}

int main(void)
{
    printf("start\n");
    printf("%ld\n", count_down(1000000));
    return 0;
}
```

```output for=deep.c exit=SIGSEGV
start
```

**2. Large local arrays.** You have seen this in [the first chapter of this part](07-01-how-memory-behaves.md).

The message is only "Segmentation fault", as with every other illegal access. How do you recognise that it was the stack? In GDB, `backtrace` shows the same function hundreds of times, or the crash is at the very beginning of a function with a large array. (There, the function already uses the lower end of its new frame, and that lies beyond the limit.) AddressSanitizer says it directly: `stack-overflow`.

And how do you prevent it?

- For recursion, ask: *how deep can it become at most?* If the depth depends on the input, set a limit, or use a loop. Halving, as in [sorting by merging](07-02-dynamic-memory.md), is harmless: you can halve a million only 20 times until 1 is left, so it is 20 levels.
- No large arrays on the stack. More than a few KB belong on the heap, or into a `static` variable.
- Let GCC warn: `-Wframe-larger-than=1000` reports every function whose frame is larger than 1000 bytes.

How much a function needs, you can ask the compiler. The option `-fstack-usage` writes a small table:

```console continue
$ gcc -std=c17 -fstack-usage -c calls.c
$ cat calls.su
calls.c:3:5:square	16	static
calls.c:9:5:sum_of_squares	40	static
calls.c:16:5:main	16	static
```

The number is the size of the frame in bytes. (In front of the name stand the line and the column. `static` means here: the size is fixed. For a function with an array of variable size, it says `dynamic`. The 16 of `square` are the return address and one saved register, 8 bytes each. Its two variables are missing, because a function that calls no other one may put a few bytes *below* its frame on this processor. The last section says more about it.)

::: in-firmware The stack has to be measured
A chip with 8 KB of memory for variables may have 1 KB for the stack. There is no operating system that reports an overflow. The stack simply grows into the variables that lie next to it.

So one *measures*. At the start, the whole area is filled with a pattern, for example with the bytes `A5`. After a long test, one looks at how much of it is still intact. This is the "high-water mark". In addition, one adds up the table from `-fstack-usage` along the deepest path of calls. If one of the two numbers is above 70 or 80 per cent of the size of the stack, one makes the stack larger or the functions smaller. Some room must always remain free: when a button is pressed or a timer runs out, the chip interrupts the program and calls another function in between, and this one needs stack, too. More about it in [Part 18](18-02-fast-and-safe-handlers.md).
:::

## alloca, and why one avoids it [Core]

There is a function that requests memory on the *stack*: `alloca(size)`, from the header `alloca.h`. It is very fast, and one does not have to give the memory back, because it disappears together with the frame. That sounds perfect. But:

- **It cannot say no.** If there is not enough room, there is no `NULL`. The program crashes, or it writes into another area of memory. (The story at the end of this chapter is about that.)
- **The memory lives until the function ends**, and not until the block ends. In a loop, it becomes more and more.
- It does not belong to standard C.

The [variable-length arrays](05-04-grids.md) have the first weakness as well. Both are dangerous as soon as the size comes from outside. So:

| Size | Take |
|---|---|
| small and known | a normal local array |
| small, with a fixed upper limit | a local array with the size of the limit |
| anything else | `malloc`, with a check and `free` |

You should recognise `alloca` when you read it. In new code, do not use it.

## Mistakes everyone makes [Core]

::: mistake Recursion where a loop would do
```c file=sum-list.c broken exit=SIGSEGV
#include <stdio.h>

static int numbers[2000000];

long long total(const int *list, size_t count)
{
    if (count == 0) {
        return 0;
    }
    return list[0] + total(list + 1, count - 1);
}

int main(void)
{
    numbers[5] = 7;
    printf("small: %lld\n", total(numbers, 10));
    printf("large: %lld\n", total(numbers, 2000000));
    return 0;
}
```

```output for=sum-list.c exit=SIGSEGV
small: 7
```

**What you see:** it works with 10 elements, and crashes with 2 million.

**Why:** one frame for *each element*. The depth grows with the length of the list.

**Fixed:** a loop. It needs one frame in total: `for (size_t i = 0; i < count; i++) { sum += list[i]; }`

**How to avoid it:** recursion is good if the problem becomes *half* as large each time, or if the depth is small by nature, as with folders inside of folders.
:::

::: mistake Believing in a value that is still there
```c file=still-there.c broken
#include <stdio.h>

int *leave_something(void)
{
    int secret = 1234;
    int *place = &secret;

    return place;
}

int main(void)
{
    int *place = leave_something();

    printf("back in main\n");
    return place == NULL;
}
```

```output for=still-there.c
back in main
```

**What you see:** nothing that points to a mistake, not even a warning. With `return &secret;`, GCC would have warned. The small detour through the variable `place` was enough, and it no longer notices that this is the address of a local variable. (The program does not follow the address, because that would be undefined behaviour. The comparison with `NULL` is only there so that `place` is used.) If somebody did follow it directly after the call, they would very probably find 1234.

**Why:** when a function ends, nothing is deleted. The number stays in the old frame until another call overwrites it.

**Fixed:** hand back the value, and not its address: `int leave_something(void)` with `return secret;`. Or let the caller hand over the address of a variable of its own.

**How to avoid it:** "It is still there" is an observation, and not a right to use it. (The same thing has a second side. Passwords and keys also remain on the stack for a while after their function has ended. If such a program has another mistake that shows strangers a piece of its memory, they can find them there. So overwrite secrets before the function ends, with [`memset_explicit` or `explicit_bzero`](06-11-memory-functions.md).)
:::

Some shorter ones:

- **`backtrace` shows only `??` in place of names.** Then GDB found no useful return addresses. Often, they have been overwritten, because the program wrote beyond the end of a local array. Look for it with the sanitizer.
- **Making the limit larger with `ulimit -s` and considering it solved.** That applies only to your own terminal. On every other computer, the old limit is still there.
- **`printf` in a small stack.** It needs a kilobyte or more itself. On a chip, that alone can be too much.

::: wondering
**Why does the stack grow downwards?** Because it was practical: the program and the heap at the bottom, the stack at the top, and heap and stack grow towards each other. A few processors do it the other way round. For C, it plays no role.

**Can I look at the return address in C?** There is no standard function for it. GCC has `__builtin_return_address(0)`. Libraries for debugging use such things.

**Does a function always have a frame?** With `-O2`, often not. Small functions are inserted directly at the place of the call (*inlining*), and then there is no call at all. That is why `backtrace` can look different from your source code.
:::

::: tip Read a backtrace like a story
From the bottom to the top, it tells you how the program got to this place: "`main` called `load`, `load` called `parse_line`, `parse_line` called `strlen` with `NULL`." Often, you can already see in this sentence where the mistake is: who should have noticed that there is no text, but only `NULL`?
:::

::: bug-story Jumping over the fence
Below the stack, Linux leaves an area that nobody may touch, the *guard page*. If the stack grows too far, the program hits it and is stopped. It is like a fence between the stack and the rest of the memory.

In June 2017, researchers of the company Qualys showed that one could jump over this fence. It was only 4 kilobytes wide:

```memory-map alt="The stack grows down. Below it lies the guard page, 4 KB. Below that another area, for example the heap. A frame of 10 KB reaches over the guard page into the other area."
stack grows | Stack | the frames of the calls so far
free | Guard page, only 4 KB | whoever touches it is stopped
heap | Another area, for example the heap | a frame of 10 KB reaches over the fence, down to here
```

If a function made room for something *larger* at one stroke, and wrote only to the far end of it, it never touched the fence. It wrote into the heap or into another area, and nobody noticed anything.

How does one attack with that? Some programs run with the rights of the administrator, although every user may start them. An attacker starts such a program with specially prepared, gigantic input. It fills the stack nearly down to the fence. Then a function with a large frame jumps over it, and data of the attacker land in a place where the program expects its own. On Linux and several other systems, ordinary users could make themselves administrators in this way. The idea was not even new. Something similar had been shown in 2005 and in 2010.

As a first measure, the fence was made much wider. In addition, compilers can now write a byte into every 4 KB of a large new frame, one after the other from the top. Then one of these bytes certainly hits the fence, and the program is stopped. But the simplest measure is yours: no large things on the stack, and no sizes that come from strangers.
:::

## Protection built in [Deeper]

An array that is too small on the stack is especially dangerous. The return address was stored first, so it lies at a higher address than the local variables. And a program that writes beyond the end of an array writes towards higher addresses. After a few bytes, it reaches the return address. Whoever overwrites it decides where the program goes on. That is why there are several layers of protection today:

| Protection | What it does | Switch in GCC |
|---|---|---|
| **canary** | a secret number between the arrays and the return address. Before the return, the function checks whether it is still the same. If not, the program is stopped. This is the "stack smashing detected" from [Strings](05-05-strings.md). | `-fstack-protector-strong` |
| **not executable** | bytes on the stack cannot be run as instructions | active by default |
| **random addresses** (ASLR) | stack, heap and code lie somewhere else at each start, so an attacker does not know which address to write | system, and `-pie` for the code |
| **shadow stack** | the processor keeps a second list of the return addresses. If a return address differs from this list, the program is stopped | `-fcf-protection`, new processors |
| **guard page** | below the stack lies an area that must not be touched, so that an overflow is noticed | system |
| **step by step** | large frames are touched in small steps, so that the guard page cannot be jumped over | `-fstack-clash-protection` |

Ubuntu switches on most of them by default. They make attacks difficult, but they do not repair any mistake.

## Tail calls [Expert]

If the *last* thing that a function does is a call whose result it hands on unchanged, its own frame is no longer needed. A compiler can then let the called function use the same frame: a jump in place of a call. The return address in it stays the old one, so the called function returns directly to the first caller, and that is right, since nothing else was to be done. With `-O2`, GCC does this, and a recursion of this kind becomes a loop:

```c file=tail.c
#include <stdio.h>

static long long total(const int *list, size_t count, long long so_far)
{
    if (count == 0) {
        return so_far;
    }
    return total(list + 1, count - 1, so_far + list[0]);
}

int main(void)
{
    const int list[] = {1, 2, 3, 4};

    printf("%lld\n", total(list, 4, 0));
    return 0;
}
```

```output for=tail.c
10
```

The C standard does not promise this. With `-O0`, the same program with a long list overflows the stack. So do not rely on it.

More details:

- On x86-64, a function without calls of its own may use 128 bytes below the stack pointer without reserving them (the *red zone*).
- The stack pointer must be divisible by 16 at each call there. This is why frames are often larger than the sum of their variables.
- GCC normally does without a *frame pointer* with `-O2`. Tools for measuring speed like to have it, for simple backtraces: `-fno-omit-frame-pointer`.
- In a program that does several things at once (with *threads*), each of them has a stack of its own.

## Exercises [Core]

Save your answers in `my-work/07-05/`, and check them from there with
`python3 ../../tools/try.py 07-05 1`.

::: exercise 1 Predict, then change
Imagine the frames, one below the other. What does this program print?

```c file=ex1-start.c
#include <stdio.h>

void dive(int n)
{
    int here = n * 10;

    if (n < 3) {
        dive(n + 1);
    }
    printf("%d ", here);
}

int main(void)
{
    dive(1);
    printf("\n");
    return 0;
}
```

```output for=ex1-start.c predict
30 20 10
```

Save it as `ex1.c`, and move only the `printf` in `dive`, so that the order is `10 20 30`.

::: hint
Which of the three calls comes to its `printf` first?
:::

::: hint
What stands *before* the recursive call is done on the way down, and what stands after it, on the way up.
:::

::: solution
```c file=ex1.c
#include <stdio.h>

void dive(int n)
{
    int here = n * 10;

    printf("%d ", here);
    if (n < 3) {
        dive(n + 1);
    }
}

int main(void)
{
    dive(1);
    printf("\n");
    return 0;
}
```

```output for=ex1.c
10 20 30
```
:::
:::

::: exercise 2 Complete the measurement of the depth
This recursive function searches in a sorted list by halving. Add a measurement: `deepest` should contain at the end how many calls were active at the same time at most. `depth` is the number of the present call, so each call must hand over a larger number to the next one. At the moment, it does not do that. So one line is missing, and two lines must be changed. Save the program as `ex2.c`. For 1000 elements, it should print `found at 777, 10 calls deep`.

```c file=ex2-starter.c starter
#include <stdio.h>

enum { COUNT = 1000 };

static int deepest = 0;

/* Looks for wanted in list[low] to list[high - 1]. Hands back the index or -1. */
int search(const int *list, int low, int high, int wanted, int depth)
{
    /* one line is missing here */
    if (low >= high) {
        return -1;
    }

    int middle = low + (high - low) / 2;

    if (list[middle] == wanted) {
        return middle;
    }
    if (list[middle] < wanted) {
        return search(list, middle + 1, high, wanted, depth);
    }
    return search(list, low, middle, wanted, depth);
}

int main(void)
{
    int list[COUNT];

    for (int i = 0; i < COUNT; i++) {
        list[i] = 2 * i;
    }

    int found = search(list, 0, COUNT, 1554, 1);

    printf("found at %d, %d calls deep\n", found, deepest);
    return 0;
}
```

::: hint
Each call must know that it is one deeper than the one before it.
:::

::: hint
`if (depth > deepest) { deepest = depth; }`, and `depth + 1` in *both* calls.
:::

::: solution
```c file=ex2.c
#include <stdio.h>

enum { COUNT = 1000 };

static int deepest = 0;

/* Looks for wanted in list[low] to list[high - 1]. Hands back the index or -1. */
int search(const int *list, int low, int high, int wanted, int depth)
{
    if (depth > deepest) {
        deepest = depth;
    }
    if (low >= high) {
        return -1;
    }

    int middle = low + (high - low) / 2;

    if (list[middle] == wanted) {
        return middle;
    }
    if (list[middle] < wanted) {
        return search(list, middle + 1, high, wanted, depth + 1);
    }
    return search(list, low, middle, wanted, depth + 1);
}

int main(void)
{
    int list[COUNT];

    for (int i = 0; i < COUNT; i++) {
        list[i] = 2 * i;
    }

    int found = search(list, 0, COUNT, 1554, 1);

    printf("found at %d, %d calls deep\n", found, deepest);
    return 0;
}
```

```output for=ex2.c
found at 777, 10 calls deep
```
:::
:::

::: exercise 3 Repair the deep sum
`digit_sum_to(n)` adds up the digits of all numbers from 1 to `n`. For small numbers, it is right. For 3 million, it crashes. Rewrite it so that the depth of the stack no longer depends on `n`. The program should print `46` and, on the next line, `84000003`. Save it as `ex3.c`.

```c file=ex3-starter.c starter
#include <stdio.h>

int digit_sum(int n)
{
    return n == 0 ? 0 : n % 10 + digit_sum(n / 10);
}

long digit_sum_to(int n)
{
    char note[64];

    snprintf(note, sizeof note, "at %d", n);
    if (n == 0) {
        return 0;
    }
    /* the last part is always 0. It only makes sure that note is used. */
    return digit_sum(n) + digit_sum_to(n - 1) + (note[0] == 'x');
}

int main(void)
{
    printf("%ld\n", digit_sum_to(10));
    printf("%ld\n", digit_sum_to(3000000));
    return 0;
}
```

::: hint
There are two recursive functions. How deep does each one become for 3,000,000? Only one of them is a problem.
:::

::: hint
`digit_sum` needs one call per digit, so 8. `digit_sum_to` needs one per *number*. That is a loop from 1 to `n`. And nobody needs `note`.
:::

::: solution
```c file=ex3.c
#include <stdio.h>

int digit_sum(int n)
{
    return n == 0 ? 0 : n % 10 + digit_sum(n / 10);
}

long digit_sum_to(int n)
{
    long sum = 0;

    for (int i = 1; i <= n; i++) {
        sum += digit_sum(i);
    }
    return sum;
}

int main(void)
{
    printf("%ld\n", digit_sum_to(10));
    printf("%ld\n", digit_sum_to(3000000));
    return 0;
}
```

```output for=ex3.c
46
84000003
```
:::
:::

::: exercise 4 From an empty file
Some problems are solved with recursion because one has to remember what is still open. You can also remember it yourself, with a loop and a stack *of your own*. Write a program `ex4.c` that checks whether the brackets in a text are right: `(`, `[` and `{` must be closed in the right order. It reads a line and prints `ok`, or `wrong at 5` with the place of the first mistake, counted from 1. If something is still open at the end, it prints `not closed`.

```
{a[b(c)d]e}
ok
```

`(a]` gives `wrong at 3`, `((x)` gives `not closed`. All other characters are allowed, and they count for the place.

Your stack is an array of `char` with 100 places and a counter. An opening bracket is put on it. A closing one must match the one that was put on last. Print only the first mistake, and then end. If there are more than 100 open, print `too deep` and end.

::: hint
For a closing bracket, there are two mistakes: the stack is empty, or the topmost bracket is of another kind.
:::

::: hint
Read with `fgets` into a line with 200 places, and go through it. Put on: `stack[used++] = c;`. Take off: `used--;` after the comparison.
:::

::: solution
```c file=ex4.c input="{a[b(c)d]e}\n"
#include <stdio.h>
#include <string.h>

enum { DEPTH = 100 };

/* The closing bracket for an opening one, or 0 for other characters. */
char partner(char open)
{
    switch (open) {
    case '(':
        return ')';
    case '[':
        return ']';
    case '{':
        return '}';
    default:
        return '\0';
    }
}

int main(void)
{
    char line[200] = "";
    char stack[DEPTH];
    int used = 0;

    if (fgets(line, sizeof line, stdin) == NULL) {
        return 1;
    }
    for (int i = 0; line[i] != '\0'; i++) {
        char c = line[i];

        if (partner(c) != '\0') {
            if (used == DEPTH) {
                printf("too deep\n");
                return 0;
            }
            stack[used] = c;
            used++;
        } else if (strchr(")]}", c) != NULL) {
            if (used == 0 || partner(stack[used - 1]) != c) {
                printf("wrong at %d\n", i + 1);
                return 0;
            }
            used--;
        }
    }
    printf("%s\n", used == 0 ? "ok" : "not closed");
    return 0;
}
```

```output for=ex4.c
{a[b(c)d]e}
ok
```

```output for=ex4.c input="(a]\n"
(a]
wrong at 3
```

```output for=ex4.c input="((x)\n"
((x)
not closed
```

```output for=ex4.c input="a)b\n"
a)b
wrong at 2
```

The compiler checks your brackets in nearly the same way. Here, you decide about the limit yourself, and what happens when it is reached.
:::
:::

::: challenge 5 The high-water mark
Measure how much of a "stack" was used, with the method from firmware. You must not overwrite your real stack with a pattern, so build a model of one. A `static` counter says how many bytes of it are in use:

- `static unsigned char area[1000];` is the stack. At the beginning, all bytes are filled with `0xA5`.
- `unsigned char *take(size_t size)` takes a frame of this size, *from the top downwards*, and hands back its lowest address, or `NULL` if there is not enough room.
- `void give_back(size_t size)` gives back the last frame. `size` is the same number as in the call of `take`.
- `size_t high_water(void)` hands back how many bytes were used at most. For that, it goes from the bottom up to the first byte that is no longer `0xA5`, and subtracts the number of these untouched bytes from the size.

Then write a recursive function `void work(int depth)`, which takes a frame of `50 + 10 * depth` bytes, fills it completely with the number `depth`, calls itself with `depth + 1` if `depth` is below 5, and gives the frame back. Before the return, it checks with `assert` that its own frame still contains only its own number.

Print the high-water mark after `work(1)`, and then the result of `take(2000) == NULL`:

```
400 of 1000 bytes
1
```

::: hint
A counter `used` is the stack pointer. The lowest address of a new frame is `area + sizeof area - used` after `used` has been increased.
:::

::: hint
The depths are 1 to 5: 60 + 70 + 80 + 90 + 100 = 400. Why must none of the frames be filled with `0xA5`, that is, with 165? Then the measurement would be wrong.
:::

::: solution
```c file=ex5.c
#include <assert.h>
#include <stdio.h>
#include <string.h>

enum { PATTERN = 0xA5, LAST = 5 };

static unsigned char area[1000];
static size_t used = 0;

unsigned char *take(size_t size)
{
    if (size > sizeof area - used) {
        return NULL;
    }
    used += size;
    return area + sizeof area - used;
}

void give_back(size_t size)
{
    assert(size <= used);
    used -= size;
}

size_t high_water(void)
{
    size_t intact = 0;

    while (intact < sizeof area && area[intact] == PATTERN) {
        intact++;
    }
    return sizeof area - intact;
}

void work(int depth)
{
    size_t size = 50 + 10 * (size_t)depth;
    unsigned char *frame = take(size);

    assert(frame != NULL);
    memset(frame, depth, size);
    if (depth < LAST) {
        work(depth + 1);
    }
    for (size_t i = 0; i < size; i++) {
        assert(frame[i] == depth);
    }
    give_back(size);
}

int main(void)
{
    memset(area, PATTERN, sizeof area);
    work(1);
    assert(used == 0);
    printf("%zu of %zu bytes\n", high_water(), sizeof area);
    printf("%d\n", take(2000) == NULL);
    return 0;
}
```

```output for=ex5.c
400 of 1000 bytes
1
```

After `work`, everything has been given back, and still you can see how deep it went. That is possible only because nobody cleans up a stack.
:::
:::

## Quiz [Core]

```quiz
Q: What lies in a stack frame?
- [ ] The machine code of the function :: This lies in the code area, once for all calls.
- [x] The return address, saved registers, and the local variables of one call :: Yes.
- [ ] All `static` variables of the function :: They live in data or BSS, because they survive the calls.
why: Everything that belongs to one single call.

Q: A program ends with "Segmentation fault", and `backtrace` shows the same function 40,000 times. What has happened?
- [ ] The function is damaged :: Its code is fine. It was called too often.
- [x] The recursion was too deep, and the stack is full :: Yes.
- [ ] GDB has made a mistake :: It shows what is there: 40,000 frames.
why: One frame for each call that has not ended yet.

Q: What is the most important disadvantage of `alloca`?
- [x] It cannot report that there is not enough memory :: Yes. The program crashes, or writes to a wrong place.
- [ ] It is slower than `malloc` :: It is much faster.
- [ ] One has to give the memory back :: It disappears by itself when the function ends.
why: What cannot say no must never get a size from outside.

Q: Why does a local variable without a start value contain "anything"?
- [ ] The compiler puts in random numbers, as a warning :: Nobody puts in anything.
- [x] Its place in the frame still contains what an earlier call has left there :: Yes.
- [ ] The memory of the computer is broken :: It works as intended.
why: Making room means changing one number. Cleaning would cost time.
```

## Summary [Core]

::: summary
- Each call has its own frame, with the return address, saved registers and local variables.
- A call stores where it goes on. A return fetches this address. Nothing is deleted.
- The stack is limited. Deep recursion and large local arrays fill it up.
- `alloca` and arrays of variable size cannot say no. Do not use them for sizes from outside.
- `backtrace` is the list of frames. Read it like a story.

| To do this | Write this |
|---|---|
| show the limit | `ulimit -s` |
| size of the frames | `gcc -fstack-usage`, then look at the `.su` file |
| warn about large frames | `-Wframe-larger-than=1000` |
| who called whom? | `backtrace` in GDB |
| a large array | `malloc`, or `static` |
:::

The stack is so fast because it always gives back the last thing first. On the heap, everybody can give back whatever they like, whenever they like. How does one keep order there? In the next chapter, you build a heap of your own.
