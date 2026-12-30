# Void pointers

You have written `swap` for `int`. Then you needed it for texts, and wrote it again. For `double`, you would need a third one, and for whole rows of a grid a fourth one. All of them do the same thing. Is it not possible to write *one* that can exchange anything?

```c file=swap-any.c
#include <stdio.h>

void swap_any(void *a, void *b, size_t size)
{
    unsigned char *x = a;
    unsigned char *y = b;

    for (size_t i = 0; i < size; i++) {
        unsigned char kept = x[i];

        x[i] = y[i];
        y[i] = kept;
    }
}

int main(void)
{
    double d1 = 1.5;
    double d2 = 2.5;
    const char *t1 = "left";
    const char *t2 = "right";
    int grid[2][3] = {{1, 2, 3}, {7, 8, 9}};

    swap_any(&d1, &d2, sizeof d1);
    swap_any(&t1, &t2, sizeof t1);
    swap_any(grid[0], grid[1], sizeof grid[0]);

    printf("%.1f %.1f\n", d1, d2);
    printf("%s %s\n", t1, t2);
    printf("%d %d %d\n", grid[0][0], grid[0][1], grid[0][2]);
    return 0;
}
```

```output for=swap-any.c
2.5 1.5
right left
7 8 9
```

It works for numbers, for addresses (`t1` and `t2` are pointers to texts) and for complete rows. (`grid[0]` needs no `&`, because a row is an array and turns into its address by itself.) The function does not know what it is exchanging. It only knows *where* it lies and *how many bytes* there are. The type for "somewhere, no matter what lies there" is called `void *`.

::: goals
- Say what a `void *` is, and what it cannot do
- Write a function that works with data of any type
- Give a callback the information that it needs
- Say when a cast between pointers is dangerous
:::

## An address without a type [Core]

A normal pointer knows two things: *where* something lies, and *what* it is. A `void *` knows only the first one. (`void` in front of a function means "nothing". Here it means "unknown".)

Because of that, it can take the address of any variable. No cast is needed for this, and none is needed to turn it back into an `int *` or a `double *`:

```c file=any.c
#include <stdio.h>

int main(void)
{
    int n = 42;
    double d = 1.5;
    void *p = &n;

    int *back = p;
    printf("%d\n", *back);

    p = &d;
    double *also_back = p;
    printf("%.1f\n", *also_back);
    return 0;
}
```

```output for=any.c
42
1.5
```

But with the `void *` itself, you can do hardly anything:

```c file=forbidden.c should-fail
#include <stdio.h>

int main(void)
{
    int n = 42;
    void *p = &n;

    printf("%d\n", *p);
    p = p + 1;
    return 0;
}
```

```output for=forbidden.c tool=compiler
forbidden.c: In function ‘main’:
forbidden.c:8:20: warning: dereferencing ‘void *’ pointer
    8 |     printf("%d\n", *p);
      |                    ^~
forbidden.c:8:20: error: invalid use of void expression
forbidden.c:9:11: warning: pointer of type ‘void *’ used in arithmetic [-Wpointer-arith]
    9 |     p = p + 1;
      |           ^
```

Both are logical. `*p`: how many bytes should be read, and what do they mean? `p + 1`: how far is it to the next element? Nobody knows, because the type is missing. (For `p + 1`, GCC only warns, and counts in single bytes. That is an extension of GCC and not standard C.)

So a `void *` is good for *carrying an address around*. To do something with it, you first turn it back into a pointer with a type:

| Allowed | Not allowed |
|---|---|
| store the address of any variable or array | `*p` |
| `==`, `!=`, compare with `NULL` | `p + 1`, `p[3]` |
| turn it into another pointer type | `sizeof *p` |
| hand it over to a function, or hand it back with `return` | |

And now the most important sentence: **the type is lost, and the compiler does not warn you about it.** Suppose that you store the address of a `double` in a `void *`, and later you store this `void *` in an `int *`. There is no warning. *You* have to know the right type.

::: mental-model The cloakroom
At the cloakroom in the theatre, you hand in a bag and get a number. The person behind the counter does not know what is in it, and does not have to. They only have to know which hook it hangs on. When you come back, you get the bag, and *you* know that there is an umbrella inside, and not an ice cream.

**Where this breaks down:** if you forget what was in a real bag, you open it and look. With memory, that does not help, because bytes do not say what they mean. If you read a `double` as if it were an `int`, you get a number, and it looks quite normal.
:::

