# C23 library

In April 2015, a researcher told Google about a mistake in Android phones. A video file could be built in such a way that it attacked the phone that opened it. About 950 million devices were affected, according to an estimate. The researcher sent repairs along with the report, and Google accepted them within 48 hours.

One of these repairs was four lines long. A video file consists of pieces, and each piece says how long it is. The part of Android that plays videos collected the subtitles from several pieces in one array. It already had `size` bytes of them. For the next piece, it needed memory for `size + chunk_size` bytes, and `chunk_size` came from the file. If this sum is too large for 32 bits, its upper part is lost, and a small number remains. Then too little memory is fetched, and the data is written past its end. So a check was put in front of it. (`SIZE_MAX` is the largest `size_t`. On these phones, it had 32 bits.)

```c
if (SIZE_MAX - chunk_size <= size) {
    return ERROR_MALFORMED;
}
```

You know this pattern: check *before* adding. It looks right, and it was accepted. At the end of July, Jordan Gruskovnjak at the company Exodus Intelligence read the four lines as well, and saw what was wrong. `size` had 32 bits. But `chunk_size` had **64**.

Here is the same thing with numbers. So that it behaves like the phone on your computer too, `uint32_t` and `UINT32_MAX` stand in place of `size_t` and `SIZE_MAX`:

```c file=check-by-hand.c
#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>

int main(void)
{
    uint32_t size = 1;
    uint64_t chunk_size = 0x1ffffffff;      /* from the file */

    if (UINT32_MAX - chunk_size <= size) {
        printf("refused\n");
        return 1;
    }

    uint32_t total = (uint32_t)(size + chunk_size);

    printf("accepted, total %" PRIu32 "\n", total);
    return 0;
}
```

```output for=check-by-hand.c
accepted, total 0
```

`chunk_size` is larger than `UINT32_MAX`, so the difference should be negative. But there are no negative numbers here: because `chunk_size` has 64 bits, the subtraction is made as `uint64_t`, and wraps around to a huge number. This is far more than `size`, so nothing is refused. Then the sum, 8,589,934,592, is cut to 32 bits, and 0 is left. The program fetches 0 bytes and writes billions into them.

Exodus told Google on 7 August. But the faulty repair was already on its way to the phones, and went on being sent. So on 13 August, Exodus told the public that the hole was still open. Google had to send a second repair.

In C23, the library can do this check. One line, for all types, and it cannot be fooled by different sizes. This chapter shows it, together with the other new functions of the library.

::: goals
- Calculate and learn at the same time whether the result fits
- Count and find bits with ready-made functions
- Copy and delete text safely with `strdup`, `memccpy` and `memset_explicit`
- Print numbers with exact sizes without `PRId32`
- Know from which version of the C library each of these exists
:::

## Which library do I have? [Core]

The compiler and the C library are two different things. GCC may be new and the library old. On Linux, the library is mostly **glibc**, the GNU C library. The command `ldd --version` prints its version. (`ldd` is a small tool that belongs to it.)

| New | since |
|---|---|
| `<stdckdint.h>` | GCC 14 (this header belongs to the compiler) |
| `strdup`, `strndup`, `memccpy` | for a very long time, but before C23 only as an addition of POSIX |
| `%b` in `printf` | glibc 2.35 |
| `char8_t` | glibc 2.36 |
| `%w32d` in `printf`, `0b` in `strtol` | glibc 2.38 |
| `<stdbit.h>` | glibc 2.39 |
| `memset_explicit`, `free_sized`, `free_aligned_sized` | glibc 2.43 |

Ubuntu 26.04 has GCC 15 and glibc 2.43, so everything in this chapter works there. In a program for others, you can ask for headers with `__has_include(<stdbit.h>)`.

## Calculating with a check: stdckdint.h [Core]

The name stands for "standard checked integers". There are three macros:

```c
bool ckd_add(result, a, b);     /* *result = a + b */
bool ckd_sub(result, a, b);     /* *result = a - b */
bool ckd_mul(result, a, b);     /* *result = a * b */
```

Each of them calculates with the true, mathematical value, as if there were no limits. Then it stores the result at the address `result`. It returns **`true` if the result did *not* fit**, and `false` if all is well. So the return value answers the question "was there an overflow?".

```c file=checked.c std=c23 needs="gcc>=14"
#include <stdckdint.h>
#include <stdint.h>
#include <stdio.h>

int main(void)
{
    int sum = 0;
    int8_t small = 0;
    unsigned int difference = 0;

    printf("%d", ckd_add(&sum, 2'000'000'000, 5));
    printf(" %d\n", sum);
    printf("%d\n", ckd_add(&sum, 2'000'000'000, 2'000'000'000));
    printf("%d\n", ckd_add(&small, 100, 100));
    printf("%d\n", ckd_sub(&difference, 3u, 5u));
    return 0;
}
```

