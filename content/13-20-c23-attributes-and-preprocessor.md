# C23 attributes and preprocessor

A heating has a target temperature. This program stores it in a file and tells the user that everything went well:

```c file=ignored.c std=c23 needs="gcc>=15"
#include <stdio.h>

/* false if the file could not be written */
static bool save_target(const char *name, int target)
{
    FILE *file = fopen(name, "w");

    if (file == nullptr) {
        return false;
    }
    bool written = fprintf(file, "%d\n", target) > 0;

    return fclose(file) == 0 && written;
}

int main(void)
{
    save_target("no-such-folder/target.txt", 21);
    printf("The new temperature is stored.\n");
    return 0;
}
```

```output for=ignored.c
The new temperature is stored.
```

Nothing has been stored. The folder does not exist, `save_target` noticed it and returned `false`, and `main` did not look. Even with `-Wall -Wextra`, there is no warning, because in C it is allowed to ignore a result.

The person who wrote `save_target` knew that one must not do that here. But until C23, they could only write it into a comment. Now they can tell the compiler:

```c file=noticed.c std=c23 needs="gcc>=15" build-only broken
#include <stdio.h>

[[nodiscard]] static bool save_target(const char *name, int target)
{
    FILE *file = fopen(name, "w");

    if (file == nullptr) {
        return false;
    }
    bool written = fprintf(file, "%d\n", target) > 0;

    return fclose(file) == 0 && written;
}

int main(void)
{
    save_target("no-such-folder/target.txt", 21);
    printf("The new temperature is stored.\n");
    return 0;
}
```

```output for=noticed.c tool=compiler
noticed.c: In function ‘main’:
noticed.c:17:5: warning: ignoring return value of ‘save_target’, declared with attribute ‘nodiscard’ [-Wunused-result]
   17 |     save_target("no-such-folder/target.txt", 21);
      |     ^~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
noticed.c:3:27: note: declared here
    3 | [[nodiscard]] static bool save_target(const char *name, int target)
      |                           ^~~~~~~~~~~
```

::: goals
- Put notes for the compiler into the code with `[[...]]`
- Put a file into a program with `#embed`
- Use the new forms of the preprocessor: `#elifdef`, `#warning`, `__has_include`, `__VA_OPT__`
- Know what `unreachable()` promises, and why it is dangerous
:::

## Attributes [Core]

`[[nodiscard]]` is an **attribute**: a note in double square brackets that tells the compiler something about a thing. GCC has had such notes for a long time, in its own form, `__attribute__((...))`. The new form belongs to the standard, and it is the same in C++.

An attribute of the standard does not change what a correct program does. A compiler may even ignore it. It helps to find mistakes, or to make better machine code.

There are seven in C23. Five of them you will need:

| Attribute | Note to the compiler | Belongs to |
|---|---|---|
| `[[nodiscard]]` | whoever calls this must use the result | a function, or a `struct` or `enum` |
| `[[deprecated]]` | do not use this any more | nearly everything |
| `[[maybe_unused]]` | do not warn if nobody uses it | a variable, a parameter, a function |
| `[[fallthrough]];` | here, the next `case` is really meant | in place of a `break;` |
| `[[noreturn]]` | this function never comes back | a function |

The first two may have a text, which appears in the message. Here are all five in one file:

```c file=five.c std=c23 needs="gcc>=15" build-only broken
#include <stdio.h>
#include <stdlib.h>

[[nodiscard("the memory must be freed")]]
static char *make_buffer(size_t size)
{
    return calloc(size, 1);
}

[[deprecated("use make_buffer")]]
static char *old_buffer(void)
{
    return calloc(100, 1);
}

[[noreturn]] static void stop(const char *reason)
{
    fprintf(stderr, "%s\n", reason);
    exit(EXIT_FAILURE);
}

static int points_for(int medal, [[maybe_unused]] int year)
{
    int points = 0;

    switch (medal) {
    case 1:
        points += 2;
        [[fallthrough]];
    case 2:
        points += 1;
        [[fallthrough]];
    case 3:
        points += 1;
        break;
    default:
        stop("unknown medal");
    }
    return points;
}

int main(void)
{
    make_buffer(100);
    free(old_buffer());
    return points_for(1, 2024);
}
```

