# C and C++ together

Here is a C function in a file of its own. It has been tested, and it works:

```c file=add.c part
#include "add-plain.h"

int add(int a, int b)
{
    return a + b;
}
```

```c file=add-plain.h
#ifndef ADD_PLAIN_H
#define ADD_PLAIN_H

int add(int a, int b);

#endif
```

Somebody else in the team writes in C++, and wants to use it. They include the header, as they should:

```cpp file=use-plain.cpp part
#include <iostream>
#include "add-plain.h"

int main()
{
    std::cout << add(2, 3) << '\n';
}
```

(`std::cout << x << '\n'` is the C++ way of printing `x` and then a new line. The `<<` has nothing to do with shifting here. You do not need to know any C++ for this chapter. Whatever appears is explained at its place.) The C file is compiled with `gcc`, and the C++ file with `g++`, which belongs to GCC as well. Then both object files are linked:

```console match="undefined reference"
$ gcc -std=c17 -Wall -Wextra -Wpedantic -c add.c
$ g++ -std=c++17 -Wall -Wextra -Wpedantic -c use-plain.cpp
$ g++ add.o use-plain.o -o use-plain
/usr/bin/x86_64-linux-gnu-ld.bfd: use-plain.o: in function `main':
use-plain.cpp:(.text+0x13): undefined reference to `add(int, int)'
collect2: error: ld returned 1 exit status
```

Both files were compiled without a complaint. But the linker cannot find `add`, although `add.o` stands in its own command line. What is going on?

You will meet this message in practice. Test programs, graphical interfaces and the Arduino boards use C++, and many libraries are written in C. This chapter shows how the two fit together, and where they do not.

::: goals
- Explain why the linker does not find a C function from C++
- Write a header that works in both languages
- Know what is allowed in C but not in C++
- Know the few things that compile in both, but mean something different
:::

## Two languages with a common past [Core]

C++ was begun by Bjarne Stroustrup around 1980 as an extension of C. Since then, both have gone their own ways. People often say "C++ is C with more in it". This is nearly right, and the "nearly" is the subject of this chapter.

```layers alt="Three parts: only C, both languages, only C++."
only C | `void *` becomes any pointer by itself, arrays with a variable length, `restrict`
**both** | functions, pointers, `struct`, loops, `printf`, headers: the largest part
only C++ | several functions with one name, and many larger things such as classes and exceptions
```

Each language has its own standard, and each file is compiled as *one* of them. `gcc` decides by the ending of the name: `.c` is C, and `.cpp`, `.cc` or `.cxx` is C++. `g++` treats a `.c` file as C++, too. That is a trap, so compile C files with `gcc` and C++ files with `g++`.

The two meet at one place only: when the object files are linked. The linker does not know any languages. It knows only names.

## Why the linker does not find it [Core]

So let us look at the names. You know `nm` from the chapters about linking. `T` means "is defined here", and `U` means "is needed here, and has to come from somewhere else":

```console setup="gcc -std=c17 -c add.c; g++ -std=c++17 -c use-plain.cpp"
$ nm add.o
0000000000000000 T add
$ nm use-plain.o | grep add
                 U _Z3addii
```

The C compiler has called the function `add`. The C++ compiler looks for `_Z3addii`. For the linker, these are two different names.

Why does C++ do that? Because in C++, several functions may have the same name, as long as their parameters are different:

```cpp file=overload.cpp
#include <iostream>

int add(int a, int b)
{
    return a + b;
}

double add(double a, double b)
{
    return a + b;
}

int main()
{
    std::cout << add(2, 3) << '\n';
    std::cout << add(0.5, 0.25) << '\n';
}
```

```output for=overload.cpp
5
0.75
```

This is called **overloading**. The compiler chooses the right function by the types of the arguments. But in the object file, each function needs a name of its own. So the C++ compiler puts the types of the parameters into the name. This is called **name mangling** ("to mangle" means to twist something until it can hardly be recognised).

The twisted name can be read. `_Z` is the beginning of every such name, `3` is the length of the name that follows, `add` is the name, and `ii` stands for two `int`:

```console
$ c++filt _Z3addii _Z3adddd
add(int, int)
add(double, double)
```

`c++filt` translates the names back. The linker does this, too. Therefore the message at the beginning said `add(int, int)`, with the types in brackets. **This is how you recognise the problem:** if a linker complains about a function *with parameter types*, it was called from C++. For a call from C, it writes only `add`.

