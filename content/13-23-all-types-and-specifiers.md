# All types and specifiers

Around the year 2000, the developers of Windows prepared a version for processors with 64 bits. Addresses had to become larger, from 4 bytes to 8. But what about the whole number types? On Unix systems, people had decided that `long` should grow, too, from 32 bits to 64. Should Windows do the same?

They looked at what already existed, for example at pictures. A picture file of the type BMP begins with a small description: how wide, how high, how many colours. Windows programs read this description directly into a structure. Its members for width and height have the type `LONG`, which is another name for `long`. In all the millions of files on people's disks, each of them has 4 bytes. If `long` had become 8 bytes large, the structure would no longer have fitted the files. A program compiled for 64 bits would have read nonsense from every existing picture.

This was one of the reasons why `long` stayed at 32 bits on Windows, and it is still so today. (In January 2005, Raymond Chen, a developer at Microsoft, explained the decision with this example.) For you, it means: the same line, `long x;`, makes a variable with 8 bytes on Linux, and with 4 bytes on Windows.

So whoever reads or writes a declaration has to know what each word in it promises, and what it does *not* promise. You have met all these words, one by one, from Part 2 to the last chapter. Here they stand together for the first time.

::: goals
- Take every declaration apart into its four parts
- Find the right type for a purpose, and know its size on three systems
- Name all storage-class specifiers, and say which ones may stand together
- Name the four qualifiers, and put them in the right place beside a `*`
:::

(If you came here directly from the firmware route: some words in the tables belong to chapters that you have not read, for example about threads. The links lead there. You can pass over them.)

## The four parts of a declaration [Core]

Take a line as it could stand in the software of a device:

```c
static const volatile uint32_t *const status = &registers[2];
```

It looks frightening, but it consists of only four parts, and people nearly always write them in this order:

```layers alt="The declaration in four parts. Storage class: static. Qualifiers: const volatile. Type: uint32_t. Declarator: star const status."
`static` | `const volatile` | `uint32_t` | `*const status`
storage class | qualifiers | type | declarator
how long, and seen by whom? | what may be done with it? | what kind of value? | the name, with `*`, `[]`, `()`
```

- The **storage class** belongs to the *variable*. At most one word, with few exceptions. (Here: it lives as long as the program, and only this file knows it.)
- The **qualifiers** give the type a further property. As many as you like. (Here, they belong to the number in the register: the program must not write to it, and each access must really take place.)
- The **type** says how the bits are to be understood.
- The **declarator** is the name, together with the signs that say "pointer to", "array of" or "function". You learned to read it from the inside outwards in [Reading declarations](06-07-reading-declarations.md). A pointer can have qualifiers of its own, and they stand here, behind the star. (Here: `status` is a pointer, and it always points to the same place.)

All together: `status` is a pointer that always points to the same place. There lies a 32-bit number that the hardware can change, and that we may only read. And no other file sees the name `status`.

Strictly speaking, C allows the first three parts in any order. `int const static x = 1;` is correct. But everybody writes the storage class first, and GCC reminds you of it with `-Wextra`: `'static' is not at beginning of declaration`.

::: mental-model The label on a jar
In a laboratory, there are jars, and each one has a label. It says what is in it (the type). It says how one must handle it: "do not open", "can change by itself" (the qualifiers). And it says how long the jar is kept, and who has a key to the cupboard (the storage class). These are three different questions. An answer to one of them says nothing about the others.

**Where this breaks down:** one jar has one label. But a pointer is a jar that contains the *place* of another jar. So there are two contents, and each can be protected on its own: `const int *p` protects the other jar, and `int *const p` the pointer itself.
:::

## All types [Core]

All types of C can be put into a few groups:

```flow tree alt="All types. First: void, no value at all. Second: numbers, which are whole numbers (bool, char, short, int, long, long long, enum), or numbers with a point (float, double, long double). Third: types that are built from others: pointer, array, struct, union, function."
All types -> `void`: no value at all
All types -> Numbers -> Whole numbers -> `bool`, `char`, `short`, `int`, `long`, `long long`, `enum`
Numbers -> With a point -> `float`, `double`, `long double`
All types -> Built from other types -> pointer, array, `struct`, `union`, function
```

### Whole numbers

These are the sizes in *bytes* on three systems:

| Type | The standard promises at least | Linux, 64 bit | Windows, 64 bit | Cortex-M |
|---|---|---|---|---|
| `bool` | room for 0 and 1 | 1 | 1 | 1 |
| `char`, `signed char`, `unsigned char` | 1 | 1 | 1 | 1 |
| `short`, `unsigned short` | 2 | 2 | 2 | 2 |
| `int`, `unsigned int` | 2 | 4 | 4 | 4 |
| `long`, `unsigned long` | 4 | **8** | **4** | **4** |
| `long long`, `unsigned long long` | 8 | 8 | 8 | 8 |
| a pointer | | 8 | 8 | 4 |