```output for=checked.c
0 2000000005
1
1
1
```

- The first sum fits, so `false`, and `sum` contains it.
- The second one is 4 billion. That is too much for an `int`.
- The third one is 200. It would fit into an `int`, but the *target* is an `int8_t`, up to 127. The target decides.
- `3 - 5` is -2. This does not fit into an `unsigned int`. So wrapping around is found as well.

The three types may be different. This is exactly what was missing in the story:

```c file=check-c23.c std=c23 needs="gcc>=14"
#include <stdckdint.h>
#include <stdint.h>
#include <stdio.h>

int main(void)
{
    uint32_t size = 1;
    uint64_t chunk_size = 0x1ffffffff;
    uint32_t total = 0;

    if (ckd_add(&total, size, chunk_size)) {
        printf("refused\n");
        return 0;
    }
    printf("accepted\n");
    return 0;
}
```

```output for=check-c23.c
refused
```

And nothing is undefined, even with signed types. After an overflow, the target contains the lowest bits of the result, so the value that is left after wrapping around. Mostly you do not want to use it.

The most frequent use is the size of an array for `malloc`:

```c file=make-array.c std=c23 needs="gcc>=14"
#include <stdckdint.h>
#include <stdio.h>
#include <stdlib.h>

/* nullptr if there is not enough memory, or if the size does not fit */
[[nodiscard]] static double *make_table(size_t rows, size_t columns)
{
    size_t count = 0;
    size_t bytes = 0;

    if (ckd_mul(&count, rows, columns) || ckd_mul(&bytes, count, sizeof(double))) {
        return nullptr;
    }
    return malloc(bytes);
}

int main(void)
{
    double *good = make_table(100, 20);
    double *bad = make_table(5'000'000'000, 5'000'000'000);

    printf("%s\n", good != nullptr ? "made" : "refused");
    printf("%s\n", bad != nullptr ? "made" : "refused");
    free(good);
    free(bad);
    return 0;
}
```

```output for=make-array.c
made
refused
```

::: tip One rule for all sizes
Whenever a number from outside goes into a calculation, and the result goes into `malloc` or decides how much is copied, use `ckd_...`. These are the places where an overflow turns into an attack. In the rest of the program, you may go on calculating as before.
:::

In the second line, `count` is used, which the first line has just calculated. The `||` stops as soon as one of them reports an overflow. So several steps can be written one after the other, and the first problem ends the chain.

You know `__builtin_add_overflow` from GCC. The macros do the same thing, and are the form that every C23 compiler has. (They do not work for `char` without `signed` or `unsigned`, `bool`, enums and `_BitInt`.)

```quiz
Q: `if (ckd_mul(&bytes, n, 8)) { ... }` What belongs between the braces?
- [ ] the code that uses `bytes` :: Exactly then, `bytes` is wrong.
- [x] the treatment of the error :: Yes. `true` means: did not fit.
- [ ] nothing, the program stops by itself :: The macro only reports. You have to react.
why: Read it as "if there was an overflow".
```

## Counting and finding bits: stdbit.h [Core]

In [Advanced bitwise work](13-06-advanced-bitwise-work.md), you used `__builtin_popcount` and its relatives. They belong to GCC, and one of them is undefined for 0. Now there is a standard form in `<stdbit.h>`. All names begin with `stdc_`, and they work for every unsigned type:

```c file=bits.c std=c23 needs="gcc>=14"
#include <stdbit.h>
#include <stdio.h>

int main(void)
{
    unsigned int x = 0b0010'1000;

    printf("%u bits are 1\n", stdc_count_ones(x));
    printf("%u zeros at the right end\n", stdc_trailing_zeros(x));
    printf("%u zeros at the left end\n", stdc_leading_zeros(x));
    printf("%u bits are needed\n", stdc_bit_width(x));
    printf("%u is the power of two below, %u the one above\n",
           stdc_bit_floor(x), stdc_bit_ceil(x));
    printf("%d %d\n", stdc_has_single_bit(x), stdc_has_single_bit(64u));
    printf("%u\n", stdc_trailing_zeros(0u));
    return 0;
}
```

```output for=bits.c
2 bits are 1
3 zeros at the right end
26 zeros at the left end
6 bits are needed
32 is the power of two below, 64 the one above
0 1
32
```

```layers alt="The lowest 8 of the 32 bits of x, from bit 7 to bit 0: 0 0 1 0 1 0 0 0. Bits 5 and 3 are 1."
0 | 0 | **1** | 0 | **1** | 0 | 0 | 0
bit 7 | 6 | **5** | 4 | **3** | 2 | 1 | 0
```

Compare the output with the picture. The three zeros at the right end are bits 0, 1 and 2. The highest 1 is at bit 5, so six bits are needed. At the left end, there are 26 zeros, because `x` has 32 bits.