## Working with bytes [Core]

How does `swap_any` do it? It turns the `void *` into an `unsigned char *`, because an `unsigned char` is exactly one byte. Then it goes through all bytes, one after the other. What they mean does not matter for moving them.

C allows this explicitly: you may look at *every* variable as a row of `unsigned char`. (It is allowed with `char` as well, but there, a byte can be negative.) With other types such as `int`, it is not allowed. So the pattern for functions that work with any data is always the same:

1. The parameters are `void *`, or `const void *` if the function only reads.
2. The size in bytes comes along, as a `size_t`.
3. Inside, `unsigned char *` is used.

```c file=bytes.c
#include <stdio.h>

void print_bytes(const void *data, size_t size)
{
    const unsigned char *p = data;

    for (size_t i = 0; i < size; i++) {
        printf("%02x ", p[i]);
    }
    printf("\n");
}

int main(void)
{
    int number = 1000;
    char text[] = "Hi!";
    double half = 0.5;

    print_bytes(&number, sizeof number);
    print_bytes(text, sizeof text);
    print_bytes(&half, sizeof half);
    return 0;
}
```

```output for=bytes.c
e8 03 00 00
48 69 21 00
00 00 00 00 00 00 e0 3f
```

This little function is worth gold when you are looking for a mistake. 1000 is `3e8` in hex, with four bytes `00 00 03 e8`. But in memory, you see them the other way round:

```layers alt="The number 1000 as people write it: 00, 00, 03, e8. In memory, from the lowest address on: e8, 03, 00, 00."
As we write it | 00 | 00 | 03 | e8
In memory, first byte on the left | e8 | 03 | 00 | 00
```

On a normal PC, the part of the number with the *lowest* value, here `e8`, comes first. This is called little endian, and [Part 13](13-03-bytes-behind-the-values.md) comes back to it.

The library has fast functions of this kind for copying, filling and comparing bytes. They come in [Memory functions](06-11-memory-functions.md).

```quiz
Q: Why does `swap_any` need the third parameter?
- [x] Because a `void *` does not say how large the thing at the other end is :: Yes. Without the size, it would not know when to stop.
- [ ] So that it can check whether the types match :: It cannot check that at all.
- [ ] Because `sizeof` is not allowed in functions :: It is, but `sizeof *a` makes no sense for a `void *`.
why: Address and size belong together, as with arrays.
```

## Callbacks with luggage [Core]

In [the last chapter](06-08-function-pointers.md), one question remained open. `count_if` calls a test for each element. But how do you ask "larger than *limit*", if the limit is known only while the program is running? The test function, such as `is_frost`, has only one parameter, the value.

The solution in C is always the same. The callback gets a second parameter of the type `void *`. The function in the middle does not look at it. It only passes it on:

```c file=context.c input="10\n"
#include <stdbool.h>
#include <stdio.h>

typedef bool (*Test)(int value, void *context);

int count_if(const int list[], size_t count, Test test, void *context)
{
    int found = 0;

    for (size_t i = 0; i < count; i++) {
        if (test(list[i], context)) {
            found++;
        }
    }
    return found;
}

bool is_above(int value, void *context)
{
    const int *limit = context;

    return value > *limit;
}

int main(void)
{
    const int list[] = {5, 12, 8, 31, 10};
    int limit = 0;

    printf("Limit: ");
    if (scanf("%d", &limit) != 1) {
        return 1;
    }
    printf("%d above\n", count_if(list, 5, is_above, &limit));
    return 0;
}
```

```output for=context.c
Limit: 10
2 above
```

`main` and `is_above` have agreed on what lies behind the address: an `int`. `count_if` does not have to know anything about it. For another test, it could be a `double`, a text, or a whole array.

This parameter is usually called `context`, `user_data` or `arg`. You will find it in nearly every library that works with callbacks. If a callback needs no luggage, one hands over `NULL`.

```flow alt="main hands the address of limit to count_if, as a void pointer. count_if passes it on to is_above without looking at it. is_above turns it back into an int pointer."
`main` hands over `&limit`. That is an `int *` -> `count_if` gets it as a `void *`. It does not know what lies there, and only hands it on -> `is_above` turns it back into an `int *`, and reads the limit [good]
```