Look at `long` and at the pointer. These are the only differences between the three systems, and they have names. **LP64** means that `long` and pointers have 64 bits, as on Linux and macOS. **LLP64** means that only `long long` and pointers have them, as on Windows. **ILP32** means that `int`, `long` and pointers have 32 bits, as on the Cortex-M. Such an agreement is called a **data model**.

You find the largest and smallest values by the size:

| Bytes | Signed | Unsigned |
|---|---|---|
| 1 | -128 to 127 | 0 to 255 |
| 2 | -32,768 to 32,767 | 0 to 65,535 |
| 4 | -2,147,483,648 to 2,147,483,647 | 0 to 4,294,967,295 |
| 8 | about -9.2 x 10^18 to 9.2 x 10^18 | 0 to about 1.8 x 10^19 |

The names of the limits and the letters for `printf` are in [Integer types and limits](04-06-integer-types-and-limits.md). In C23, there is also `_BitInt(N)`, with exactly N bits. It is described in [C23 types](13-19-c23-types.md).

### Numbers with a point

| Type | Bytes on Linux (PC) | Bytes on a Cortex-M | Reliable digits | More about it |
|---|---|---|---|---|
| `float` | 4 | 4 | about 7 | [04-13](04-13-how-floating-point-works.md) |
| `double` | 8 | 8 | about 15 | [04-13](04-13-how-floating-point-works.md) |
| `long double` | 16 (10 of them used) | 8 | about 18 on Linux | [04-13](04-13-how-floating-point-works.md) |
| `double complex` and its two siblings | twice the size | twice the size | like the parts | [10-11](10-11-rare-numeric-headers.md) |
| `_Decimal64` and its two siblings | 8 (optional, C23) | missing | 16 decimal ones | [13-19](13-19-c23-types.md) |

On Windows, `float` and `double` are the same as on Linux. A `long double` has 8 bytes there with Microsoft's compiler, just like a `double`.

### Names from the library

The headers define many further names. Nearly all of them are not new types. They are other names for a type that you already know, and the library chooses the right one for each system. They say what a number is *for*:

| Name | For | Header | `printf` |
|---|---|---|---|
| `size_t` | sizes and indices | `stddef.h` | `%zu` |
| `ptrdiff_t` | the distance between two pointers | `stddef.h` | `%td` |
| `int8_t` to `uint64_t` | an exact number of bits | `stdint.h`, and `inttypes.h` for printing | `PRId8` to `PRIu64` |
| `int_least16_t`, `int_fast16_t` ... | at least so many bits | `stdint.h` | `PRIdLEAST16`, `PRIdFAST16` |
| `intptr_t`, `uintptr_t` | an address as a number | `stdint.h` | `PRIdPTR`, `PRIuPTR` |
| `intmax_t`, `uintmax_t` | the largest whole number | `stdint.h` | `%jd`, `%ju` |
| `time_t`, `clock_t` | moments and times | `time.h` | convert first |
| `wchar_t`, `wint_t` | wide characters | `wchar.h` | `%lc` for a `wint_t` |
| `char16_t`, `char32_t`, `char8_t` (C23) | characters of Unicode | `uchar.h` | - |
| `sig_atomic_t` | a note from a signal handler | `signal.h` | convert first |

What is behind such a name on *your* system? `_Generic` can tell you:

```c file=behind.c
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <time.h>
#include <wchar.h>

#define NAME_OF(x) _Generic((x),                    \
        int: "int",                                 \
        unsigned int: "unsigned int",               \
        long: "long",                               \
        unsigned long: "unsigned long",             \
        long long: "long long",                     \
        unsigned long long: "unsigned long long",   \
        default: "something else")

#define SHOW(type) \
    printf("%-10s is %-14s %zu bytes\n", #type, NAME_OF((type)0), sizeof(type))

int main(void)
{
    SHOW(size_t);
    SHOW(ptrdiff_t);
    SHOW(int32_t);
    SHOW(int64_t);
    SHOW(time_t);
    SHOW(wchar_t);
    return 0;
}
```

```output for=behind.c
size_t     is unsigned long  8 bytes
ptrdiff_t  is long           8 bytes
int32_t    is int            4 bytes
int64_t    is long           8 bytes
time_t     is long           8 bytes
wchar_t    is int            4 bytes
```

(`#type` turns the argument into a text, and `%-10s` fills up with spaces to 10 places.) On Windows, the same program would print other names. `size_t`, for example, is an `unsigned long long` there. That is why you should use these names, and never write what is behind them.

There are also a few library types whose content is hidden on purpose: `FILE`, `va_list`, `jmp_buf`, `mtx_t`. You only hand them to the functions of the library, and do not look inside.

```quiz
Q: A program stores the number of bytes in a file. It should work on Linux and on Windows, also with files of 5 billion bytes. Which type does *not* fit?
- [x] `long` :: Yes. On Windows, it has only 32 bits, so it ends at about 2.1 billion.
- [ ] `long long` :: It has at least 64 bits everywhere.
- [ ] `uint64_t` :: It has exactly 64 bits everywhere.
why: `long` is the one type whose size differs between today's large systems.
```

## Storage-class specifiers [Core]

A storage-class specifier answers two questions: how long does the thing live, and which parts of the program see its name?