```output for=five.c tool=compiler
five.c: In function ‘main’:
five.c:44:5: warning: ignoring return value of ‘make_buffer’, declared with attribute ‘nodiscard’: "the memory must be freed" [-Wunused-result]
   44 |     make_buffer(100);
      |     ^~~~~~~~~~~~~~~~
five.c:5:14: note: declared here
    5 | static char *make_buffer(size_t size)
      |              ^~~~~~~~~~~
five.c:45:5: warning: ‘old_buffer’ is deprecated: use make_buffer [-Wdeprecated-declarations]
   45 |     free(old_buffer());
      |     ^~~~
five.c:11:14: note: declared here
   11 | static char *old_buffer(void)
      |              ^~~~~~~~~~
```

There are two messages, one for each line of `main` that does something questionable. The three other attributes do the opposite: they keep messages away.

- Without `[[fallthrough]]`, `-Wextra` would warn that `case 1` runs into `case 2`. The attribute says that this is meant. It is a statement of its own, so there is a semicolon behind it. (It replaces the comment `/* fall through */`, which only some compilers understood, and only in certain wordings. You know it from [Choosing with switch](03-04-choosing-with-switch.md).)
- Without `[[maybe_unused]]`, there would be a warning about `year`.
- Without `[[noreturn]]`, the compiler believes that the program goes on after `stop(...)`. In a function that has to return a value, it might then warn that a `return` is missing. It replaces the word `_Noreturn` from C11.

If you want to ignore a result on purpose, write `(void)save_target(...);`. This says to the compiler *and* to the reader: I have thought about it.

::: tip Where nodiscard is worth it
Put `[[nodiscard]]` in front of functions whose result is an *error message* or something that has to be *freed*. Do not put it in front of everything. Nobody cares about the result of `printf` in most programs. And where there are too many warnings, nobody reads them.

It works for a type, too: `enum [[nodiscard]] status { OK, FULL, BROKEN };`. Then *every* function that returns such a `status` is meant.
:::

### Attributes of one compiler

The attributes of GCC are also available in the new form, with `gnu::` in front. It says whose attribute this is. (These may well change something: `packed` leaves out the padding.)

```c
struct [[gnu::packed]] frame { ... };
[[gnu::noinline]] int measure(void);
```

An unknown attribute is not an error. The compiler ignores it, mostly with a warning. So a program with attributes of GCC can also be compiled by another compiler. But a typing mistake is not an error either: with `[[nodiscrad]]`, there is one warning at the function, and none later at the calls.

And the place matters. For functions and variables, write it at the very beginning of the declaration. For a structure or an enum, write it between `struct` and the name. At other places, it may belong to something else, or be ignored.

## A whole file in the program: #embed [Core]

A program often needs data: a help text, a font for a small display, a picture, a sound. It could read them from a file at run time. But then the file has to be there. On a chip, there are no files at all.

With `#embed`, the preprocessor reads a file while *compiling*, and puts its bytes into your program. Here is a text file:

```text file=help.txt
warm    make it warmer
cool    make it cooler
quit    end the program
```

And here is a program that contains it:

```c file=help.c std=c23 needs="gcc>=15"
#include <stdio.h>

static const char help[] = {
#embed "help.txt"
    , '\0'
};

int main(void)
{
    printf("%s", help);
    printf("%zu bytes\n", sizeof help);
    return 0;
}
```

```output for=help.c
warm    make it warmer
cool    make it cooler
quit    end the program
71 bytes
```

`#embed` becomes a list of numbers with commas between them, one for each byte. To see it, here is a tiny file that takes only the first four bytes, with an addition that is explained below. `-E` stops after the preprocessor, and `-P` leaves out some notes:

```c file=four.c std=c23 needs="gcc>=15" part
const char four[] = {
#embed "help.txt" limit(4)
};
```

```console needs="gcc>=15"
$ gcc -std=c23 -E -P four.c
const char four[] = {
       119,97,114,109
};
```

119 is `w`, 97 is `a`, 114 is `r`, 109 is `m`. Behind the list, the program above adds a comma and a `'\0'`, so that the array is a string. For a picture, nobody needs that. There, `sizeof` tells you the length.

The finished program does not need `help.txt` any more. But if the text changes, the program has to be compiled again. (With `-MMD`, GCC also writes embedded files into the list of dependencies for `make`.)

You can say more behind the name of the file:

| Addition | Effect |
|---|---|
| `limit(100)` | at most the first 100 bytes |
| `prefix(1, 2,)` | put this in front, unless the file is empty |
| `suffix(, 0)` | put this behind, unless the file is empty |
| `if_empty(0)` | use this if the file is empty |

The commas inside are important, because the result has to be a correct list. `suffix(, 0)` puts `, 0` behind the last byte. With a file that contains only `hi`, this becomes `104, 105, 0`.

They are needed because of a trap: if the file is empty, `#embed` becomes *nothing*. In the program above, only the comma and the `'\0'` would be left between the braces, and a list must not begin with a comma. The safe form is:

```c
static const char help[] = {
#embed "help.txt" suffix(, 0) if_empty(0)
};
```

If the file has content, the 0 comes from `suffix`. If it is empty, it comes from `if_empty`.

::: fun-fact Five years for something that everybody needed
How did people do it before? They used a small program, such as `xxd -i`, which turned a file into a C source file with a long list of numbers. Then the compiler had to read this list again, number by number. For a large picture, that took a lot of time and memory. Others used special options of the linker, different ones for each system.

JeanHeyd Meneide wanted to end that, and wrote proposals to the committees for C++ and C. The work began around 2017, first for C++. It was hard. Many people wrote that they needed it. But others said that compilers should simply learn to read long lists faster, or that this form was a bad idea. There were new versions of the paper again and again, and several test versions in compilers.

On 22 July 2022, Meneide published an article with the title "finally. #embed". The proposal had been accepted for C23. The article gives the total: nearly five years of writing papers, and five different implementations. It also reports a measurement: with the real data of a company, compiling with `#embed` was 150 times faster than with the list of numbers. C had it first this time. C++ got it only with a later version of its standard.
:::

::: in-firmware Pictures and tables in flash
For a small display, one needs fonts and symbols. For a device with a web page, one needs HTML files. With `static const unsigned char logo[] = { #embed ... };` (on lines of its own), they are in flash and need no RAM. Before, each of these files had to be converted by a script in the build. If somebody forgot to start it, the old picture was in the program.

It needs GCC 15 or newer. With an older `arm-none-eabi-gcc`, use a script in CMake or `make`, as in [CMake beyond your computer](11-10-cmake-beyond-your-computer.md).
:::

## Smaller news of the preprocessor [Core]

### #elifdef, #warning and __has_include

Three things that many compilers have had for years are now in the standard:

```c file=system.c std=c23 needs="gcc>=15"
#include <stdio.h>

#ifdef _WIN32
#define SYSTEM "Windows"
#elifdef __APPLE__
#define SYSTEM "macOS"
#elifdef __linux__
#define SYSTEM "Linux"
#else
#define SYSTEM "something else"
#warning "this system was never tested"
#endif

#if __has_include(<threads.h>)
#define THREADS "threads.h is there"
#else
#define THREADS "no threads.h"
#endif

int main(void)
{
    printf("%s, %s\n", SYSTEM, THREADS);
    return 0;
}
```

```output for=system.c
Linux, threads.h is there
```

- **`#elifdef NAME`** is short for `#elif defined(NAME)`. There is also `#elifndef`, "else if not defined".
- **`#warning "text"`** prints a message and goes on compiling. Its strict sister `#error` stops.
- **`__has_include(<name.h>)`** asks whether a header can be found. In the same way, `__has_embed("file")` asks for a file, and `__has_c_attribute(nodiscard)` for an attribute.

`#elifdef` has a trap in old compilers. Imagine that `_WIN32` is not defined, as on Linux. Then the compiler skips everything up to the next `#elif`, `#else` or `#endif`. An old compiler does not know `#elifdef`, so it skips this line as well, without a word. In the program above, it would come to the `#else`, and print "something else". Use it only if all your compilers know it.

### __VA_OPT__: the comma that disturbs

You know macros with `...`. A macro for messages looks like this:

```c
#define LOG(format, ...) fprintf(stderr, format "\n", __VA_ARGS__)
```

`LOG("%d degrees", 20)` works. But `LOG("ready")` becomes `fprintf(stderr, "ready" "\n", )`, with a comma and nothing behind it, and this is an error.

`__VA_OPT__(...)` solves it. What stands in its brackets appears only if there are further arguments:

```c file=log.c std=c23 needs="gcc>=15"
#include <stdio.h>

#define LOG(format, ...) \
    printf("line %d: " format "\n", __LINE__ __VA_OPT__(,) __VA_ARGS__)

int main(void)
{
    LOG("ready");
    LOG("%d degrees", 20);
    return 0;
}
```

```output for=log.c
line 8: ready
line 9: 20 degrees
```

| Call | `__VA_OPT__(,)` becomes | so the end is |
|---|---|---|
| `LOG("ready")` | nothing | `__LINE__ )` |
| `LOG("%d degrees", 20)` | `,` | `__LINE__ , 20)` |

It is not limited to commas. In the brackets, there may be anything that is only needed together with further arguments. (The older solution of GCC, `, ##__VA_ARGS__`, does the same for commas only, and it is not in the standard.)