::: in-firmware One driver for several sensors
A device has two temperature sensors of the same kind. When a measurement is finished, the code for the sensors calls your function `on_ready`. But which of the two sensors was it? So when starting them, one hands over an address: `sensor_start(1, on_ready, &kitchen);` and `sensor_start(2, on_ready, &cellar);`. The first argument is the number of the sensor, the second one the callback, and the third one its context. `kitchen` and `cellar` are two variables for the results. Your function is `void on_ready(int degrees, void *context)`. It gets the measured value and exactly this address back, and stores the value there. So one function serves both sensors, and each value lands in the right place.
:::

## Casting pointers [Core]

You can also turn a `float *` directly into an `int *`. For this, C demands a cast: `int *n = (int *)&f;`. With the detour through a `void *`, you do not even need the cast. But both ways are equally dangerous:

```c file=wrong-type.c broken
#include <stdio.h>

int main(void)
{
    float f = 1.0F;
    void *p = &f;
    int *n = p;

    printf("%d\n", *n);
    return 0;
}
```

```output for=wrong-type.c
1065353216
```

The bytes of a `float` with the value 1.0 were read as if they were an `int`. The result has nothing to do with 1. And strictly speaking, the behaviour is even undefined: the compiler may assume that an `int *` never leads to a `float`. This is called the *strict aliasing rule*, and [Part 13](13-04-strict-aliasing.md) explains it.

There is a second danger: on many machines, an `int` must lie at an address that is divisible by 4. If you turn the address of any byte in the middle of an array of `char` into an `int *`, the address may not be divisible by 4. On a PC, it mostly works. On some small chips, the program stops with an error.

So what is safe?

| Conversion | Safe? |
|---|---|
| any data pointer to `void *`, and back to the *same* type | yes |
| any data pointer to `unsigned char *` (or `char *`) | yes |
| `char *` to `int *` | only if the address is really that of an `int`, and was turned into a `char *` before |
| `int *` to `double *`, `float *` and so on | no |

::: mistake The wrong way back
```c file=wrong-back.c broken
#include <stdbool.h>
#include <stdio.h>

bool is_above(int value, void *context)
{
    const int *limit = context;

    return value > *limit;
}

int main(void)
{
    double limit = 10.0;

    printf("%d\n", is_above(12, &limit));
    printf("%d\n", is_above(1, &limit));
    return 0;
}
```

```output for=wrong-back.c
1
1
```

**What you see:** two times 1, so two times "yes". That 12 is above 10 is right. But the second line says that the value 1 is above 10, too. And there is no warning.

**Why:** the caller has handed over the address of a `double`, and the function reads it as an `int`. The first four bytes of the `double` 10.0 happen to be zeros, so the function reads the limit 0. (Even that is not certain, because the behaviour is undefined.) The `void *` in between has swallowed the information, so the compiler cannot help.

**Fixed:** `int limit = 10;`

**How to avoid it:** write into the comment of each callback what its context has to be: `/* context: const int *, the limit */`.
:::

## Mistakes everyone makes [Core]

::: mistake Counting elements in place of bytes
```c file=elements.c broken
#include <stdio.h>

void clear(void *data, size_t size)
{
    unsigned char *p = data;

    for (size_t i = 0; i < size; i++) {
        p[i] = 0;
    }
}

int main(void)
{
    int list[4] = {1, 2, 3, 4};

    clear(list, 4);
    printf("%d %d %d %d\n", list[0], list[1], list[2], list[3]);
    return 0;
}
```

```output for=elements.c
0 2 3 4
```

**What you see:** only the first element is 0.

**Why:** the function wants to know the number of *bytes*. 4 bytes are a single `int`.

**Fixed:** `clear(list, sizeof list);`

**How to avoid it:** as soon as a `void *` is involved, the size is in bytes, until the documentation says something else.
:::

Some shorter ones:

- **`void *` everywhere "because it is so flexible".** You give up all help of the compiler. If only `int`s can come, write `int *`.
- **Handing over `p` in place of `&p`.** With `swap_any(t1, t2, ...)` and texts, the *letters* would be exchanged, and with literals, that is a crash. You want to exchange the pointers, so you need their addresses.
- **A cast that is not needed.** `int *p = (int *)v;` with a `void *v` is allowed but superfluous in C. In C++, on the other hand, it is necessary.
- **The context no longer exists.** If the callback is called *later*, a local variable as context may already be gone. So it is with the sensors above: `sensor_start` returns at once, and the callback comes a moment later. If `kitchen` were a local variable of a function that has ended by then, the address would be dangling. Make it `static`.