| Word | In a function | Outside of functions | For a parameter |
|---|---|---|---|
| none | lives until the block ends | lives as long as the program, all files can see it | the normal case |
| `static` | lives as long as the program, seen only in the block | lives as long as the program, seen only by this file | not allowed |
| `extern` | defined elsewhere | defined elsewhere | not allowed |
| `register` | like none, but no `&` | not allowed | allowed |
| `auto` | like none | not allowed | not allowed |
| `_Thread_local`, in C23 also `thread_local` | only together with `static` or `extern` | one for each thread | not allowed |
| `typedef` | makes a name for a type, not a variable | the same | not allowed |
| `constexpr` (C23) | a constant, known while compiling | the same, seen only by this file | not allowed |

You find the explanations in [Storage durations](04-15-storage-durations.md), [Sharing names between files](09-09-sharing-names-between-files.md), [Clean initialising and names](08-03-clean-initialising-and-names.md), [Threads working together](13-12-threads-working-together.md) and [C23 types](13-19-c23-types.md). There, you also find that `auto` without a type has a second meaning in C23.

The word `static` has two meanings, and beginners often mix them up. In a function, it changes the *lifetime*. Outside, the variable would live as long as the program anyway, and `static` changes *who sees it*.

### Which ones may stand together?

The rule is short: **one storage class at most.** Here is what GCC says to two of them:

```c file=two-classes.c should-fail
static extern int total;

int main(void)
{
    return total;
}
```

```output for=two-classes.c tool=compiler
two-classes.c:1:1: error: multiple storage classes in declaration specifiers
    1 | static extern int total;
      | ^~~~~~
```

There are only a few exceptions:

| Together | Allowed? | Meaning |
|---|---|---|
| `static _Thread_local` | yes | one for each thread, seen only here |
| `extern _Thread_local` | yes | one for each thread, defined elsewhere |
| `static constexpr` (C23) | yes | in a function: the constant is stored only once for the whole program, and not anew in each call |
| every other pair | no | `multiple storage classes`, or a similar message |

A *function* can only be `static` or `extern`, and without a word it is `extern`. `inline` and `_Noreturn` do not belong to the storage classes. They say something about the function itself, so `static inline int f(void)` is not a contradiction to the rule.

## Type qualifiers [Core]

There are exactly four:

| Word | It says | For | More about it |
|---|---|---|---|
| `const` | through this name, nobody writes | all types | [06-05](06-05-const-correctness.md) |
| `volatile` | each access must really take place | all types | [13-07](13-07-volatile.md) |
| `restrict` | as long as this pointer is used, no other way leads to these data | only pointers | [13-08](13-08-restrict-and-inline-rules.md) |
| `_Atomic` | each access is indivisible, also between threads | not for arrays and functions | [13-13](13-13-atomics.md) |

(`_Atomic` can also be written with brackets, `_Atomic(int)`. The names `atomic_int` and so on come from `<stdatomic.h>` and mean the same.)

Each one makes *one* promise. Confusing them is dangerous:

| You need | Does `const` help? | Does `volatile` help? | Does `_Atomic` help? |
|---|---|---|---|
| protection against writing by mistake | **yes** | no | no |
| reading a register of the hardware each time | no | **yes** | no |
| a counter for two threads | no | no | **yes** |

### Left or right of the star?

With pointers, the *place* of a qualifier decides what it belongs to. The star divides the declaration, and the rule is: **a qualifier to the *left* of the star belongs to what the pointer points to. A qualifier to the *right* of the star belongs to the pointer itself.**

| Declaration | The pointer | What it points to |
|---|---|---|
| `int *p` | may be changed | may be changed |
| `const int *p` | may be changed | **only reading** |
| `int const *p` | the same as the line above | |
| `int *const p` | **always points to the same place** | may be changed |
| `const int *const p` | **always the same place** | **only reading** |

The same holds for `volatile`. For hardware, `volatile` must almost always stand to the *left* of the star, because the register is volatile and not your pointer. `restrict` is always to the *right* of a star, because it says something about the pointer.

The compiler watches over it:

```c file=star.c should-fail
int main(void)
{
    int a = 1;
    int b = 2;
    const int *looks = &a;
    int *const fixed = &a;

    looks = &b;
    *fixed = 5;
    *looks = 7;
    fixed = &b;
    return a + b;
}
```

```output for=star.c tool=compiler
star.c: In function ‘main’:
star.c:10:12: error: assignment of read-only location ‘*looks’
   10 |     *looks = 7;
      |            ^
star.c:11:11: error: assignment of read-only variable ‘fixed’
   11 |     fixed = &b;
      |           ^
```

Four assignments, and two errors. `looks` may point to something else, but must not write. `fixed` may write, but must not point to something else.

### Qualifiers together

Several qualifiers may stand together, as long as each one fits the type (`restrict` only for a pointer, for example). They also go with every storage class, except `constexpr`, which allows no `volatile`, `restrict` or `_Atomic`. These combinations have a purpose, and you will see them again and again:

| Declaration | Where one finds it |
|---|---|
| `static const uint8_t font[] = {...};` | a table. On a chip, it stays in flash and needs no RAM. |
| `static const char *const names[] = {...};` | a list of fixed texts: neither the texts nor the list can be changed |
| `const volatile uint32_t *status` | a register that one may only read |
| `volatile uint32_t *const port = ...;` | a register at a fixed address |
| `static volatile sig_atomic_t stop;` | a note from a signal handler |
| `static atomic_int count;` | a counter for several threads |
| `void mix(float *restrict out, const float *restrict in)` | two arrays that do not overlap, and one of them is only read |
| `static _Thread_local char text[40];` | a buffer of its own for each thread |

::: in-firmware Why const saves memory
`uint8_t font[2000]` with start values needs its place twice on a chip: 2000 bytes in flash for the start values, and 2000 bytes in RAM, into which they are copied before `main`. With `static const`, the second copy is missing. Many small chips have ten times as much flash as RAM. So one forgotten `const` can be the reason that a program does not fit.
:::

## Mistakes everyone makes [Core]

::: mistake Believing that volatile makes something safe for threads
```c
static volatile int count;      /* BROKEN for threads - do not copy */
```

**What you see:** two threads count to a million each, and the result is less than two million, a different one each time.

**Why:** `volatile` makes each access take place. But `count++` consists of three steps, and another thread can come in between.

**The fixed version:** `static atomic_int count;`

**How to avoid it:** do not think "special variable, so `volatile`". Ask which of the four promises you need.
:::

::: mistake Defining a variable in a header
```c
int total = 0;                  /* in a header: BROKEN - do not copy */
```

**What you see:** `multiple definition of 'total'` from the linker, as soon as two files include the header. If somebody then writes `static` in front of it, the message is gone. But now each file has its *own* `total`, and one file does not see what the other one adds.

**The fixed version:** `extern int total;` in the header, and `int total = 0;` in exactly one `.c` file.

**How to avoid it:** a header *announces*. So a variable in a header has the word `extern`, or it is a constant with `static const`.
:::

Some shorter ones:

- **`long float` or `signed double`.** These do not exist. `long` stands alone, twice, or with `int` or `double`. `signed` and `unsigned` only go with whole numbers.
- **`unsigned x = -1;`** is allowed, and gives the largest value.
- **`const` for a result, `const int f(void)`.** It has no effect, because the result is a copy. `-Wextra` reports it. `const char *f(void)` is something different and makes sense: there, the text is protected.
- **`char` for small numbers.** Whether it can be negative depends on the system. Take `int8_t` or `uint8_t`.
- **`typedef int *number_ptr; const number_ptr p;`** Here the *pointer* is constant, and not the `int`. A `typedef` is not replaced like a text. That is one reason for not hiding a `*` in a `typedef`.

::: tip In which order should I choose?
First the type: what is the largest value, and is the exact size important? Then the storage class: who needs to see it, and how long? Let as few parts of the program as possible see the name: first only a block, then a file, and only if nothing else is enough, the whole program. And last the qualifiers: `const` for everything that does not change, the others only for a reason that you can name.
:::

::: wondering
**Do I have to know all of this by heart?** No. In daily work, a dozen types and `static`, `extern` and `const` are enough. This chapter is for coming back to it.

**Why is `typedef` a storage class? It stores nothing.** Only because of the way in which one writes it. It stands at the same place in a declaration, and it cannot be combined with the others. So the authors of the standard put it into this group.

**Is `int` always the fastest type?** Mostly. It is meant to be the natural size for the processor. On 64-bit systems, it stayed at 32 bits, and that is fast there as well.
:::

## Further words in a declaration [Deeper]

Three more words can stand at the beginning of a declaration, beside the storage class. They are neither storage classes nor qualifiers:

| Word | Says | More about it |
|---|---|---|
| `inline` | this function may be inserted at the call | [09-06](09-06-inline-functions.md), [13-08](13-08-restrict-and-inline-rules.md) |
| `_Noreturn` | this function never comes back | [04-04](04-04-small-functions-and-assert.md), and `[[noreturn]]` in [13-20](13-20-c23-attributes-and-preprocessor.md) |
| `_Alignas(16)` | place it at an address that is divisible by 16 | [07-07](07-07-alignment.md) |

And in one place, `static` and the qualifiers have a third meaning: in the square brackets of a *parameter*. `void f(int a[static 10])` promises that the caller hands over at least 10 elements. A parameter `int a[]` is really a pointer, as you know. With `int a[const]`, this pointer is constant, so `a++` is not allowed in the function. You met the first one in [Arrays versus pointers](06-04-arrays-versus-pointers.md).

In C23, a storage class may also stand in a compound literal: `(static struct point){1, 2}` lives as long as the program, although it stands in a function.

## The exact rules [Expert]