```quiz
Q: `#define CALL(f, ...) f(1 __VA_OPT__(, 2,) __VA_ARGS__)` What does `CALL(print)` become?
- [ ] `print(1, 2, )` :: There are no further arguments, so the content of the brackets is left out.
- [x] `print(1)` :: Yes. Both `__VA_OPT__(...)` and `__VA_ARGS__` disappear.
- [ ] an error, because the arguments behind `f` are missing :: C23 allows leaving them out completely, even without the comma.
why: `__VA_OPT__` asks one question: is there anything for the `...`?
```

## unreachable: a dangerous promise [Core]

This function returns a price for one of three sizes:

```c file=price.c std=c23 needs="gcc>=15" part
#include <stddef.h>

int price(unsigned int size)
{
    switch (size) {
    case 0: return 5;
    case 1: return 9;
    case 2: return 14;
    }
    unreachable();
}
```

Without the last line, GCC would warn that the function can end without a `return`. **`unreachable()`** from `<stddef.h>` says: "The program never comes to this place. I promise it."

It looks like `assert(false)`, but it is the opposite. `assert` *checks* and stops the program. `unreachable` checks nothing. If the program does come there, the behaviour is undefined. The compiler uses the promise and leaves out what is not needed then:

```console needs="gcc>=15"
$ gcc -std=c23 -O2 -S -masm=intel -fcf-protection=none -fno-asynchronous-unwind-tables -o - price.c | sed -n '/^price:/,/ret/p'
price:
	mov	edi, edi
	lea	rax, CSWTCH.1[rip]
	mov	eax, DWORD PTR [rax+rdi*4]
	ret
```

`CSWTCH.1` is a table with the three prices. The compiler made it out of the `switch`. (`mov edi, edi` only sets the upper half of `rdi` to 0.) `size` is used directly as the index. No comparison checks whether `size` is at most 2. With `price(7)`, the function reads something behind the table.

```flow alt="Can the place be reached if somebody makes a mistake? If yes, use assert or return an error. If no: has a measurement shown that the check is too slow? If yes, unreachable. If no, assert."
Can a mistake lead to this place? -yes-> return an error, or assert [good]
Can a mistake lead to this place? -no-> Has measuring shown that the check costs too much? -no-> assert [good]
Has measuring shown that the check costs too much? -yes-> unreachable()
```

In tests, UBSan finds a broken promise. Here is the function with a `main` that breaks it. (`argc` is 1 if there are no arguments, so the function gets a 7. The compiler cannot know this in advance. And the second parameter of `main` needs no name, because it is not used.)

```c file=promise.c std=c23 needs="gcc>=15" broken
#include <stddef.h>
#include <stdio.h>

static int price(unsigned int size)
{
    switch (size) {
    case 0: return 5;
    case 1: return 9;
    case 2: return 14;
    }
    unreachable();
}

int main(int argc, char **)
{
    printf("%d\n", price((unsigned int)argc + 6));
    return 0;
}
```

```output for=promise.c tool=sanitizer match="unreachable"
promise.c:11:5: runtime error: execution reached an unreachable program point
```

::: mental-model Notes on a parcel
Attributes are stickers on a parcel. "Fragile", "sign here", "old address, do not use". They change nothing in the content. They help everybody who handles the parcel, and a postman who cannot read them still delivers it.

`unreachable()` is another kind of sticker: "Empty. Need not be checked." If this is not true, nobody notices in time.

**Where this breaks down:** a postman who sees something ticking will look at it all the same. A compiler believes the sticker.
:::

## Mistakes everyone makes [Core]

::: mistake Forgetting the end of the text
```c file=no-end.c std=c23 needs="gcc>=15" broken
#include <stdio.h>

/* BROKEN - do not copy */
static const char help[] = {
#embed "help.txt"
};

int main(void)
{
    printf("%s", help);
    return 0;
}
```

```output for=no-end.c tool=sanitizer match="global-buffer-overflow" lines=2-3
[...]
==570==ERROR: AddressSanitizer: global-buffer-overflow on address 0x59aedfdeb066 at pc 0x73ff970d0cae bp 0x7fff22743480 sp 0x7fff22742bf8
READ of size 71 at 0x59aedfdeb066 thread T0
[...]
```

**What you see:** often the right text, sometimes with strange characters behind it. There is no warning. The lines above come from AddressSanitizer: `printf` has read 71 bytes, but the array has only 70.

**Why:** a file contains no `'\0'` at its end. So the array is not a string, and `%s` reads on behind it.

**The fixed version:** `#embed "help.txt" suffix(, 0) if_empty(0)`.