::: wondering
**Does `void *` have anything to do with `void f(void)`?** Only the word. In 1989, one needed a type for "pointer to anything" and did not want to introduce a new keyword. Before that, one used `char *` for it.

**How do other languages do this?** With *generics* or *templates*: one writes the function once, with a gap for the type, and the compiler fills it in, with full checking. C has only a small tool of this kind, `_Generic`, in [Part 13](13-05-compatible-types-and-generic.md).

**Can a `void *` point to a function, too?** Not in standard C. Functions and data may lie in quite different kinds of memory.
:::

::: tip Convert at once, and in the first line
The first line of a function with a `void *` parameter should turn it into a pointer with a type and give it a good name: `const int *limit = context;`. After that, forget the `void *`. If you do this always, there is exactly one place in which the type could be wrong.
:::

::: bug-story Half an address
A Windows program can store an address together with a window, and fetch it again later. For both, Windows has functions. Around 2013, a company complained to Microsoft: on the 64-bit version of Windows 8, they got damaged addresses back, and their program crashed.

Raymond Chen, an engineer at Microsoft, looked at the company's source code. This is what he found:

1. On older systems, an address had 32 bits, and one could store it in a whole number of 32 bits. On the new system, an address has 64 bits. If it is stored in 32 bits, half of it is cut off.
2. The makers of Windows had known that this would happen. When you store the address, you use a constant that says to which place it should go. For 64 bits, they gave this constant a new name and removed the old one, on purpose. So old programs could *not be compiled*, and the programmers would have to stop and think.
3. The programmers of the company got the error message. They replaced the old name by the new one everywhere.
4. But in the same line, where the address was stored, there was also a cast that turned it into a 32-bit number. They left it as it was. A cast says to the compiler: "I want this, do not warn me." So it was silent, and half of each address was cut off. Windows gave back exactly what it had got: half an address.

An error message is a question. If you only make it disappear, you have not answered it.
:::

## Addresses as numbers [Deeper]

Sometimes you want to calculate with an address as a *number*, for example to find out whether it is divisible by 8. For this, there is the type `uintptr_t` from `stdint.h`. It is a whole number that is large enough for every address:

```c file=as-number.c
#include <stdint.h>
#include <stdio.h>

int main(void)
{
    double d = 0.0;
    uintptr_t address = (uintptr_t)&d;
    double *back = (double *)address;

    printf("divisible by 8: %d\n", address % 8 == 0);
    printf("the same place: %d\n", back == &d);
    return 0;
}
```

```output for=as-number.c
divisible by 8: 1
the same place: 1
```

Never use `int` or `long` for this. On a 64-bit PC, an `int` is too small, and on Windows, so is a `long`.

On chips, one constantly does the opposite: a number from the manual is turned into an address, as in the line for the lamp in [the first chapter of this part](06-01-addresses-and-pointers.md). Calculating with it, for example `address + 4`, counts in *bytes*, because it is only a number. If you turn it back into a pointer and add 1, it counts in elements again.

## Where an address comes from [Expert]

::: under-the-hood An address is more than a number
Is an address simply a number? For the processor, yes. For the compiler, no. Imagine two variables `a` and `b` that happen to lie next to each other. Then `&a + 1` and `&b` are the same number. May you change `b` through the pointer `&a + 1`?

No. The compiler remembers from which object a pointer was formed. This is called its **provenance**. A pointer that was formed from `a` may only be used for `a`, whatever number is in it. With this knowledge, the compiler can be sure that `b` stays the same while something is written through a pointer to `a`, and it need not read `b` again.

For a long time, the C standard had only hinted at this. There is now an additional document to the standard (TS 6010), which describes the rules exactly. In daily work, one rule is enough: form each pointer from the object that you want to reach, and do not calculate from one object to another one.
:::

More details:

- Each pointer to data can be converted to `void *` and back without loss. The standard does not guarantee this for pointers to functions.
- The conversion of a pointer to a pointer of another data type is itself undefined if the address does not fit the type (as with the `int` and the number 4 above), even if nobody uses the star.
- `uintptr_t` is optional in the standard, but all common systems have it. What the number looks like is implementation-defined.
- There are no variables of the type `void`, and no arrays of it, because it has no size.
- As an extension, GCC treats `void` as if it had the size 1. That is why `p + 1` and `sizeof *p` only give a warning there (`-Wpointer-arith`, contained in `-Wpedantic`).