- The words before the declarator are called *declaration specifiers*. They hold for all names of the line, and the declarator only for one: in `const int *p, n = 1;`, `n` is a `const int` and not a pointer.
- `extern` for a name that was already declared as `static` in the same file keeps the internal linkage. The other way round, first `extern` and then `static`, the behaviour is undefined, and GCC reports an error.
- `auto`, `register` and `_Thread_local` do not go with functions. In a block, a function declaration may only have `extern`.
- The same qualifier twice counts once. GCC warns if it is visible in the text.
- A qualifier in front of an *array* belongs to its elements. Up to C17, the array itself was not qualified, and in C23, both are.
- Qualifiers in a parameter do not belong to the type of the function: `void f(int);` and `void f(const int n) { ... }` fit together.
- Changing an object that was *defined* with `const` is undefined behaviour, also through a pointer with a cast. If only the pointer has the `const`, and not the object, it is allowed.
- `_Atomic int` and `int` may have different sizes and alignments. So they are not two versions of one type, unlike `const int` and `int`, which are stored in the same way.
- `char`, `signed char` and `unsigned char` are three different types, although `char` behaves like one of the two others.

## Exercises [Core]

Save your answers in `my-work/13-23/`, and check them from there with
`python3 ../../tools/try.py 13-23 1`.

::: exercise 1 Predict, then keep the count
What does this program print?

```c file=ex1-start.c
#include <stdio.h>

static int ticket(void)
{
    static int first = 10;
    int second = 10;

    first++;
    second++;
    return first + second;
}

int main(void)
{
    ticket();
    ticket();
    printf("%d\n", ticket());
    return 0;
}
```

```output for=ex1-start.c predict
24
```

Add one word, so that both variables keep their value from call to call. Then it prints 26. Save it as `ex1.c`.

::: hint
How often is `int second = 10;` carried out? And how often the line above it?
:::

::: solution
```c file=ex1.c flags="-Wshadow -Wconversion"
#include <stdio.h>

static int ticket(void)
{
    static int first = 10;
    static int second = 10;

    first++;
    second++;
    return first + second;
}

int main(void)
{
    ticket();
    ticket();
    printf("%d\n", ticket());
    return 0;
}
```

```output for=ex1.c
26
```

At the third call, `first` is 13. In the first program, `second` begins at 10 again each time, and becomes 11. So there, the result is 24.
:::
:::

::: exercise 2 Write the declarations
Complete the four declarations. The comments say what is needed. Change nothing else. Save it as `ex2.c`.

```c file=ex2-starter.c starter quiet
#include <stdint.h>
#include <stdio.h>

/* 1. Seen only in this file. A list of three texts: "off", "slow" and "fast".
      Neither the list nor the texts can be changed. */
const char *names[3];

/* This stands for the hardware. */
static uint32_t registers[4] = {0, 0, 0, 0};

/* 2. A pointer that always points to registers[1]. The hardware can change
      this register at any time, and the program may write to it. */
uint32_t *speed;

/* Returns the text for the speed, and how often it was asked. */
static const char *speed_name(int *questions)
{
    /* 3. A counter that keeps its value from call to call. */
    int asked = 0;
    /* 4. The value of registers[1] at this moment, read through speed.
          After that, this variable does not change any more. */
    uint32_t now = 0;

    asked++;
    *questions = asked;
    return now < 3 ? names[now] : "unknown";
}

int main(void)
{
    int questions = 0;

    for (uint32_t i = 0; i < 4; i++) {
        registers[1] = i;
        const char *name = speed_name(&questions);

        printf("%d: %s\n", questions, name != NULL ? name : "?");
    }
    return speed == NULL;
}
```

It should print

```
1: off
2: slow
3: fast
4: unknown
```

::: hint
In the table "Qualifiers together", there is a similar line for the first two.
:::

::: hint
For the second one: on which side of the star does `volatile` stand, and on which side `const`?
:::

::: solution
```c file=ex2.c flags="-Wshadow -Wconversion"
#include <stdint.h>
#include <stdio.h>

static const char *const names[3] = {"off", "slow", "fast"};

/* This stands for the hardware. */
static uint32_t registers[4] = {0, 0, 0, 0};

static volatile uint32_t *const speed = &registers[1];

/* Returns the text for the speed, and how often it was asked. */
static const char *speed_name(int *questions)
{
    static int asked = 0;
    const uint32_t now = *speed;

    asked++;
    *questions = asked;
    return now < 3 ? names[now] : "unknown";
}

int main(void)
{
    int questions = 0;

    for (uint32_t i = 0; i < 4; i++) {
        registers[1] = i;
        const char *name = speed_name(&questions);

        printf("%d: %s\n", questions, name != NULL ? name : "?");
    }
    return speed == NULL;
}
```

```output for=ex2.c
1: off
2: slow
3: fast
4: unknown
```

`now` is a good example of why one reads a register only once: `now < 3` and `names[now]` must use the *same* value. If `*speed` stood in both places, the hardware could change it in between, and the index would be too large.
:::
:::

::: exercise 3 Six mistakes in the declarations
This program does not compile. There are six mistakes, and all of them are in declarations. Repair them so that it prints `42 2.5 7 1 abc`. Save it as `ex3.c`.