The last line shows an improvement: for 0, the answer is 32, "all of them are zeros". With `__builtin_ctz(0)`, the behaviour would be undefined.

| Question | Function |
|---|---|
| How many bits are 1, or 0? | `stdc_count_ones(x)`, `stdc_count_zeros(x)` |
| How many zeros are at the right, at the left? | `stdc_trailing_zeros(x)`, `stdc_leading_zeros(x)` |
| Where is the first 1 from the right? | `stdc_first_trailing_one(x)`, counted from 1, and 0 if there is none |
| How many bits does the number need? | `stdc_bit_width(x)` |
| Is it a power of two? | `stdc_has_single_bit(x)` |
| the next power of two below, above (`x` itself, if it is one) | `stdc_bit_floor(x)`, `stdc_bit_ceil(x)` |

The type matters: `stdc_leading_zeros` of an `unsigned char` with the value 1 is 7, and of an `unsigned int` 31.

The header also answers an old question: in which order are the bytes stored? You had to find that out with a pointer or a union. Now the preprocessor knows it:

```c file=order.c std=c23 needs="gcc>=14"
#include <stdbit.h>
#include <stdio.h>

int main(void)
{
#if __STDC_ENDIAN_NATIVE__ == __STDC_ENDIAN_LITTLE__
    printf("the lowest byte comes first\n");
#elif __STDC_ENDIAN_NATIVE__ == __STDC_ENDIAN_BIG__
    printf("the highest byte comes first\n");
#else
    printf("something else\n");
#endif
    return 0;
}
```

```output for=order.c
the lowest byte comes first
```

::: in-firmware Finding the next task in one step
A small operating system for chips has, for example, 32 levels of importance. In a variable `ready`, each level has one bit, and it is 1 if there is something to do. Bit 31 is the most important one. Which level is next? A loop would need up to 32 steps, and a different time each time. But the highest 1 is at bit `31 - stdc_leading_zeros(ready)`. That is one step, because a Cortex-M3 has an instruction for counting these zeros (`clz`).

But look at your library first: `<stdbit.h>` is not in every C library for chips. If it is missing, `__builtin_clz` remains, with its exception for 0.
:::

## Text and memory [Core]

### strdup and strndup

You may know `strdup` from [Dynamic memory](07-02-dynamic-memory.md). It fetches memory, copies a text into it, and returns the address. `strndup(text, n)` copies at most `n` characters and always adds the `'\0'`. Now they are also there with `-std=c23`:

```c file=copies.c std=c23 needs="gcc>=14"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(void)
{
    char *whole = strdup("pumpkin");
    char *piece = strndup("pumpkin", 4);

    if (whole != nullptr && piece != nullptr) {
        printf("%s %s\n", whole, piece);
    }
    free(whole);
    free(piece);
    return 0;
}
```

```output for=copies.c
pumpkin pump
```

### memccpy: copy until a certain byte

How do you copy a text into an array that may be too small? `strcpy` does not check. `strncpy` leaves out the `'\0'` if the text is too long. `snprintf` works, but has to be asked afterwards whether everything fitted. `memccpy` is an old function from Unix that is now in the standard. (Note the two `c` in the name.)

```c
void *memccpy(void *to, const void *from, int c, size_t n);
```

It copies byte by byte until it has copied the byte `c`, but at most `n` bytes. If it found `c`, it returns the address behind it in the target. If not, it returns a null pointer. With `'\0'` as `c`, this is a copy of a text with a check:

```c file=fits.c std=c23 needs="gcc>=14"
#include <stdio.h>
#include <string.h>

static void set_name(const char *text)
{
    char name[8] = "";

    if (memccpy(name, text, '\0', sizeof name) == nullptr) {
        name[sizeof name - 1] = '\0';
        printf("%s (cut off)\n", name);
        return;
    }
    printf("%s\n", name);
}

int main(void)
{
    set_name("pump");
    set_name("temperature");
    return 0;
}
```

```output for=fits.c
pump
tempera (cut off)
```

If the text is too long, there is no `'\0'` in the array. So the first line inside the `if` must put one there.

The result is the address *behind* the `'\0'`. So one also knows where the next text could be written. You will use that in exercise 5.

### memset_explicit: really deleting

A program has checked a password, and wants to delete it from memory before it goes on. But the optimiser sees a `memset` whose result nobody reads, and may remove it. (There is a story about that in [What the optimiser may do](09-02-what-the-optimiser-may-do.md).) `memset_explicit` does the same as `memset`, but it must never be left out:

```c file=forget.c std=c23 needs="gcc>=15" part
#include <stdio.h>
#include <string.h>

bool ask_normal(void)
{
    char password[32] = "";
    bool right = fgets(password, sizeof password, stdin) != nullptr
                 && strcmp(password, "tulip\n") == 0;

    memset(password, 0, sizeof password);
    return right;
}

bool ask_explicit(void)
{
    char password[32] = "";
    bool right = fgets(password, sizeof password, stdin) != nullptr
                 && strcmp(password, "tulip\n") == 0;

    memset_explicit(password, 0, sizeof password);
    return right;
}
```