::: mental-model Two offices and one letterbox
In the office "C", every employee has only a first name on the letterbox: `add`. In the office "C++", there are several people called Add. So there, the full name is on every letterbox: "Add, takes two ints".

The postman (the linker) compares only what is written on the letter with what is written on the box. He finds a box with `add` and a letter to "Add, takes two ints", and sends the letter back.

**Where this breaks down:** a postman might ring at the only Add in the house and ask. A linker never does. One wrong character is enough.
:::

## extern "C" [Core]

The way out: in C++, you can say about a function that it uses the simple name of C. For this, there is `extern "C"`:

```cpp
extern "C" int add(int a, int b);
```

Read it as: "This function has the name and the calling convention of a C function." Several declarations can stand together in braces:

```cpp
extern "C" {
int add(int a, int b);
int subtract(int a, int b);
}
```

But C does not know this form. If it stands in the header, `gcc` reports an error in `add.c`. Two headers, one for each language, would sooner or later be different. So the header has to ask who is reading it. Every C++ compiler defines the macro `__cplusplus`, and no C compiler does:

```c file=add.h
#ifndef ADD_H
#define ADD_H

#ifdef __cplusplus
extern "C" {
#endif

int add(int a, int b);

#ifdef __cplusplus
}
#endif

#endif
```

The lines with `__cplusplus` always look the same, three before the prototypes and three behind them. For a C compiler, only the prototype is left. A C++ compiler also sees `extern "C" {` before it and `}` behind it. Nothing has to be changed in `add.c`:

```cpp file=use.cpp part
#include <iostream>
#include "add.h"

int main()
{
    std::cout << add(2, 3) << '\n';
}
```

```console setup="gcc -std=c17 -c add.c"
$ g++ -std=c++17 -Wall -Wextra -Wpedantic -c use.cpp
$ nm use.o | grep add
                 U add
$ g++ add.o use.o -o use
$ ./use
5
```

Now both sides use the name `add`. Notice that the last linking is done with `g++`. It adds the library of C++, which `std::cout` needs. **As soon as one file is C++, link with `g++`.**

These six lines are in nearly every header of a C library. Look into `/usr/include/zlib.h` or `/usr/include/stdlib.h`, if you have them. (The headers of the C library use the macros `__BEGIN_DECLS` and `__END_DECLS`, which contain the same thing.)

```quiz
Q: Where does the `extern "C"` belong?
- [ ] into the `.c` file, in front of the function :: C does not know this form. The C file is not changed at all.
- [x] into the header, between `#ifdef __cplusplus` and `#endif` :: Yes. Only C++ needs it, and the header is what C++ reads.
- [ ] into the command for the linker :: The linker only compares names. They have been fixed long before.
why: The C++ compiler has to learn that the name must not be mangled. It learns that from the declaration.
```

### The other direction

C can also call a function that is written in C++. Then the *definition* in the C++ file needs the simple name. It gets it from the same header, or from an `extern "C"` in front of it. Here, both are there, which is allowed, and shows the purpose at once.

The function joins two texts with a space between them. It uses `std::string`, a type of C++ for texts that grow by themselves:

```cpp file=join.cpp part
#include <cstring>
#include <string>
#include "join.h"

/* Everything inside is C++. Only the outside is C. */
extern "C" bool join(char *to, size_t size, const char *a, const char *b)
{
    try {
        std::string text = std::string(a) + " " + b;

        if (text.size() >= size) {
            return false;
        }
        std::strcpy(to, text.c_str());
        return true;
    } catch (...) {
        return false;
    }
}
```

```c file=join.h
#ifndef JOIN_H
#define JOIN_H

#include <stdbool.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/* false if it does not fit, or if there is no memory */
bool join(char *to, size_t size, const char *a, const char *b);

#ifdef __cplusplus
}
#endif

#endif
```

```c file=use-join.c part
#include <stdio.h>
#include "join.h"