```c file=ex3-starter.c starter
#include <stdio.h>

static extern int answer = 42;

static long float half(static int doubled)
{
    return doubled / 2.0;
}

static int length(const char restrict *text)
{
    int n = 0;

    while (text[n] != '\0') {
        n++;
    }
    return n;
}

int main(void)
{
    auto register int seven = 7;
    char *const text = "abc";

    text = length(text) == 3 ? text : "wrong";
    printf("%d %.1f %d %d %s\n", answer, half(5), seven, length("x"), text);
    return 0;
}
```

::: hint
Go from top to bottom, and let the compiler tell you about one after the other. The first function, `half`, has two mistakes in its first line.
:::

::: hint
In the last declaration of `main`, there is a word on the wrong side of the star. What should be protected, the text or the pointer?
:::

::: solution
```c file=ex3.c
#include <stdio.h>

static int answer = 42;

static double half(int doubled)
{
    return doubled / 2.0;
}

static int length(const char *restrict text)
{
    int n = 0;

    while (text[n] != '\0') {
        n++;
    }
    return n;
}

int main(void)
{
    int seven = 7;
    const char *text = "abc";

    text = length(text) == 3 ? text : "wrong";
    printf("%d %.1f %d %d %s\n", answer, half(5), seven, length("x"), text);
    return 0;
}
```

```output for=ex3.c
42 2.5 7 1 abc
```

1. `static extern`: only one storage class.
2. `long float`: does not exist. `double` is meant.
3. `static` for a parameter: not allowed.
4. `char restrict *`: `restrict` belongs to the pointer, so to the right of the star.
5. `auto register`: two storage classes again. Nobody needs either of them.
6. `char *const text`: the `const` stands on the wrong side of the star. The compiler complains only at the assignment further down, because this declaration alone is correct C. But the text should be protected, and not the pointer.
:::
:::

::: exercise 4 From an empty file
Write a program that checks the words in front of a name. `ex4.c` reads lines until the end of the input. Each line contains words with single spaces between them, and has at most 98 characters. These words are possible:

- storage classes: `static`, `extern`, `auto`, `register`, `typedef`
- qualifiers: `const`, `volatile`, `_Atomic`
- types: `void`, `char`, `short`, `int`, `long`, `signed`, `unsigned`, `float`, `double`

For a correct line, it prints the short name of the type in its usual form. For a wrong one, it prints the first of these messages that is true: `unknown word`, `two storage classes`, `no type`, `wrong type`. For the input

```
static const unsigned long int
int long unsigned
volatile signed char
static extern int
const
long float
long double
short number
unsigned
```

it prints

```
unsigned long
unsigned long
signed char
two storage classes
no type
wrong type
long double
unknown word
unsigned int
```

The usual forms are: `void`, `char`, `signed char`, `unsigned char`, `float`, `double`, `long double`, and `short`, `int`, `long`, `long long`, each also with `unsigned` in front of it. `signed` is allowed for all types of the `int` family, but is not printed: `signed short` is a `short`, and `signed` alone is an `int`. Everything else is a `wrong type`, for example `long char` or `signed double`. A qualifier may occur several times, but `static static` counts as two storage classes.

::: hint
The order does not matter. So count how often each word occurs, and look only at the numbers after that.
:::

::: hint
Treat `void`, `float` and `double` first: no other type word may stand beside them, except one `long` beside `double`. Then `char`, which may have one `signed` or `unsigned`. What is left is the family of `int`.
:::

::: hint
For the family of `int`: at most one `int`, one `short`, one of `signed` and `unsigned`, and two `long`. `short` and `long` exclude each other.
:::