In the machine code, we look only at the lines with the two function names and with calls:

```console needs="gcc>=15"
$ gcc -std=c23 -O2 -S -o - forget.c | grep -E '^ask|call'
ask_normal:
	call	fgets@PLT
	call	strcmp@PLT
	call	__stack_chk_fail@PLT
ask_explicit:
	call	fgets@PLT
	call	strcmp@PLT
	call	__memset_explicit_chk@PLT
	call	__stack_chk_fail@PLT
```

After the call of `strcmp`, nothing deletes anything in the first function. The password stays in memory. In the second one, there is one more call at the end. (`_chk` is the version that also checks the size of the array. `__stack_chk_fail` is only called if the stack was damaged.)

### free_sized

`free_sized(p, size)` is a `free` to which you also tell how large the memory was. For memory from `aligned_alloc`, there is `free_aligned_sized(p, alignment, size)`. What is this good for?

- The heap does not have to look up the size. This can save a little time.
- It *may* compare the size with its own notes, and find mistakes in this way.

But it does not have to. And if the size is wrong, the behaviour is undefined. A test with glibc 2.43 did not notice a wrong size, and neither did AddressSanitizer in GCC 15. So the function is mainly for programs that bring their own heap and use the size there. For everything else, stay with `free`.

## Printing and reading [Core]

For numbers with an exact size, you needed macros such as `PRId32` in the middle of the text. C23 has a length for them: `w` and the number of bits. And `b` prints in binary:

```c file=print.c std=c23 needs="gcc>=14" sanitize-off="AddressSanitizer of GCC 15 does not know %w yet and prints a warning"
#include <stdint.h>
#include <stdio.h>

int main(void)
{
    int32_t temperature = -5;
    uint8_t status = 0b1100'1000;
    uint64_t bytes = 5'000'000'000;

    printf("%w32d\n", temperature);
    printf("%w64u\n", bytes);
    printf("%b %#b %08b\n", status, status, 5);
    printf("%w8x\n", status);
    return 0;
}
```

```output for=print.c
-5
5000000000
11001000 0b11001000 00000101
c8
```

- `%w32d` is for an `int32_t`, `%w64u` for a `uint64_t`, and `%w8x` prints a `uint8_t` in hex. For the "fast" types, there is `wf`: `%wf16u` for a `uint_fast16_t`.
- `%b` is binary, `%#b` with `0b` in front, and `%08b` with zeros up to eight places.

`scanf` knows these lengths, too, and `%b` as well. And `strtol` with base 0 or 2 now understands `0b101`.

(There is a new macro for binary, `PRIb32`, in `<inttypes.h>`. It is for those who want to stay with the old form.)

## UTF-8 gets a type: char8_t [Core]

`u8"é"` is a text in UTF-8, whatever the settings of the compiler are. In C17, its elements were `char`. But whether `char` has a sign depends on the system, and so the bytes above 127 were sometimes negative. In C23, the elements are `char8_t`, a new name for `unsigned char`, from `<uchar.h>`:

```c file=utf8.c std=c23 needs="gcc>=14"
#include <stdio.h>
#include <uchar.h>

int main(void)
{
    const char8_t word[] = u8"né";

    for (size_t i = 0; word[i] != 0; i++) {
        printf("%d ", word[i]);
    }
    printf("\n%s\n", (const char *)word);
    return 0;
}
```

```output for=utf8.c
110 195 169
né
```

`n` is one byte, and `é` two: 195 and 169. As a signed `char`, they would be -61 and -87.

For `printf` and `strlen`, one needs a cast now, because they expect `char`. So `const char *text = u8"né";` gives a warning in C23: the types do not match. If your source files are in UTF-8 anyway, as is usual today, a normal `"né"` is enough, and you do not need `char8_t` at all. It is useful if you want to say in the *type*: this is UTF-8, and nothing else.

::: mental-model The toolbox gets the good tools
For years, every workshop had made some tools of its own: one for "does it fit?", one for "delete, and really", one for counting bits. They all worked a little differently, and some had a sharp edge that only the maker knew. The new standard has collected the best of them, given them one shape and one name, and put them into the box that everybody gets.

**Where this breaks down:** not everybody has the new box yet. With a hammer, you see at once that it is missing. With a function, you notice it only while linking or compiling on another computer.
:::

## Mistakes everyone makes [Core]

::: mistake Reading the answer of ckd_add the wrong way round
```c file=wrong-way.c std=c23 needs="gcc>=14" broken
#include <stdckdint.h>
#include <stdio.h>

int main(void)
{
    int total = 0;

    /* BROKEN - do not copy */
    if (ckd_add(&total, 40, 2)) {
        printf("total %d\n", total);
    } else {
        printf("too large\n");
    }
    return 0;
}
```