int main(void)
{
    char text[30] = "";

    if (!join(text, sizeof text, "hello", "there")) {
        return 1;
    }
    printf("%s\n", text);
    return 0;
}
```

```console
$ g++ -std=c++17 -Wall -Wextra -Wpedantic -c join.cpp
$ gcc -std=c17 -Wall -Wextra -Wpedantic -c use-join.c
$ g++ use-join.o join.o -o use-join
$ ./use-join
hello there
```

(`text.size()` is the length, and `text.c_str()` the address of the text for C functions.)

Look at the prototype of `join`. C would not know what to do with a `std::string`. So the function takes and returns only things that both languages know: whole numbers, floating-point numbers, pointers, and `struct` types without anything special of C++. That is the rule for every function between the two:

- **Only types that both know.**
- **Memory is freed on the side on which it was fetched.** What comes from `malloc` needs `free`. What comes from `new`, the C++ way, needs `delete`. The two may keep their notes about the heap in different ways. So offer a function for freeing, as you did with opaque types.
- **No exception may leave a C++ function that C has called.** An exception is the C++ way of reporting an error: it jumps back through the callers until somebody catches it, a little like `longjmp`. C code on this way does not expect that. For example, `std::string` does it when there is no memory left. That is why `join` has `try` and `catch (...)`: whatever is thrown in the first block, the second one catches it, and returns `false`.

::: in-firmware The interrupt function that is never called
Many firmware projects contain C++, for example everything for Arduino: a sketch is compiled as C++. There, one mistake is especially nasty.

On a Cortex-M, an interrupt function must have a certain name, for example `SysTick_Handler`. The start code brings a replacement for each of these functions, usually an endless loop. It is used if you do not write one yourself (a *weak* symbol). Now you write `void SysTick_Handler(void)` in a `.cpp` file. The compiler turns it into `_Z15SysTick_Handlerv`. Nothing is missing, so there is no error message: the linker takes the replacement. When the first interrupt comes, the endless loop runs in place of your function, and the device hangs.

So in C++, write `extern "C" void SysTick_Handler(void)`.
:::

## What C++ does not accept [Core]

Sometimes you want to compile a C file as C++, or to take a few functions from it. Then C++ complains about things that are quite normal in C. Here is a small, correct C program:

```c file=normal.c
#include <stdio.h>
#include <stdlib.h>

enum light { RED, GREEN };

int main(void)
{
    enum light now = 1;
    int *numbers = malloc(3 * sizeof *numbers);
    int new = 5;

    if (numbers == NULL) {
        return 1;
    }
    numbers[0] = new + (now == GREEN);
    printf("%d\n", numbers[0]);
    free(numbers);
    return 0;
}
```

```output for=normal.c
6
```

The option `-x c++` says "treat it as C++", whatever the name of the file is. (`g++` would do that anyway. With the option, it is clear that it is on purpose.) `2>&1` sends the error messages through the pipe, so that `grep` can choose the lines:

```console match="invalid conversion"
$ g++ -std=c++17 -x c++ -c normal.c 2>&1 | grep error
normal.c:8:22: error: invalid conversion from ‘int’ to ‘light’ [-fpermissive]
normal.c:9:26: error: invalid conversion from ‘void*’ to ‘int*’ [-fpermissive]
normal.c:10:9: error: expected unqualified-id before ‘new’
normal.c:15:22: error: expected type-specifier before ‘+’ token
```

Three things are not accepted: a number for an enum, the result of `malloc` without a cast, and a variable with the name `new`. (The last two messages are both about `new`. In C++, it is a keyword, which fetches memory, so the compiler expects a type behind it.)

These are the differences that you meet most often:

| In C | In C++ | Good in both |
|---|---|---|
| `int *p = malloc(n);` | a `void *` is not converted by itself | `int *p = (int *)malloc(n);` |
| `enum light x = 1;` | an `int` does not become an enum by itself | `enum light x = GREEN;` |
| `int new = 5;` | `new`, `class`, `delete`, `template`, `this`, `private` ... are keywords | choose another name |
| `int a[n];` with a variable `n` | does not exist | `malloc`, or a constant |
| `{ [2] = 5 }` for arrays | does not exist | write out all values |
| `.x = 1` for structures | from C++20 on, and only in the order of the members | `{1, 2}` |
| `restrict` | does not exist | `__restrict`, which GCC knows in both |
| `goto end;` jumping over `int x = 5;` | is not allowed | define `x` before the `goto` |

For a function in a `.c` file, all this does not matter. Such a file is compiled as C, and it may use everything that C has. It matters for *headers*, because they are read by both. So in headers, avoid names such as `new` and `class` for parameters, and look at `inline` functions with care. Their whole body is in the header, so C++ compiles it as well, and a `malloc` without a cast is an error there.

You do not need a C++ compiler to check this. `gcc` has a warning for it:

```console match="not permitted in C"
$ gcc -std=c17 -Wall -Wextra -Wc++-compat -c normal.c 2>&1 | grep warning
normal.c:8:22: warning: enum conversion from ‘int’ to ‘enum light’ in initialization is invalid in C++ [-Wc++-compat]
normal.c:9:20: warning: request for implicit conversion from ‘void *’ to ‘int *’ not permitted in C++ [-Wc++-compat]
normal.c:10:9: warning: identifier ‘new’ conflicts with C++ keyword [-Wc++-compat]
normal.c:15:18: warning: identifier ‘new’ conflicts with C++ keyword [-Wc++-compat]
```

::: fun-fact A compiler moves house
GCC was a C program for more than twenty years. In June 2008, Ian Lance Taylor announced a side branch of it with the name "gcc-in-cxx". (`cxx` is the usual way of writing C++ where a plus sign causes trouble.) The aim was to develop GCC itself in C++ from then on.

C++ has types that check and tidy up more by themselves, and the developers wanted to use them in their large program. But nobody can translate a program of this size by hand in one go. So the first step was only this: change the existing C code until a C++ compiler accepts it as well. The code still did the same thing and used nothing new from C++. It was the work that you see in the table above: a cast here, another name there. The warning `-Wc++-compat` finds such places in ordinary C code.

A year later, in June 2009, Taylor reported that the first phase was finished: the core of GCC could be compiled with a C++ compiler. After that, C++ could be used in new parts step by step. In 2013, version 4.8 appeared, and its list of changes says that GCC now uses C++ as its implementation language. The C compiler with which you have been working is a C++ program.
:::

## What compiles, but means something else [Core]

An error message is harmless, because you notice it. More dangerous are the few places where both languages accept the same text and do something different. This program prints two sizes:

```c file=two-meanings.c quiet
#include <stdio.h>