## Exercises [Core]

Save your answers in `my-work/06-09/`, and check them from there with
`python3 ../../tools/try.py 06-09 1`.

::: exercise 1 Predict, then change
What does this program print? (The lowest byte of an `int` comes first here.)

```c file=ex1-start.c
#include <stdio.h>

void change(void *p, size_t size)
{
    unsigned char *b = p;

    for (size_t i = 0; i < size; i++) {
        b[i] = (unsigned char)(b[i] + 1);
    }
}

int main(void)
{
    char text[] = "HAL";
    int number = 5;

    change(text, 3);
    change(&number, 1);
    printf("%s %d\n", text, number);
    return 0;
}
```

```output for=ex1-start.c predict
IBM 6
```

Save it as `ex1.c`, and change only the second call, so that `number` stays 5.

::: hint
Which letter comes after H in the alphabet? And why does the 3 not touch the end mark?
:::

::: hint
How many bytes must the function change so that nothing happens?
:::

::: solution
```c file=ex1.c
#include <stdio.h>

void change(void *p, size_t size)
{
    unsigned char *b = p;

    for (size_t i = 0; i < size; i++) {
        b[i] = (unsigned char)(b[i] + 1);
    }
}

int main(void)
{
    char text[] = "HAL";
    int number = 5;

    change(text, 3);
    change(&number, 0);
    printf("%s %d\n", text, number);
    return 0;
}
```

```output for=ex1.c
IBM 5
```

HAL is the computer in the film "2001: A Space Odyssey". The author of the book always said that it was a coincidence.
:::
:::

::: exercise 2 Complete the comparison
`same_bytes` should say whether two areas of memory contain the same bytes. Save the program as `ex2.c` and complete the function.

```c file=ex2-starter.c starter
#include <assert.h>
#include <stdbool.h>
#include <stdio.h>

bool same_bytes(const void *a, const void *b, size_t size)
{
    return false;
}

int main(void)
{
    int x[3] = {1, 2, 3};
    int y[3] = {1, 2, 3};
    int z[3] = {1, 2, 4};
    char s[] = "abcdef";

    assert(same_bytes(x, y, sizeof x));
    assert(!same_bytes(x, z, sizeof x));
    assert(same_bytes(x, z, 2 * sizeof x[0]));
    assert(same_bytes(s, "abcxyz", 3));
    assert(same_bytes(x, z, 0));
    printf("All tests passed.\n");
    return 0;
}
```

::: hint
The first two lines turn the parameters into pointers to `const unsigned char`.
:::

::: hint
It is the pattern of a search: as soon as one byte is different, the answer is `false`. Only after the loop do you know `true`.
:::

::: solution
```c file=ex2.c
#include <assert.h>
#include <stdbool.h>
#include <stdio.h>

bool same_bytes(const void *a, const void *b, size_t size)
{
    const unsigned char *x = a;
    const unsigned char *y = b;

    for (size_t i = 0; i < size; i++) {
        if (x[i] != y[i]) {
            return false;
        }
    }
    return true;
}

int main(void)
{
    int x[3] = {1, 2, 3};
    int y[3] = {1, 2, 3};
    int z[3] = {1, 2, 4};
    char s[] = "abcdef";

    assert(same_bytes(x, y, sizeof x));
    assert(!same_bytes(x, z, sizeof x));
    assert(same_bytes(x, z, 2 * sizeof x[0]));
    assert(same_bytes(s, "abcxyz", 3));
    assert(same_bytes(x, z, 0));
    printf("All tests passed.\n");
    return 0;
}
```

```output for=ex2.c
All tests passed.
```

With this function, the game console from [Strings by hand](05-06-strings-by-hand.md) would have been safe.
:::
:::

::: exercise 3 Repair the sum
`for_each` calls a function for each element. With it, the program should calculate the sum of the list and print `sum: 60`. There are three mistakes. Save it as `ex3.c`.

```c file=ex3-starter.c starter
#include <stdio.h>

typedef void (*Action)(int value, void *context);

void for_each(const int list[], size_t count, Action action, void *context)
{
    for (size_t i = 0; i < count; i++) {
        action(list[i], &context);
    }
}

void add_to_sum(int value, void *context)
{
    int sum = *(int *)context;

    sum += value;
}

int main(void)
{
    const int list[] = {10, 20, 30};
    int sum = 0;

    for_each(list, sizeof list, add_to_sum, &sum);
    printf("sum: %d\n", sum);
    return 0;
}
```