**How to avoid it:** for each `#embed`, decide: is it a string, or are these bytes with a length? For bytes, use `sizeof`, for example in `fwrite(help, 1, sizeof help, stdout)`.
:::

::: mistake unreachable() for a case that "cannot" happen
```c
switch (message.kind) {         /* BROKEN - do not copy */
case KIND_START: return start();
case KIND_STOP:  return stop();
}
unreachable();
```

**What you see:** it works for years. Then a damaged message arrives with the kind 77, and the program does anything at all.

**Why:** `message.kind` came from outside. An `enum` in C can hold values without a name.

**How to avoid it:** never use `unreachable()` for something that depends on data from outside. Return an error there.
:::

Some shorter ones:

- **`[[fallthrough]]` without a semicolon.** Then it is a note about the next `case`, and not a statement. GCC says that the attribute is ignored, and warns about falling through as before.
- **An attribute at the wrong place.** `struct frame { ... } [[gnu::packed]];` is ignored, with a warning. It must stand directly behind `struct`.
- **`#embed` with a wrong path.** `"file"` is looked for in the folder of the source file first. The message is `No such file or directory`, as with `#include`.
- **Expecting an error from `[[nodiscard]]`.** It is only a warning. With `-Werror=unused-result`, it becomes an error.

::: wondering
**Do I have to write attributes everywhere now?** No. A program without them is just as correct. Begin with `[[nodiscard]]` for functions that report errors. It brings the most.

**Can I use them in C17?** With GCC, yes: version 10 and later accept `[[...]]` with `-std=c17` as well, and `-Wpedantic` reports it. In a C17 project, `__attribute__((warn_unused_result))` is the usual form.

**Does `#embed` make my program larger?** Yes, by exactly the size of the file. A picture of 2 MB makes the program 2 MB larger.
:::

## Two attributes for the optimiser [Deeper]

The remaining two attributes describe functions that calculate only from their arguments, as in mathematics.

`[[unsequenced]]` promises: the result depends *only* on the values of the arguments. The function changes nothing and reads nothing else. So the compiler may call it once in place of three times:

```c file=square.c std=c23 needs="gcc>=15" part
int slow_square(int x) [[unsequenced]];

int three_times(int a)
{
    return slow_square(a) + slow_square(a) + slow_square(a);
}
```

```console needs="gcc>=15"
$ gcc -std=c23 -O2 -S -o - square.c | grep -c 'slow_square@PLT\|call'
1
```

The command counts the lines with a call. There is only one, although three stand in the source. Notice the place: this attribute stands *behind* the parameters.

`[[reproducible]]` promises a little less: the function changes nothing that one could notice, but it may read other data, for example a table that sometimes changes. So the compiler may leave out a second call only if nothing has changed in between.

GCC has had something similar for a long time: `__attribute__((const))` for the first one, and `__attribute__((pure))` for the second one. As with `unreachable`, a false promise leads to wrong results, and no warning comes. The gain is mostly small, because the compiler sees such things by itself if the function is in the same file.

## The exact rules [Expert]

- `__has_c_attribute(nodiscard)` gives a number with year and month, `202311` for the attributes of C23, or 0 if the attribute is unknown.
- `__has_embed` gives one of three values: `__STDC_EMBED_NOT_FOUND__` (0), `__STDC_EMBED_FOUND__` (1) or `__STDC_EMBED_EMPTY__` (2).
- Attributes with two underscores mean the same: `[[__nodiscard__]]`. This is for headers of libraries, in case a program has a macro with the name `nodiscard`.
- `#embed` behaves *as if* the list of numbers stood there. A compiler may take a shorter way for the initialisation of an array of characters, and GCC does so for large files.
- The elements are values from 0 to 255. For a `char` with a sign, those above 127 are converted, and this is implementation-defined.
- `[[deprecated]]` works without a text, `[[nodiscard]]` too.
- `unreachable()` is a macro. In GCC, it is `__builtin_unreachable()`, which you know from [Undefined behaviour in depth](13-02-undefined-behaviour-in-depth.md).
- GCC accepts `#embed` with `-std=c17` as well, as an extension. The versions: `[[...]]` since GCC 10 (`nodiscard` since 11), `#elifdef` since 12, `unreachable()` since 13, `#embed`, `[[unsequenced]]` and `[[reproducible]]` since 15.

## Exercises [Core]

Save your answers in `my-work/13-20/`, and check them from there with
`python3 ../../tools/try.py 13-20 1`. The script uses `-std=c23`. For exercises 3 and 4, you need GCC 15, because of `#embed`.

::: exercise 1 Predict, then add a level
What does this program print?