```output for=wrong-way.c
too large
```

**What you see:** 42 is said to be too large. There is no warning.

**Why:** many functions return `true` for success. These return `true` for *overflow*.

**How to avoid it:** put the error first: `if (ckd_add(...)) { return error; }`. After that, the good way goes on without an `else`.
:::

::: mistake Checking too late
```c
if (ckd_add(&bytes, count * sizeof(int), 16)) {     /* BROKEN - do not copy */
```

**What you see:** with a large `count`, the check is passed, and too little memory is fetched.

**Why:** `count * sizeof(int)` is an ordinary multiplication. It has already wrapped around before `ckd_add` sees its result.

**The fixed version:** each step needs its own check: `if (ckd_mul(&bytes, count, sizeof(int)) || ckd_add(&bytes, bytes, 16))`. (The target may also be one of the two values.)

**How to avoid it:** in the arguments of `ckd_...`, there should be only variables and constants, and no `+` or `*`.
:::

Some shorter ones:

- **`stdc_first_trailing_one` counts from 1.** For the *number* of the bit, take `stdc_trailing_zeros`.
- **`stdc_count_ones(x)` with an `int`.** Only unsigned types are allowed.
- **`memccpy` without looking at the result.** Then you do not know whether there is a `'\0'`.
- **`implicit declaration of function 'memset_explicit'`.** The library is too old. Up to glibc 2.42, there is `explicit_bzero(p, n)` from `<string.h>` with `-std=gnu17`.

::: wondering
**Is `ckd_add` slower than `+`?** Hardly. The processor remembers after each addition whether there was an overflow. You have seen the instruction for asking, `seto`, in the chapter about inline assembly. So it is often one more instruction and a jump.

**Should I use it for every addition?** No. Use it where a value comes from outside, and where sizes of memory are calculated. For a loop counter up to 10, it only makes the program harder to read.

**Why was `strdup` not in the standard for so long?** The functions of the old library never fetch memory for the caller, except for `malloc` and its relatives. The committee did not want to change this rule. But everybody used `strdup` all the same, so they finally took it in.
:::

## More that is new [Deeper]

- **Time.** `gmtime_r` and `localtime_r` write into a structure of yours, and `timegm` turns a UTC time into a `time_t`. All three have been known from Unix for a long time.
- **Mathematics.** `sinpi`, `cospi`, `exp10`, `roundeven`, `fmaximum` and many more. They came into glibc one after the other, from 2.35 to 2.43.
- **`memalignment(p)`** tells the largest power of two by which an address is divisible (glibc 2.43).
- **`strchr`, `strstr`, `bsearch` and others** now return an address with `const` if the text was `const`. More about this in the next chapter.

A program that uses three of them. The number is a moment in seconds since 1970, and `roundeven` rounds a half to the *even* neighbour, so 2.5 becomes 2, and 3.5 becomes 4:

```c file=time.c std=c23 needs="gcc>=15" flags="-lm"
#include <math.h>
#include <stdio.h>
#include <time.h>

int main(void)
{
    time_t moment = 951'782'400;
    struct tm parts = {};

    if (gmtime_r(&moment, &parts) == nullptr) {
        return 1;
    }
    printf("%d-%02d-%02d\n", parts.tm_year + 1900, parts.tm_mon + 1, parts.tm_mday);
    printf("%d\n", timegm(&parts) == moment);
    printf("%.1f %.1f\n", roundeven(2.5), roundeven(3.5));
    return 0;
}
```

```output for=time.c
2000-02-29
1
2.0 4.0
```

## The exact rules [Expert]

- `ckd_add` and the others are type-generic *macros*. The result pointer must point to a modifiable integer type that is not `bool`, plain `char`, a bit-precise type or an enumerated type. The same holds for the two values.
- For each `stdc_` macro, there are also functions for fixed types, with the endings `_uc`, `_us`, `_ui`, `_ul` and `_ull`: `stdc_count_ones_ui(x)`.
- `stdc_bit_ceil(x)` for a value that is too large for a next power of two gives 0 in C23.
- `memccpy` with areas that overlap is undefined, as with `memcpy`.
- `memset_explicit` cannot delete copies that are in registers, in other places on the stack or in a file. The standard says that its purpose is to make the information inaccessible, and does not promise more.
- `free_sized(p, size)` may only be used for memory from `malloc`, `calloc` or `realloc`, with exactly the size that was asked for. For `calloc`, this is the product.
- Freestanding implementations must have `<stdbit.h>` and `<stdckdint.h>` in C23, because both need no operating system.

## Exercises [Core]

Save your answers in `my-work/13-21/`, and check them from there with
`python3 ../../tools/try.py 13-21 1`. The script uses `-std=c23`, and you need GCC 14 and glibc 2.39 or newer.