::: hint
`context` already is an address. What does `for_each` pass on?
:::

::: hint
`add_to_sum` makes a copy of the number and changes the copy. It should keep the *address* and write through it. And how many elements does the list have?
:::

::: solution
```c file=ex3.c
#include <stdio.h>

typedef void (*Action)(int value, void *context);

void for_each(const int list[], size_t count, Action action, void *context)
{
    for (size_t i = 0; i < count; i++) {
        action(list[i], context);
    }
}

void add_to_sum(int value, void *context)
{
    int *sum = context;

    *sum += value;
}

int main(void)
{
    const int list[] = {10, 20, 30};
    int sum = 0;

    for_each(list, sizeof list / sizeof list[0], add_to_sum, &sum);
    printf("sum: %d\n", sum);
    return 0;
}
```

```output for=ex3.c
sum: 60
```
:::
:::

::: exercise 4 From an empty file
Write a function `void reverse_any(void *data, size_t count, size_t size)` that turns an array of *any* type round, so that the last element comes first. `count` is the number of elements, and `size` is the size of one of them in bytes. Use `swap_any` from the beginning of this chapter.

Test it with the arrays `{1, 2, 3, 4, 5}`, `{1.5, 2.5, 3.5, 4.5}` and `{"one", "two", "three"}` (of the type `const char *`), and print each one:

```
5 4 3 2 1
4.5 3.5 2.5 1.5
three two one
```

Save it as `ex4.c`. Spaces at the end of a line do not matter.

::: hint
Where does element number `i` lie? With an `unsigned char *p`, it is `p + i * size`.
:::

::: hint
Two indexes move towards each other, as in all functions for turning round. The compiler no longer multiplies by the size, so you have to do it yourself.
:::

::: solution
```c file=ex4.c
#include <stdio.h>

void swap_any(void *a, void *b, size_t size)
{
    unsigned char *x = a;
    unsigned char *y = b;

    for (size_t i = 0; i < size; i++) {
        unsigned char kept = x[i];

        x[i] = y[i];
        y[i] = kept;
    }
}

void reverse_any(void *data, size_t count, size_t size)
{
    unsigned char *p = data;

    for (size_t i = 0; i < count / 2; i++) {
        swap_any(p + i * size, p + (count - 1 - i) * size, size);
    }
}

int main(void)
{
    int whole[] = {1, 2, 3, 4, 5};
    double decimal[] = {1.5, 2.5, 3.5, 4.5};
    const char *texts[] = {"one", "two", "three"};

    reverse_any(whole, 5, sizeof whole[0]);
    reverse_any(decimal, 4, sizeof decimal[0]);
    reverse_any(texts, 3, sizeof texts[0]);

    for (int i = 0; i < 5; i++) {
        printf("%d ", whole[i]);
    }
    printf("\n");
    for (int i = 0; i < 4; i++) {
        printf("%.1f ", decimal[i]);
    }
    printf("\n");
    for (int i = 0; i < 3; i++) {
        printf("%s ", texts[i]);
    }
    printf("\n");
    return 0;
}
```

```output for=ex4.c
5 4 3 2 1
4.5 3.5 2.5 1.5
three two one
```
:::
:::

::: challenge 5 Sorting anything
Now everything comes together. Write

`void sort_any(void *data, size_t count, size_t size, int (*compare)(const void *, const void *))`

It sorts an array of any type. `compare` gets the *addresses* of two elements, and hands back a number below 0 if the first one comes first, 0 if they are equal, and above 0 otherwise.

Write two comparison functions: one for `double`, and one for texts. (For the texts, use the loop from `compare_texts` in [Strings by hand](05-06-strings-by-hand.md).) Watch out with the texts: the elements are of the type `const char *`, and the function gets the address of such an element. How many stars does that make?

Sort `{2.5, -1.0, 9.75, 0.0}` and `{"pear", "fig", "apple"}`:

```
-1.00 0.00 2.50 9.75
apple fig pear
```

::: hint
Selection sort, as always. Element number `i` lies at `p + i * size`, and the comparison is `compare(p + k * size, p + first * size) < 0`.
:::

::: hint
In the comparison for texts: `const char *const *x = a;` and then `*x` is the text. For `double`s, never hand back the difference as an `int`: 0.5 would become 0.
:::