```c file=ex1-start.c std=c23 needs="gcc>=15"
#include <stdio.h>

#define SHOW(name, ...) \
    printf(name __VA_OPT__(": %d") "\n" __VA_OPT__(,) __VA_ARGS__)

int main(void)
{
    SHOW("start");
    SHOW("pump", 3);
    return 0;
}
```

```output for=ex1-start.c predict
start
pump: 3
```

Change the macro so that brackets always follow the name. The value stands in them, if there is one. The program should print

```
start ()
pump (3)
```

Save it as `ex1.c`.

::: hint
The brackets are always there. Only `%d` depends on the further arguments.
:::

::: solution
```c file=ex1.c std=c23 needs="gcc>=15" flags="-Wshadow -Wconversion"
#include <stdio.h>

#define SHOW(name, ...) \
    printf(name " (" __VA_OPT__("%d") ")\n" __VA_OPT__(,) __VA_ARGS__)

int main(void)
{
    SHOW("start");
    SHOW("pump", 3);
    return 0;
}
```

```output for=ex1.c
start ()
pump (3)
```

`__VA_OPT__` is used twice: for a piece of the text and for the comma. Neighbouring string literals are joined, so the pieces become one format.
:::
:::

::: exercise 2 Add the attributes
This program works, but with `-Wextra` there are two warnings. In addition, `main` ignores an error. Complete it:

1. Put attributes at two places, so that the two warnings disappear. Do not change the behaviour.
2. Put `[[nodiscard]]` in front of `add_reading`. Now there is a warning in `main`. Look at the result there, and print `full` if a reading was not stored.

Save it as `ex2.c`.

```c file=ex2-starter.c std=c23 needs="gcc>=15" starter
#include <stdio.h>

enum { ROOM = 2 };

static int readings[ROOM];
static int count = 0;

static bool add_reading(int value, int sensor)
{
    if (count == ROOM) {
        return false;
    }
    readings[count] = value;
    count++;
    return true;
}

static const char *name_of(int level)
{
    switch (level) {
    case 0:
        printf("(sensor is off) ");
    case 1:
        return "low";
    default:
        return "high";
    }
}

int main(void)
{
    for (int i = 0; i < 3; i++) {
        add_reading(20 + i, 1);
    }
    printf("%d readings, %s\n", count, name_of(0));
    return 0;
}
```

It should print

```
full
(sensor is off) 2 readings, low
```

::: hint
Read the two warnings. One is about a parameter, and one about a `case`.
:::

::: solution
```c file=ex2.c std=c23 needs="gcc>=15" flags="-Wshadow -Wconversion"
#include <stdio.h>

enum { ROOM = 2 };

static int readings[ROOM];
static int count = 0;

[[nodiscard]] static bool add_reading(int value, [[maybe_unused]] int sensor)
{
    if (count == ROOM) {
        return false;
    }
    readings[count] = value;
    count++;
    return true;
}

static const char *name_of(int level)
{
    switch (level) {
    case 0:
        printf("(sensor is off) ");
        [[fallthrough]];
    case 1:
        return "low";
    default:
        return "high";
    }
}

int main(void)
{
    for (int i = 0; i < 3; i++) {
        if (!add_reading(20 + i, 1)) {
            printf("full\n");
        }
    }
    printf("%d readings, %s\n", count, name_of(0));
    return 0;
}
```

```output for=ex2.c
full
(sensor is off) 2 readings, low
```

:::
:::

::: exercise 3 A text without an end
The program should print the content of `poem.txt` and then its number of lines. The file has three lines:

```text file=poem.txt
The bits go up,
the bits go down,
the stack is in another town.
```

But the array has no `'\0'` at its end, so the program reads behind it. Repair the line with `#embed`. The result should also be right if the file is empty one day: then the array should contain only a `'\0'`. The rest stays as it is. Save it as `ex3.c`. (For your own test, copy `poem.txt` into the same folder.)

```c file=ex3-starter.c std=c23 needs="gcc>=15" starter
#include <stdio.h>

static const char poem[] = {
#embed "poem.txt"
};

int main(void)
{
    int lines = 0;

    for (const char *p = poem; *p != '\0'; p++) {
        if (*p == '\n') {
            lines++;
        }
        putchar(*p);
    }
    printf("%d lines\n", lines);
    return 0;
}
```

It should print the poem and `3 lines`.

::: hint
Two additions are needed: one for a file with content, and one for an empty file.
:::