::: exercise 1 Predict, then change the target
What does this program print?

```c file=ex1-start.c std=c23 needs="gcc>=14"
#include <stdckdint.h>
#include <stdint.h>
#include <stdio.h>

int main(void)
{
    uint8_t total = 0;

    printf("%d ", ckd_add(&total, 200, 50));
    printf("%d\n", total);
    printf("%d ", ckd_add(&total, total, 50));
    printf("%d\n", total);
    return 0;
}
```

```output for=ex1-start.c predict
0 250
1 44
```

Change the type of `total` so that both sums fit. It should be the smallest one that is large enough. Save it as `ex1.c`. The program should print `0 250` and `0 300`.

::: hint
The largest `uint8_t` is 255. What is left of 300 if it wraps around at 256?
:::

::: solution
```c file=ex1.c std=c23 needs="gcc>=14" flags="-Wshadow"
#include <stdckdint.h>
#include <stdint.h>
#include <stdio.h>

int main(void)
{
    uint16_t total = 0;

    printf("%d ", ckd_add(&total, 200, 50));
    printf("%d\n", total);
    printf("%d ", ckd_add(&total, total, 50));
    printf("%d\n", total);
    return 0;
}
```

```output for=ex1.c
0 250
0 300
```

In the first program, 300 - 256 = 44 remains, and the return value 1 reports it. (An `int16_t` would be large enough, too. It has the same size.)
:::
:::

::: exercise 2 Fill in the bits
A device has 8 lamps. In `lamps`, each lamp has a bit. Complete the four lines with functions from `<stdbit.h>`. Save it as `ex2.c`.

```c file=ex2-starter.c std=c23 needs="gcc>=14" starter
#include <stdbit.h>
#include <stdint.h>
#include <stdio.h>

static void report(uint8_t lamps)
{
    unsigned int on = 0;        /* how many lamps are on? */
    unsigned int off = 0;       /* how many are off? */
    unsigned int first = 0;     /* the lowest bit that is 1, counted from 0 */
    bool alone = false;         /* is exactly one lamp on? */

    printf("%u on, %u off", on, off);
    if (on > 0) {
        printf(", first %u", first);
    }
    printf("%s\n", alone ? ", alone" : "");
}

int main(void)
{
    report(0b0110'0100);
    report(0b0001'0000);
    report(0);
    return 0;
}
```

It should print

```
3 on, 5 off, first 2
1 on, 7 off, first 4, alone
0 on, 8 off
```

::: hint
The functions look at the type. `lamps` has 8 bits, so they count within these 8.
:::

::: solution
```c file=ex2.c std=c23 needs="gcc>=14" flags="-Wshadow -Wconversion"
#include <stdbit.h>
#include <stdint.h>
#include <stdio.h>

static void report(uint8_t lamps)
{
    unsigned int on = stdc_count_ones(lamps);
    unsigned int off = stdc_count_zeros(lamps);
    unsigned int first = stdc_trailing_zeros(lamps);
    bool alone = stdc_has_single_bit(lamps);

    printf("%u on, %u off", on, off);
    if (on > 0) {
        printf(", first %u", first);
    }
    printf("%s\n", alone ? ", alone" : "");
}

int main(void)
{
    report(0b0110'0100);
    report(0b0001'0000);
    report(0);
    return 0;
}
```

```output for=ex2.c
3 on, 5 off, first 2
1 on, 7 off, first 4, alone
0 on, 8 off
```

With an `unsigned int` as the parameter, `off` would be 29 in the first line. The number of zeros at the right end is the same as the number of the lowest 1, counted from 0.
:::
:::

::: exercise 3 The total that is too small
This program calculates how much memory a picture needs: width times height times 4 bytes, plus 54 bytes for the header. Everything must fit into a `uint32_t`. The check is there, but it does not find the overflow. Repair it. Save it as `ex3.c`.

```c file=ex3-starter.c std=c23 needs="gcc>=14" starter
#include <stdckdint.h>
#include <stdint.h>
#include <stdio.h>

static void show_size(uint32_t width, uint32_t height)
{
    uint32_t bytes = 0;

    if (ckd_add(&bytes, width * height * 4, 54)) {
        printf("too large\n");
    } else {
        printf("%u bytes\n", bytes);
    }
}

int main(void)
{
    show_size(100, 50);
    show_size(65536, 16384);
    show_size(40000, 40000);
    return 0;
}
```

It should print `20054 bytes` and then twice `too large`.

::: hint
Which of the calculations is done by `ckd_add`, and which ones are done before?
:::