::: solution
```c file=ex5.c
#include <stdio.h>

void swap_any(void *a, void *b, size_t size)
{
    unsigned char *x = a;
    unsigned char *y = b;

    for (size_t i = 0; i < size; i++) {
        unsigned char kept = x[i];

        x[i] = y[i];
        y[i] = kept;
    }
}

void sort_any(void *data, size_t count, size_t size,
              int (*compare)(const void *, const void *))
{
    unsigned char *p = data;

    for (size_t i = 0; i < count; i++) {
        size_t first = i;

        for (size_t k = i + 1; k < count; k++) {
            if (compare(p + k * size, p + first * size) < 0) {
                first = k;
            }
        }
        if (first != i) {
            swap_any(p + i * size, p + first * size, size);
        }
    }
}

int compare_doubles(const void *a, const void *b)
{
    const double *x = a;
    const double *y = b;

    return (*x > *y) - (*x < *y);
}

int compare_texts(const void *a, const void *b)
{
    const char *const *x = a;
    const char *const *y = b;
    const char *s = *x;
    const char *t = *y;

    while (*s != '\0' && *s == *t) {
        s++;
        t++;
    }
    return (unsigned char)*s - (unsigned char)*t;
}

int main(void)
{
    double numbers[] = {2.5, -1.0, 9.75, 0.0};
    const char *fruit[] = {"pear", "fig", "apple"};

    sort_any(numbers, 4, sizeof numbers[0], compare_doubles);
    sort_any(fruit, 3, sizeof fruit[0], compare_texts);

    for (int i = 0; i < 4; i++) {
        printf("%.2f ", numbers[i]);
    }
    printf("\n");
    for (int i = 0; i < 3; i++) {
        printf("%s ", fruit[i]);
    }
    printf("\n");
    return 0;
}
```

```output for=ex5.c
-1.00 0.00 2.50 9.75
apple fig pear
```

You have just written the function `qsort` of the standard library. It has exactly the same four parameters, only that it is faster. `(*x > *y) - (*x < *y)` is a common trick: it gives 1, 0 or -1.
:::
:::

## Quiz [Core]

```quiz
Q: What can you *not* do with a `void *`?
- [x] Read with a star what lies there :: Yes. The type is unknown, so nobody knows how many bytes there are and what they mean.
- [ ] Store the address of a `double` in it :: This is exactly what it is for.
- [ ] Compare it with `NULL` :: This is allowed.
why: First turn it into a pointer with a type.

Q: A function has the parameters `void *data, size_t size`. The array is `double d[10]`. What do you hand over?
- [x] `d, sizeof d` :: Yes, 80 bytes.
- [ ] `&d[0], 10` :: This would be 10 *bytes*.
- [ ] `*d, sizeof d` :: `*d` is a number, and not an address.
why: With `void *`, the size is in bytes.

Q: What is the `void *context` in a callback good for?
- [ ] For the result of the callback :: It *can* be used for that, but this is not the main idea.
- [ ] It makes the call faster :: It has nothing to do with speed.
- [x] So that the caller can hand over any additional information to its own callback :: Yes. The function in the middle only passes the address on.
why: The one who sets up the callback and the callback itself agree on what lies there.

Q: Which type is right if you need an address as a number?
- [ ] `int` :: Too small on a 64-bit PC.
- [x] `uintptr_t` :: Yes. It is large enough for every address.
- [ ] `double` :: It is not a whole number, and it has only 53 binary digits.
why: The type was made for exactly this purpose.
```

## Summary [Core]

::: summary
- A `void *` is an address without a type. It takes the address of any data, and gives it back.
- With a star or with `+`, it cannot be used. First convert it.
- Functions for any data get `void *` and the size in *bytes*, and work with `unsigned char *`.
- A callback gets its additional information through a `void *context`.
- The compiler does not check whether you convert it back to the right type.

| To do this | Write this |
|---|---|
| parameters for any data | `void *data, size_t size` (with `const` if you only read) |
| look at bytes | `const unsigned char *p = data;` |
| element number i | `p + i * size` |
| context of a callback | `const int *limit = context;` |
| address as a number | `uintptr_t n = (uintptr_t)p;` |
:::

You have now built nearly everything by hand: measuring, copying, comparing, sorting. That was on purpose. From the next chapter on, you may use the tools that the library has had all the time, and you will see at once which of them are good and which are dangerous.