::: solution
```c file=ex4.c flags="-Wshadow -Wconversion" input="static const unsigned long int\nint long unsigned\nvolatile signed char\nstatic extern int\nconst\nlong float\nlong double\nshort number\nunsigned\n"
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

enum word {
    VOID, CHAR, SHORT, INT, LONG, SIGNED, UNSIGNED, FLOAT, DOUBLE,
    TYPE_WORDS,                                 /* the number of words above */
    STATIC = TYPE_WORDS, EXTERN, AUTO, REGISTER, TYPEDEF,
    STORAGE_END,
    CONST = STORAGE_END, VOLATILE, ATOMIC,
    WORDS
};

static const char *const words[WORDS] = {
    [VOID] = "void", [CHAR] = "char", [SHORT] = "short", [INT] = "int",
    [LONG] = "long", [SIGNED] = "signed", [UNSIGNED] = "unsigned",
    [FLOAT] = "float", [DOUBLE] = "double",
    [STATIC] = "static", [EXTERN] = "extern", [AUTO] = "auto",
    [REGISTER] = "register", [TYPEDEF] = "typedef",
    [CONST] = "const", [VOLATILE] = "volatile", [ATOMIC] = "_Atomic",
};

static int find_word(const char *text)
{
    for (int i = 0; i < WORDS; i++) {
        if (strcmp(words[i], text) == 0) {
            return i;
        }
    }
    return -1;
}

static int sum(const int *n, int begin, int end)
{
    int total = 0;

    for (int i = begin; i < end; i++) {
        total += n[i];
    }
    return total;
}

/* The usual name of the type, or NULL if the words do not fit together. */
static const char *type_name(const int *n)
{
    int all = sum(n, 0, TYPE_WORDS);
    int signs = n[SIGNED] + n[UNSIGNED];
    bool positive = n[UNSIGNED] == 1;

    if (n[VOID] > 0) {
        return all == 1 ? "void" : NULL;
    }
    if (n[FLOAT] > 0) {
        return all == 1 ? "float" : NULL;
    }
    if (n[DOUBLE] > 0) {
        if (all == 2 && n[LONG] == 1) {
            return "long double";
        }
        return all == 1 ? "double" : NULL;
    }
    if (signs > 1) {
        return NULL;
    }
    if (n[CHAR] > 0) {
        if (n[CHAR] > 1 || all != 1 + signs) {
            return NULL;
        }
        return signs == 0 ? "char" : positive ? "unsigned char" : "signed char";
    }
    if (n[INT] > 1 || n[SHORT] > 1 || n[LONG] > 2 || (n[SHORT] > 0 && n[LONG] > 0)) {
        return NULL;
    }
    if (n[SHORT] == 1) {
        return positive ? "unsigned short" : "short";
    }
    if (n[LONG] == 2) {
        return positive ? "unsigned long long" : "long long";
    }
    if (n[LONG] == 1) {
        return positive ? "unsigned long" : "long";
    }
    return positive ? "unsigned int" : "int";
}

static const char *check(char *line)
{
    int n[WORDS] = {0};

    for (char *word = strtok(line, " "); word != NULL; word = strtok(NULL, " ")) {
        int found = find_word(word);

        if (found < 0) {
            return "unknown word";
        }
        n[found]++;
    }
    if (sum(n, STATIC, STORAGE_END) > 1) {
        return "two storage classes";
    }
    if (sum(n, 0, TYPE_WORDS) == 0) {
        return "no type";
    }

    const char *name = type_name(n);

    return name != NULL ? name : "wrong type";
}

int main(void)
{
    char line[100] = "";

    while (fgets(line, sizeof line, stdin) != NULL) {
        line[strcspn(line, "\n")] = '\0';
        printf("%s\n", check(line));
    }
    return 0;
}
```

```output for=ex4.c
static const unsigned long int
unsigned long
int long unsigned
unsigned long
volatile signed char
signed char
static extern int
two storage classes
const
no type
long float
wrong type
long double
long double
short number
unknown word
unsigned
unsigned int
```

```output for=ex4.c input="long long int unsigned\nlong long long\nunsigned signed\nshort long\nchar unsigned const const\nunsigned double\nvoid\ntypedef short\nsigned\nstatic static int\n"
long long int unsigned
unsigned long long
long long long
wrong type
unsigned signed
wrong type
short long
wrong type
char unsigned const const
unsigned char
unsigned double
wrong type
void
void
typedef short
short
signed
int
static static int
two storage classes
```

A real compiler does it in the same way. In GCC, too, the words are collected first, and then the combination is checked. `long long long` gets a message of its own there: "is too long for GCC".
:::
:::

::: challenge 5 Which type is large enough?
Write `ex5.c`. It reads lines with two whole numbers, the smallest and the largest value that a variable must hold. For each line, it prints the *smallest* type that is large enough, for Linux (LP64), for Windows (LLP64) and for the Cortex-M (ILP32).

The candidates in this order: `signed char`, `unsigned char`, `short`, `unsigned short`, `int`, `unsigned int`, `long`, `unsigned long`, `long long`, `unsigned long long`. The first one that fits is taken. If none fits, print `none`.

The first number is from -9223372036854775808 to 9223372036854775807, the second one from 0 to 18446744073709551615, and the first is never larger than the second. For the input

```
0 200
-1 200
0 4000000000
0 5000000000
-1 18446744073709551615
```

it prints

```
unsigned char, unsigned char, unsigned char
short, short, short
unsigned int, unsigned int, unsigned int
long, long long, long long
none, none, none
```

::: hint
You need no table of limits. The limits follow from the number of bytes, and the three systems differ only in the size of `long`.
:::

::: hint
The first number needs a signed variable, the second one an unsigned variable, both with 64 bits. If you compare the second number with the largest value of a signed type, convert this limit to `uint64_t` first. It is never negative, so nothing is lost.
:::

::: hint
The largest value of an unsigned type with `bits` bits is `UINT64_MAX >> (64 - bits)`. For the signed one, shift by one place more. If this is `top`, the smallest value is `-top - 1`.
:::