::: solution
```c file=ex3.c std=c23 needs="gcc>=14" flags="-Wshadow -Wconversion"
#include <stdckdint.h>
#include <stdint.h>
#include <stdio.h>

static void show_size(uint32_t width, uint32_t height)
{
    uint32_t bytes = 0;

    if (ckd_mul(&bytes, width, height)
        || ckd_mul(&bytes, bytes, 4)
        || ckd_add(&bytes, bytes, 54)) {
        printf("too large\n");
    } else {
        printf("%u bytes\n", bytes);
    }
}

int main(void)
{
    show_size(100, 50);
    show_size(65536, 16384);
    show_size(40000, 40000);
    return 0;
}
```

```output for=ex3.c
20054 bytes
too large
too large
```

65536 times 16384 times 4 is exactly 2 to the power of 32, so 0 was left, and the program said "54 bytes". With 40000 times 40000, the result has 6.4 billion, and a wrong number came out that looks quite normal.
:::
:::

::: exercise 4 From an empty file
Write `ex4.c`, a small calculator that never gives a wrong result without saying so. It reads lines such as `12 * 3` from the input until the end: a number, an operator (`+`, `-` or `*`), and a second number, with spaces between them. The numbers are `int64_t`. For each line, it prints the result, or `too large` if it does not fit into an `int64_t`, or `not understood` if the line has another form. For the input

```
12 * 3
9223372036854775807 + 1
-9223372036854775808 - 0
4 / 2
```

it prints `36`, `too large`, `-9223372036854775808` and `not understood`. A line has at most 98 characters. The numbers in the input themselves always fit.

::: hint
Read the line with `fgets`, and take it apart with `sscanf`. `%w64d` reads an `int64_t`, and `" %c"` one character after spaces.
:::

::: hint
A `switch` over the operator with three `case`, each with one of the three macros.
:::

::: solution
```c file=ex4.c std=c23 needs="gcc>=14" flags="-Wshadow -Wconversion" input="12 * 3\n9223372036854775807 + 1\n-9223372036854775808 - 0\n4 / 2\n"
#include <inttypes.h>
#include <stdckdint.h>
#include <stdint.h>
#include <stdio.h>

enum outcome { FINE, TOO_LARGE, NOT_UNDERSTOOD };

[[nodiscard]] static enum outcome calculate(int64_t a, char sign, int64_t b, int64_t *result)
{
    bool overflow = false;

    switch (sign) {
    case '+': overflow = ckd_add(result, a, b); break;
    case '-': overflow = ckd_sub(result, a, b); break;
    case '*': overflow = ckd_mul(result, a, b); break;
    default:  return NOT_UNDERSTOOD;
    }
    return overflow ? TOO_LARGE : FINE;
}

int main(void)
{
    char line[100] = {};

    while (fgets(line, sizeof line, stdin) != nullptr) {
        int64_t a = 0;
        int64_t b = 0;
        int64_t result = 0;
        char sign = '?';
        enum outcome outcome = NOT_UNDERSTOOD;

        if (sscanf(line, "%" SCNd64 " %c %" SCNd64, &a, &sign, &b) == 3) {
            outcome = calculate(a, sign, b, &result);
        }
        switch (outcome) {
        case FINE:           printf("%" PRId64 "\n", result); break;
        case TOO_LARGE:      printf("too large\n"); break;
        case NOT_UNDERSTOOD: printf("not understood\n"); break;
        }
    }
    return 0;
}
```

```output for=ex4.c
12 * 3
36
9223372036854775807 + 1
too large
-9223372036854775808 - 0
-9223372036854775808
4 / 2
not understood
```

```output for=ex4.c input="hello\n3037000500 * 3037000500\n5 - 8\n"
hello
not understood
3037000500 * 3037000500
too large
5 - 8
-3
```

The solution uses the older macros `SCNd64` and `PRId64`, so that it also works with an older library. `%w64d` does the same.
:::
:::

::: challenge 5 A text builder that cannot overflow
Write `ex5.c` with this structure and function:

```c
struct builder {
    char *next;         /* here the next text begins */
    char *end;          /* address behind the array */
    bool cut;           /* was something cut off? */
};

/* Adds a text. If there is not enough room, it takes as much as fits. */
void append(struct builder *b, const char *text);
```

Use `memccpy`, and neither `strlen` nor `strcat`. The array always contains a correct string, also after a text was cut off. After that, further texts are ignored.

The program gets its texts as arguments, puts them together in an array of 16 bytes (so at most 15 characters), and prints the result in square brackets. If something was cut off, it prints `cut` in a second line. For `./ex5 sun flower seed`, it prints `[sunflowerseed]`, and for `./ex5 temper ature sensor`

```
[temperaturesens]
cut
```

::: hint
At the beginning, `next` points to the first element, and `end` behind the last one. For `n`, take `end - next`.
:::

::: hint
If `memccpy` found the `'\0'`, it returns the address behind it. The next text has to begin *on* this `'\0'`.
:::

::: hint
If it returns a null pointer, the array is full up to its last byte. Which byte must become `'\0'`, and where must `next` point after that?
:::