int box[10];

int main(void)
{
    struct box {
        char content;
    };

    printf("%zu %zu\n", sizeof 'A', sizeof(box));
    return 0;
}
```

First as C, then as C++:

```console
$ gcc -std=c17 -Wall -Wextra -Wpedantic two-meanings.c -o as-c
$ ./as-c
4 40
$ g++ -std=c++17 -Wall -Wextra -Wpedantic -x c++ two-meanings.c -o as-cpp
$ ./as-cpp
1 1
```

Not one warning, and both numbers are different.

- **`sizeof 'A'`.** In C, a character constant has the type `int`, so 4 bytes. In C++, it has the type `char`, so 1.
- **`sizeof(box)`.** In C, the name of a structure is always `struct box`. A lone `box` is the array outside, with 40 bytes. In C++, `struct box` also makes `box` alone a name for the type. This name was defined inside `main`, so there it hides the array outside, as an inner variable hides an outer one. So the size is that of the structure, 1.

A third one is about constants. In C, a `const int limit = 5;` outside of functions is visible in the other files. In C++, it belongs to its own file, as if `static` stood in front of it. If another file declares `extern const int limit;` and uses it, a C program can be linked. In C++, the linker reports an undefined reference. In headers, use an `enum` or a `#define` for constants, and the question does not arise.

And a fourth one: reading another member of a union than the one that was written last. In C, this reinterprets the bytes, as you know from [Bytes behind the values](13-03-bytes-behind-the-values.md). In C++, it is undefined behaviour. (GCC promises that it works in its C++ as well, but other compilers do not have to.) `memcpy` is right in both languages.

## Mistakes everyone makes [Core]

::: mistake Including a C header without the six lines
You use a small C library whose author never thought of C++.

```cpp
#include "old-library.h"        /* BROKEN - do not copy */
```

**What you see:** `undefined reference to 'start(int)'`, with the type in brackets.

**Why:** the header has no `extern "C"`, so your C++ file looks for the mangled name.

**The fixed version:** best of all, put the six lines into the header. If you may not change it, put them around the `#include`:

```cpp
extern "C" {
#include "old-library.h"
}
```

**How to avoid it:** write the six lines into *every* header of a C library from the beginning. They cost nothing, and somebody will need them one day.
:::

::: mistake Standard headers inside the braces
```c
#ifdef __cplusplus
extern "C" {                    /* BROKEN - do not copy */
#endif
#include <stddef.h>
#include <math.h>
```

**What you see:** often nothing. With some headers, there are pages of messages such as `template with C linkage`.

**Why:** in C++, a standard header may contain things that exist only in C++, for example several functions with the same name. These cannot have simple C names.

**How to avoid it:** first all `#include` lines, then `extern "C" {`, then your own declarations, as in `join.h`.
:::

Some shorter ones:

- **`g++` for all files.** A `.c` file is then compiled as C++. Suddenly there are errors in code that was fine, or both sides are mangled and nobody notices that the header is wrong.
- **Linking with `gcc`.** The message is `undefined reference to 'std::cout'` or something else with `std::`. Take `g++`.
- **`extern "C"` for overloaded functions.** Only one function with a name can have the simple name. For C, you need two names, for example `add_int` and `add_double`.
- **`bool` in a common structure.** With `<stdbool.h>`, this works with GCC, because both have one byte. But if a C header contains a `typedef int bool;` of its own, C uses four bytes. C++ always uses its built-in `bool` with one byte. Then the two sides see different structures.

::: wondering
**Should I write my C code so that it is also valid C++?** Your headers, yes. Your `.c` files, no. The cast in `(int *)malloc(n)`, for example, brings no advantage in C. Compile C as C, and use all of it.

**Do C++ programs run slower because of the conversion at the border?** There is no conversion. After compiling, a call of a C function from C++ is the same instruction as a call from C. Only the name was the problem.

**Do I have to learn C++ now?** Not for this book. But you now know a large part of it already, and you can use C libraries from C++ and test your C functions with C++ tools.
:::

## C functions that call back [Deeper]

`qsort` gets the address of a function and calls it. Can this be a C++ function? Yes. Strictly speaking, a function that is handed to C should also be declared with `extern "C"`, because C will call it in the way of C. In practice, GCC and Clang call C and C++ functions in the same way, so an ordinary C++ function would work, too. Here is the correct form:

```cpp file=callback.cpp
#include <cstdio>
#include <cstdlib>

extern "C" {
static int compare(const void *a, const void *b)
{
    int x = *static_cast<const int *>(a);
    int y = *static_cast<const int *>(b);

    return (x > y) - (x < y);
}
}

int main()
{
    int values[] = {30, 4, 17};

    std::qsort(values, 3, sizeof values[0], compare);
    std::printf("%d %d %d\n", values[0], values[1], values[2]);
}
```

```output for=callback.cpp
4 17 30
```

`static_cast<const int *>(a)` is the C++ form of `(const int *)a`. The C headers have a second name in C++: `<cstdio>` for `<stdio.h>`. Their functions are then also in the name space `std`, which is why `std::` stands in front of them.

A C library that calls back should always hand on a `void *` for the user. Then a C++ program can hand over the address of any data of its own, and gets it back in each call.

## The exact rules [Expert]

- `extern "C"` changes the **language linkage** of a function: its name and, formally, its type. C++ makes no promise about any language other than C.
- The way of mangling is not in the C++ standard. GCC and Clang follow the "Itanium C++ ABI" on Linux and macOS, whatever the processor. The compiler of Microsoft has another way. Therefore C++ libraries of different compilers often do not fit together, and C is the common language *between* languages: Python, Rust, Java and others can all call C functions.
- `__cplusplus` has a value: `201703L` for C++17, `202002L` for C++20.
- Structures that both languages see should be *standard layout*: no virtual functions, no base classes with members, and all members with the same access. `std::is_standard_layout` checks that. An empty structure has the size 1 in C++, and 0 in C with GCC, where it is an extension.
- `_Generic`, `_Atomic int` and the names of `<threads.h>` do not exist in C++17. C++ has `std::atomic<int>`. C++23 brought a header `<stdatomic.h>` that makes the C names usable.
- `inline` has other rules in C++: there may be definitions in several files, and the linker keeps one. No `extern inline` line is needed.
- If a program contains files of both languages, `main` should be compiled as C++. Older rules demanded that, and it does no harm today.

## Exercises [Core]

Save your answers in `my-work/13-17/`, and check them from there with
`python3 ../../tools/try.py 13-17 1`.

::: exercise 1 Predict, then make it the same in both
What does this program print if it is compiled as C?

```c file=ex1-start.c
#include <stdio.h>

int main(void)
{
    char letter = 'x';

    printf("%zu %zu\n", sizeof letter, sizeof 'x');
    return 0;
}
```

```output for=ex1-start.c predict
1 4
```

As C++, it prints `1 1`. Change the program so that it prints `1 1` in both languages. It should still print two sizes with `sizeof`, and the second one should still contain the constant `'x'`. Save it as `ex1.c`. Try both:

```console not-tested="uses the file that you write"
$ gcc -std=c17 -Wall -Wextra -Wpedantic ex1.c -o ex1 && ./ex1
$ g++ -std=c++17 -Wall -Wextra -Wpedantic -x c++ ex1.c -o ex1 && ./ex1
```