::: solution
```c file=ex3.c std=c23 needs="gcc>=15" flags="-Wshadow -Wconversion"
#include <stdio.h>

static const char poem[] = {
#embed "poem.txt" suffix(, 0) if_empty(0)
};

int main(void)
{
    int lines = 0;

    for (const char *p = poem; *p != '\0'; p++) {
        if (*p == '\n') {
            lines++;
        }
        putchar(*p);
    }
    printf("%d lines\n", lines);
    return 0;
}
```

```output for=ex3.c
The bits go up,
the bits go down,
the stack is in another town.
3 lines
```

`suffix` is only used if the file is not empty, and `if_empty` only if it is. So exactly one of the two puts the 0 there.
:::
:::

::: exercise 4 From an empty file
Write a small dictionary that is completely inside the program. This is the file `words.txt`:

```text file=words.txt
array=Feld
loop=Schleife
pointer=Zeiger
string=Zeichenkette
```

Write `ex4.c`. It puts the file into the program with `#embed`. Then it reads one word per line from the input until the end, and prints the German word, or `not found`. For the input `loop`, `poi` and `string`, it prints

```
Schleife
not found
Zeichenkette
```

A word in the input has at most 30 characters.

::: hint
Go through the embedded text line by line with a pointer. `strchr` finds the next `'\n'`, and also the `'='`.
:::

::: hint
Compare the length as well as the characters. Otherwise, `poi` would be found in `pointer`.
:::

::: hint
`printf("%.*s\n", length, start)` prints a piece of a text that has no `'\0'` at its end.
:::

::: solution
```c file=ex4.c std=c23 needs="gcc>=15" flags="-Wshadow -Wconversion" input="loop\npoi\nstring\n"
#include <stdio.h>
#include <string.h>

static const char dictionary[] = {
#embed "words.txt" suffix(, 0) if_empty(0)
};

/* Prints the translation. false if the word is not there. */
[[nodiscard]] static bool print_translation(const char *word)
{
    size_t length = strlen(word);
    const char *line = dictionary;

    while (*line != '\0') {
        size_t line_length = strcspn(line, "\n");

        if (length < line_length && strncmp(line, word, length) == 0
            && line[length] == '=') {
            const char *start = line + length + 1;

            printf("%.*s\n", (int)(line_length - length - 1), start);
            return true;
        }
        line += line_length;
        if (*line == '\n') {
            line++;
        }
    }
    return false;
}

int main(void)
{
    char word[32] = {};

    while (fgets(word, sizeof word, stdin) != nullptr) {
        word[strcspn(word, "\n")] = '\0';
        if (!print_translation(word)) {
            printf("not found\n");
        }
    }
    return 0;
}
```

```output for=ex4.c
loop
Schleife
poi
not found
string
Zeichenkette
```

`strcspn(line, "\n")` gives the length of the line. It also works for a last line without a `'\n'` at its end, where `strchr` would return a null pointer.
:::
:::

::: challenge 5 The way it was done before
Without `#embed`, one needs a program that turns a file into C source text. Write it as `ex5.c`. The program is called with a name for the array, for example `./ex5 logo < logo.bin`. (The `<` of the shell connects the file with the standard input.) It reads all bytes until the end and prints, for a file with `Hi!` and a new line,

```
static const unsigned char logo[] = {
    0x48, 0x69, 0x21, 0x0a,
};
static_assert(sizeof logo == 4);
```

- At most 12 bytes stand in one line. Each line begins with four spaces.
- The name must be a correct name in C: letters, digits and `_`, and no digit at the beginning. Otherwise, the program prints `bad name` and ends with 2. The same holds if there is no name.
- If the input is empty, an array would have no elements. Then print only `/* empty */`, and end with 0.

::: hint
You need to know *before* the first line whether there is at least one byte. Read the first one before the loop.
:::

::: hint
A counter of the bytes tells you when a new line begins: `count % 12 == 0`.
:::

::: solution
```c file=ex5.c std=c23 needs="gcc>=15" flags="-Wshadow -Wconversion" args="logo" input="Hi!\n"
#include <ctype.h>
#include <stdio.h>

[[nodiscard]] static bool is_name(const char *text)
{
    if (!isalpha((unsigned char)*text) && *text != '_') {
        return false;
    }
    for (; *text != '\0'; text++) {
        if (!isalnum((unsigned char)*text) && *text != '_') {
            return false;
        }
    }
    return true;
}

int main(int argc, char **argv)
{
    constexpr long PER_LINE = 12;

    if (argc != 2 || !is_name(argv[1])) {
        printf("bad name\n");
        return 2;
    }

    int byte = getchar();
    long count = 0;

    if (byte == EOF) {
        printf("/* empty */\n");
        return 0;
    }
    printf("static const unsigned char %s[] = {", argv[1]);
    for (; byte != EOF; byte = getchar()) {
        printf("%s0x%02x,", count % PER_LINE == 0 ? "\n    " : " ", (unsigned int)byte);
        count++;
    }
    printf("\n};\nstatic_assert(sizeof %s == %ld);\n", argv[1], count);
    return 0;
}
```