::: solution
```c file=ex5.c std=c23 needs="gcc>=14" flags="-Wshadow -Wconversion" args="temper ature sensor"
#include <stdio.h>
#include <string.h>

struct builder {
    char *next;         /* here the next text begins */
    char *end;          /* address behind the array */
    bool cut;           /* was something cut off? */
};

/* Adds a text. If there is not enough room, it takes as much as fits. */
static void append(struct builder *b, const char *text)
{
    if (b->cut) {
        return;
    }

    char *behind = memccpy(b->next, text, '\0', (size_t)(b->end - b->next));

    if (behind == nullptr) {
        b->next = b->end - 1;
        *b->next = '\0';
        b->cut = true;
    } else {
        b->next = behind - 1;
    }
}

int main(int argc, char **argv)
{
    char text[16] = {};
    struct builder b = {.next = text, .end = text + sizeof text};

    for (int i = 1; i < argc; i++) {
        append(&b, argv[i]);
    }
    printf("[%s]\n", text);
    if (b.cut) {
        printf("cut\n");
    }
    return 0;
}
```

```output for=ex5.c
[temperaturesens]
cut
```

```output for=ex5.c args="sun flower seed"
[sunflowerseed]
```

```output for=ex5.c args="exactly fifteen !"
[exactlyfifteen!]
```

```output for=ex5.c args="exactly fifteen ! x"
[exactlyfifteen!]
cut
```

`next` always points to the `'\0'`, so there is always room for at least one byte, and `end - next` is never 0. No text is ever searched for its end a second time.
:::
:::

## Quiz [Core]

```quiz
Q: `uint8_t r; bool x = ckd_add(&r, 100, 100);` What are `x` and `r`?
- [ ] `true`, and `r` is 44 :: 200 is not more than 255.
- [x] `false`, and `r` is 200 :: Yes. The *target* is a `uint8_t`, and 200 fits into it.
- [ ] `true`, because `int` constants do not fit into `uint8_t` :: Only the result counts.
why: The macros calculate exactly, and then ask whether the result fits into the target.

Q: Why was the check `SIZE_MAX - chunk_size <= size` not enough?
- [ ] It should have been `<` :: This would only shift the limit by one.
- [ ] `SIZE_MAX` was wrong :: It was right for a 32-bit system.
- [x] `chunk_size` had more bits than `size`, so the subtraction wrapped around :: Yes. The pattern only works if the value is not larger than the maximum.
why: A check by hand silently assumes something about the types.

Q: What does `stdc_trailing_zeros(x)` give for `x = 0b1'0000`?
- [x] 4 :: Yes. Four zeros at the right end, so the lowest 1 is bit 4.
- [ ] 5 :: That would be `stdc_first_trailing_one`, which counts from 1.
- [ ] 27 :: Those are the zeros at the left end.
why: "Trailing" is the end, on the right.

Q: Why is there `memset_explicit` if there is `memset`?
- [ ] It is faster :: Speed is not the point.
- [x] A `memset` whose result nobody reads may be removed by the optimiser :: Yes. For passwords, this would be bad.
- [ ] It can also delete registers :: Not even that is promised.
why: "Explicit" says: do it, even if it seems useless.

Q: Your program uses `<stdbit.h>`. On another computer with GCC 14, the compiler says `No such file or directory`. Why?
- [ ] `-std=c23` is missing :: The header would be found all the same.
- [ ] GCC 14 is too old for it :: The header does not belong to GCC.
- [x] The C library there is older than 2.39 :: Yes. The compiler and the library have versions of their own.
why: `gcc --version` and `ldd --version` are two different questions.
```

## Summary [Core]

::: summary
- `ckd_add`, `ckd_sub` and `ckd_mul` return `true` if the result did not fit. The target decides, and the types may differ.
- Check every single step. No `*` inside the arguments.
- `<stdbit.h>` counts and finds bits, also for 0, and knows the order of the bytes.
- `memccpy` with `'\0'` copies a text and says whether it fitted.
- `memset_explicit` is never removed by the optimiser.
- The compiler and the C library have different versions.

| To do this | Write this |
|---|---|
| add with a check | `if (ckd_add(&sum, a, b)) { /* too large */ }` |
| count the ones | `stdc_count_ones(x)` |
| number of the lowest 1 | `stdc_trailing_zeros(x)` |
| copy a text into new memory | `strdup(text)`, `strndup(text, n)` |
| copy a text into an array | `memccpy(to, from, '\0', sizeof to)` |
| delete a secret | `memset_explicit(p, 0, size)` |
| print an `int32_t`, a `uint8_t` in binary | `%w32d`, `%w8b` |
| byte order | `__STDC_ENDIAN_NATIVE__` |
| version of the library | `ldd --version` |
:::

Up to now, everything was new and came *in addition*. But C23 has also changed and removed a few old things. The last chapter about C23 shows which old programs notice it.