::: hint
The type is the problem. Convert the constant with a cast. `sizeof` needs brackets around the whole expression then, because `sizeof (char)` alone already has a meaning.
:::

::: solution
```c file=ex1.c flags="-Wshadow -Wconversion"
#include <stdio.h>

int main(void)
{
    char letter = 'x';

    printf("%zu %zu\n", sizeof letter, sizeof ((char)'x'));
    return 0;
}
```

```output for=ex1.c
1 1
```

The conversion into `char` makes the type the same in both languages. The outer brackets are needed: `sizeof (char)` would already be complete, and the `'x'` behind it would be an error.
:::
:::

::: exercise 2 Make a C program acceptable for C++
A colleague wants to take this C program over into a C++ project. But `g++` does not accept it. Change it until it compiles without a warning, and still prints the same. Do not use anything special of C++. Save it as `ex2.cpp`.

```cpp file=ex2-starter.cpp starter
#include <stdio.h>
#include <stdlib.h>

enum mode { OFF, HEATING, COOLING };

int main(void)
{
    int count = 3;
    enum mode *class = malloc(count * sizeof *class);

    if (class == NULL) {
        return 1;
    }
    for (int i = 0; i < count; i++) {
        class[i] = i;
    }
    printf("%d %d\n", class[0], class[2]);
    free(class);
    return 0;
}
```

It should print `0 2`.

::: hint
Look for a keyword of C++ that is used as a name.
:::

::: hint
There are two conversions that C does by itself and C++ does not: one of a pointer, and one into an enum.
:::

::: solution
```cpp file=ex2.cpp
#include <stdio.h>
#include <stdlib.h>

enum mode { OFF, HEATING, COOLING };

int main(void)
{
    int count = 3;
    enum mode *modes = (enum mode *)malloc(count * sizeof *modes);

    if (modes == NULL) {
        return 1;
    }
    for (int i = 0; i < count; i++) {
        modes[i] = (enum mode)i;
    }
    printf("%d %d\n", modes[0], modes[2]);
    free(modes);
    return 0;
}
```

```output for=ex2.cpp
0 2
```

`class` is a keyword of C++, so the array needs another name, everywhere. The `void *` of `malloc` and the `int` in the loop each need a cast.
:::
:::

::: exercise 3 The function that is not found
This C++ program should print the capital letter `Q` with the function `toupper` of the C library. The programmer did not include a header, but wrote the prototype by hand. It compiles, and then the linker says `undefined reference to 'toupper(int)'`. Repair it, but *without* adding an `#include`. Save it as `ex3.cpp`.

```cpp file=ex3-starter.cpp starter
#include <cstdio>

int toupper(int c);

int main()
{
    std::printf("%c\n", toupper('q'));
}
```

::: hint
Read the message. What do the brackets with the type tell you?
:::

::: solution
```cpp file=ex3.cpp
#include <cstdio>

extern "C" int toupper(int c);

int main()
{
    std::printf("%c\n", toupper('q'));
}
```

```output for=ex3.cpp
Q
```

The C library contains a function with the name `toupper`, and none with the name `_Z7toupperi`. In a real program, include `<cctype>` or `<ctype.h>`. Their declaration has the `extern "C"` already.
:::
:::

::: exercise 4 From an empty file
Write a small C module that can be used from both languages. It counts how often something happened, and remembers the largest value. Its header is `tally.h`, with these five functions:

| Function | Does |
|---|---|
| `struct tally *tally_new(void)` | makes a new one, or returns `NULL` |
| `void tally_add(struct tally *t, int value)` | counts one value |
| `int tally_count(const struct tally *t)` | how many values there were |
| `int tally_largest(const struct tally *t)` | the largest one, or 0 if there was none |
| `void tally_free(struct tally *t)` | gives the memory back |

The structure is opaque: its members are only in `tally.c`. The header works in C and in C++. Your program `ex4.c` reads whole numbers until the end of the input, and prints their count and the largest one. For the input `-5 -2 -9`, it prints `3 values, largest -2`. Put all three files into the folder `my-work/13-17/ex4/`. To test the header with C++ as well, write a small `use.cpp` with a `main`, somewhere else, and build it as in the section "extern "C"": the module with `gcc -c`, the rest with `g++`.

::: hint
For the header, look at `join.h`. For the opaque type, only `struct tally;` stands in it.
:::