::: solution
```c file=ex5.c flags="-Wshadow -Wconversion" input="0 200\n-1 200\n0 4000000000\n0 5000000000\n-1 18446744073709551615\n"
#include <inttypes.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

enum { TYPES = 5, SYSTEMS = 3 };

static const char *const signed_names[TYPES] = {
    "signed char", "short", "int", "long", "long long",
};
static const char *const unsigned_names[TYPES] = {
    "unsigned char", "unsigned short", "unsigned int", "unsigned long", "unsigned long long",
};

/* The number of bits of each type. Only long is different. */
static const int bits[SYSTEMS][TYPES] = {
    {8, 16, 32, 64, 64},        /* LP64, Linux */
    {8, 16, 32, 32, 64},        /* LLP64, Windows */
    {8, 16, 32, 32, 64},        /* ILP32, Cortex-M */
};

static const char *smallest_type(int64_t low, uint64_t high, const int *sizes)
{
    for (int i = 0; i < TYPES; i++) {
        uint64_t all = UINT64_MAX >> (64 - sizes[i]);
        int64_t top = (int64_t)(all >> 1);

        if (low >= -top - 1 && high <= (uint64_t)top) {
            return signed_names[i];
        }
        if (low >= 0 && high <= all) {
            return unsigned_names[i];
        }
    }
    return "none";
}

int main(void)
{
    int64_t low = 0;
    uint64_t high = 0;

    while (scanf("%" SCNd64 " %" SCNu64, &low, &high) == 2) {
        for (int i = 0; i < SYSTEMS; i++) {
            printf("%s%s", i > 0 ? ", " : "", smallest_type(low, high, bits[i]));
        }
        printf("\n");
    }
    return 0;
}
```

```output for=ex5.c
0 200
unsigned char, unsigned char, unsigned char
-1 200
short, short, short
0 4000000000
unsigned int, unsigned int, unsigned int
0 5000000000
long, long long, long long
-1 18446744073709551615
none, none, none
```

```output for=ex5.c input="-128 127\n-129 0\n0 65535\n-9223372036854775808 9223372036854775807\n0 18446744073709551615\n"
-128 127
signed char, signed char, signed char
-129 0
short, short, short
0 65535
unsigned short, unsigned short, unsigned short
-9223372036854775808 9223372036854775807
long, long long, long long
0 18446744073709551615
unsigned long, unsigned long long, unsigned long long
```

Windows and the Cortex-M always give the same answer here. Their only difference in the table of sizes is the pointer.
:::
:::

## Quiz [Core]

```quiz
Q: In `static const int limit = 5;` outside of functions, what does `static` say?
- [ ] The value cannot be changed :: That is the task of `const`.
- [x] Only this file sees the name `limit` :: Yes. It would live as long as the program anyway.
- [ ] It keeps its value from call to call :: That is the meaning in a function.
why: Outside of functions, `static` is about who sees the name.

Q: Which pair is allowed in one declaration?
- [ ] `static extern` :: Two storage classes.
- [ ] `register static` :: Two storage classes, too.
- [x] `const volatile` :: Yes. Both are qualifiers, and any number of them may stand together.
why: At most one storage class, but as many qualifiers as you like.

Q: `int *const p = &a;` What is forbidden?
- [x] `p = &b;` :: Yes. The `const` stands behind the star, so the pointer is fixed.
- [ ] `*p = 7;` :: This is allowed. The number is not protected.
- [ ] reading `*p` :: Reading is always allowed.
why: To the right of the star, `const` belongs to the pointer itself.

Q: On which system does `long` have a different size from the two others?
- [ ] Windows, 64 bit :: 4 bytes, as on the Cortex-M.
- [x] Linux, 64 bit :: Yes. 8 bytes there.
- [ ] Cortex-M :: 4 bytes, as on Windows.
why: That is the difference between LP64 on the one side, and LLP64 and ILP32 on the other.

Q: A variable is changed by an interrupt function, and the main program waits for it. Which word must it have so that the waiting loop looks each time?
- [ ] `static` :: This only says who sees it, and how long it lives.
- [ ] `restrict` :: This is a promise about pointers.
- [x] `volatile` :: Yes. Each access really takes place.
why: Each qualifier makes one promise. This one is about the access itself.
```

## Summary [Core]

::: summary
- A declaration consists of a storage class, qualifiers, a type and the declarator with the name.
- The sizes of the types depend on the system. Between today's systems, mainly `long` and the pointers differ.
- Names such as `size_t` say what a number is for, and fit on each system.
- At most one storage class. Only `_Thread_local` goes with `static` or `extern`, and in C23 `static` with `constexpr`.
- Four qualifiers: `const`, `volatile`, `restrict`, `_Atomic`. Each one makes one promise.
- To the left of the star, a qualifier belongs to what the pointer points to. To the right, it belongs to the pointer.

| You want | Write this |
|---|---|
| a number for counting | `int`, or `long long` for more than 2 billion |
| exactly 16 bits | `uint16_t` |
| a size or an index | `size_t` |
| a function only for this file | `static int help(void)` |
| a variable for several files | `extern int total;` in the header, `int total = 0;` in one `.c` file |
| a table that stays in flash | `static const uint8_t table[] = {...};` |
| a register at a fixed address | `volatile uint32_t *const reg` |
| a counter for threads | `static atomic_int count;` |
| something remembered between calls | `static int count = 0;` in the function |
:::

That was the last chapter about the language itself. You now know C from the first `printf` to the newest standard, and also its dangerous places. In the wrap-up of this part, you use the most important tools together: you take apart messages that come from strangers, and you do not trust them.