```output for=ex5.c
Hi!
static const unsigned char logo[] = {
    0x48, 0x69, 0x21, 0x0a,
};
static_assert(sizeof logo == 4);
```

```output for=ex5.c args="text" input="The quick brown fox\n"
The quick brown fox
static const unsigned char text[] = {
    0x54, 0x68, 0x65, 0x20, 0x71, 0x75, 0x69, 0x63, 0x6b, 0x20, 0x62, 0x72,
    0x6f, 0x77, 0x6e, 0x20, 0x66, 0x6f, 0x78, 0x0a,
};
static_assert(sizeof text == 20);
```

```output for=ex5.c args="2fast" input="x" exit=2
bad name
```

```output for=ex5.c args="nothing" input=""
/* empty */
```

The comma behind the last element is allowed in C, so no special case is needed for it. Compare the output with that of `xxd -i`, if you have it.
:::
:::

## Quiz [Core]

```quiz
Q: What happens if somebody ignores the result of a function with `[[nodiscard]]`?
- [ ] The program does not compile :: It is a warning. Only with `-Werror` does it become an error.
- [x] The compiler warns :: Yes. With `(void)` in front of the call, one can say that it is on purpose.
- [ ] The program stops at run time :: An attribute does not generate any check.
why: Attributes are notes for the compiler, not actions of the program.

Q: What does `#embed "logo.bin"` become?
- [ ] a string literal with the content of the file :: A list of numbers, and so without a `'\0'` at the end.
- [ ] a call that opens the file when the program starts :: The file is read while compiling. After that, nobody needs it.
- [x] a list of numbers with commas, one for each byte :: Yes. That is why it stands between the braces of an array.
why: The preprocessor only replaces text, and a list of numbers fits there.

Q: `unreachable()` stands at the end of a function. Once, the program does come there. What happens?
- [x] The behaviour is undefined :: Yes. The compiler has relied on the promise.
- [ ] The program stops with a message :: That is what `assert(false)` does, or UBSan in a test.
- [ ] The function returns 0 :: Nothing says that.
why: `unreachable` is a promise and not a check.

Q: Why is `[[fallthrough]];` better than a comment?
- [ ] It makes the program faster :: It changes nothing in the machine code.
- [ ] Without it, the next `case` would not be carried out :: It would, because there is no `break`.
- [x] It is part of the language, so every compiler reads it in the same way :: Yes. A comment was only read by some compilers, and only in certain wordings.
why: Comments are for people. Attributes are for people and compilers.

Q: You type `[[nodiscrad]]` by mistake. What do you notice?
- [ ] an error, and the file is not compiled :: Unknown attributes are allowed.
- [x] a warning at this place, and none at the calls :: Yes. The compiler ignores the unknown note.
- [ ] nothing at all :: GCC does warn that the attribute is ignored.
why: So read the warnings also at the declarations.
```

## Summary [Core]

::: summary
- Attributes in `[[...]]` are notes for the compiler. They do not change what a correct program does.
- `[[nodiscard]]` belongs in front of functions that report errors or fetch memory.
- `#embed` puts the bytes of a file into the program while compiling. For a string, add the 0 yourself.
- `__VA_OPT__(...)` appears only if a macro has further arguments.
- `unreachable()` checks nothing. A broken promise is undefined behaviour.

| To do this | Write this |
|---|---|
| a result must be used | `[[nodiscard("why")]] bool save(void);` |
| ignore it on purpose | `(void)save();` |
| do not use this any more | `[[deprecated("use x")]]` |
| the next `case` is meant | `[[fallthrough]];` |
| a parameter that is not needed | `[[maybe_unused]] int x` |
| a function that never returns | `[[noreturn]] void stop(void)` |
| a file as a string | `#embed "f.txt" suffix(, 0) if_empty(0)` |
| a comma only if needed | `__VA_OPT__(,) __VA_ARGS__` |
| else if a macro is defined | `#elifdef NAME` |
| is there such a header? | `#if __has_include(<x.h>)` |
:::

So much for the language itself. The standard library has grown, too. The next chapter shows how to add two numbers and learn in the same breath whether the result fits, how to count bits without a trick, and how to delete a password so that it is really gone.