::: hint
The largest of three negative numbers is not 0. How do you recognise the first value?
:::

::: solution
```c file=tally.h
#ifndef TALLY_H
#define TALLY_H

#ifdef __cplusplus
extern "C" {
#endif

struct tally;

struct tally *tally_new(void);
void tally_add(struct tally *t, int value);
int tally_count(const struct tally *t);
int tally_largest(const struct tally *t);
void tally_free(struct tally *t);

#ifdef __cplusplus
}
#endif

#endif
```

```c file=ex4.c with="tally.c" flags="-Wshadow -Wconversion -Wc++-compat" input="-5 -2 -9\n"
#include <stdio.h>
#include "tally.h"

int main(void)
{
    struct tally *t = tally_new();
    int value = 0;

    if (t == NULL) {
        return 1;
    }
    while (scanf("%d", &value) == 1) {
        tally_add(t, value);
    }
    printf("%d values, largest %d\n", tally_count(t), tally_largest(t));
    tally_free(t);
    return 0;
}
```

```c file=tally.c part
#include "tally.h"

#include <stdlib.h>

struct tally {
    int count;
    int largest;
};

struct tally *tally_new(void)
{
    struct tally *t = (struct tally *)malloc(sizeof *t);

    if (t != NULL) {
        t->count = 0;
        t->largest = 0;
    }
    return t;
}

void tally_add(struct tally *t, int value)
{
    if (t->count == 0 || value > t->largest) {
        t->largest = value;
    }
    t->count++;
}

int tally_count(const struct tally *t)
{
    return t->count;
}

int tally_largest(const struct tally *t)
{
    return t->largest;
}

void tally_free(struct tally *t)
{
    free(t);
}
```

```output for=ex4.c
-5 -2 -9
3 values, largest -2
```

```output for=ex4.c input=""
0 values, largest 0
```

And this is how it is used from C++, without any change in the module:

```cpp file=use-tally.cpp part
#include <iostream>
#include "tally.h"

int main()
{
    struct tally *t = tally_new();

    if (t == nullptr) {
        return 1;
    }
    tally_add(t, 7);
    tally_add(t, 12);
    std::cout << tally_largest(t) << '\n';
    tally_free(t);
}
```

```console
$ gcc -std=c17 -Wall -Wextra -Wpedantic -c tally.c
$ g++ -std=c++17 -Wall -Wextra -Wpedantic use-tally.cpp tally.o -o use-tally
$ ./use-tally
12
```
:::
:::

::: challenge 5 Your own c++filt
Write `ex5.c`. It reads names, one per line, and prints them in a readable form. A mangled name consists of `_Z`, the length of the name as a number, the name itself, and then the types of the parameters, one after the other:

| Letter | Type |
|---|---|
| `i` | `int` |
| `c` | `char` |
| `d` | `double` |
| `b` | `bool` |
| `v` | no parameters |
| `P` in front of another one | a pointer to it, so `Pc` is `char*` and `PPc` is `char**` |

Everything else is printed unchanged, for example `main`, or a name with other letters in its types. The names are at most 99 characters long. For the input

```
_Z3addii
_Z5startv
_Z5printPcd
main
_Z4fillRi
```

the output is

```
add(int, int)
start()
print(char*, double)
main
_Z4fillRi
```

::: hint
`strtol` reads the length and tells you where the number ended. Check that the name is really as long as the number says.
:::

::: hint
First build the whole result in an array. Print it only if everything was understood, and otherwise print the line itself.
:::

::: hint
For the pointers, count the `P`, then read the letter of the type, then write as many stars as you have counted.
:::

::: solution
```c file=ex5.c flags="-Wshadow -Wconversion" input="_Z3addii\n_Z5startv\n_Z5printPcd\nmain\n_Z4fillRi\n"
#include <ctype.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { LINE = 101, RESULT = 1000 };

static const char *type_name(char letter)
{
    switch (letter) {
    case 'i': return "int";
    case 'c': return "char";
    case 'd': return "double";
    case 'b': return "bool";
    default:  return NULL;
    }
}

/* Writes the readable form. false if the name was not understood.
   A line has at most 99 characters, and each of them makes at most
   8 characters of the result ("double, "). So it always fits. */
static bool translate(const char *name, char *result)
{
    if (strncmp(name, "_Z", 2) != 0 || !isdigit((unsigned char)name[2])) {
        return false;
    }

    char *types = NULL;
    long length = strtol(name + 2, &types, 10);

    if (length < 1 || (size_t)length >= strlen(types)) {
        return false;
    }

    char *end = result + sprintf(result, "%.*s(", (int)length, types);
    bool first = true;

    types += length;
    if (strcmp(types, "v") == 0) {
        types++;
    }
    while (*types != '\0') {
        int stars = 0;

        while (*types == 'P') {
            stars++;
            types++;
        }

        const char *type = type_name(*types);

        if (type == NULL) {
            return false;
        }
        end += sprintf(end, "%s%s", first ? "" : ", ", type);
        for (int i = 0; i < stars; i++) {
            *end++ = '*';
        }
        first = false;
        types++;
    }
    strcpy(end, ")");
    return true;
}

int main(void)
{
    char line[LINE] = "";
    char result[RESULT] = "";

    while (fgets(line, sizeof line, stdin) != NULL) {
        line[strcspn(line, "\n")] = '\0';
        printf("%s\n", translate(line, result) ? result : line);
    }
    return 0;
}
```

```output for=ex5.c
_Z3addii
add(int, int)
_Z5startv
start()
_Z5printPcd
print(char*, double)
main
main
_Z4fillRi
_Z4fillRi
```

The real `c++filt` has to know much more: classes, name spaces, templates, and abbreviations for things that occur twice. (`_Z4fillRi` is `fill(int&)`. A reference, `int&`, exists only in C++.)
:::
:::

## Quiz [Core]

```quiz
Q: The linker says `undefined reference to 'start(int)'`. What is the most likely cause?
- [ ] `start` has the wrong number of parameters :: The linker does not check that.
- [x] A C++ file calls a C function whose declaration has no `extern "C"` :: Yes. The type in brackets shows that a mangled name is wanted.
- [ ] A C file calls a function that does not exist :: Then only `start` would stand there, without `(int)`.
why: Only C++ puts the types of the parameters into the name.

Q: Why does C++ change the names of functions?
- [x] Several functions may have the same name there, with different parameters :: Yes. The linker needs a different name for each of them.
- [ ] So that C functions cannot be called by mistake :: This is only a side effect.
- [ ] To save space in the object file :: The names become longer.
why: Overloading needs different names behind the scenes.

Q: What does a C compiler see of a header with the usual six lines?
- [ ] everything, and it ignores `extern "C"` :: C does not know this form and would report an error.
- [ ] nothing at all :: The prototypes stand outside of the `#ifdef`.
- [x] only what stands between the two `#ifdef` blocks :: Yes. `__cplusplus` is not defined in C.
why: The preprocessor removes the two blocks before the compiler reads the file.

Q: `sizeof 'A'` is 4 with one compiler command, and 1 with another. Why?
- [ ] One of them optimises :: Optimising never changes the size of a type.
- [x] Once, the file was compiled as C, and once as C++ :: Yes. The constant is an `int` in C, and a `char` in C++.
- [ ] A bug in the compiler :: Both are right, each in its own language.
why: The same text can mean different things in the two languages.

Q: A C program calls a function that is written in C++. What may be handed over between the two?
- [ ] `std::string text` :: C does not know this class.
- [ ] an exception :: Only C++ knows them, and none may cross the border.
- [x] `const char *text` :: Yes. A pointer means the same on both sides.
why: At the border, only things that both languages know.
```

## Summary [Core]

::: summary
- C++ is not a superset of C. The two share a large part, and each has things of its own.
- C++ puts the types of the parameters into the names of functions. C does not.
- `extern "C"` in the header gives a function its simple name in C++, too.
- A linker message with types in brackets means: a declaration without `extern "C"`.
- Between the languages, use only types that both know. Free memory where it was fetched.
- C files with `gcc`, C++ files with `g++`, and linking with `g++`.

| To do this | Write this |
|---|---|
| a header for both | `#ifdef __cplusplus`, `extern "C" {`, `#endif` ... and the same for `}` |
| a C header without this | `extern "C" {`, `#include "old.h"`, `}` |
| see the names | `nm file.o` |
| translate a name back | `c++filt _Z3addii` |
| check C code for C++ | `gcc -Wc++-compat` |
| treat a file as C++ | `g++ -x c++ file.c` |
| interrupt function in C++ | `extern "C" void SysTick_Handler(void)` |
:::

C++ and C have not only moved apart. They also learn from each other. The newest standard, C23, has taken over many words that C++ has had for a long time: `bool`, `nullptr`, `constexpr`, `auto` and others. The next five chapters show what is new in it.
