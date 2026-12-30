# Part 7 wrap-up

A colleague sends you a file. The program that should read it says "broken". The editor shows only strange signs. What is really in it?

For such a situation, there is a kind of tool that is nearly as old as the computer. It shows the *bytes* of a file, without guessing what they mean: on the left the place, in the middle the numbers in hex, on the right the same thing as characters. Whoever has got used to it sees at one glance whether a file is a picture, whether lines end as in Windows, or where the damage begins:

```console
$ printf 'Hi!\r\n\0\0\001\002Zo\303\253\n' > strange.bin
$ od -A x -t x1z strange.bin
000000 48 69 21 0d 0a 00 00 01 02 5a 6f c3 ab 0a        >Hi!......Zo...<
00000E
```

(The first line creates a small file with a few strange bytes: `\001` and `\303` in the shell's `printf` stand for bytes in octal. The second line shows this file with the tool `od`. You need not remember its options. Older versions of `od` write the `E` in the last line as a small `e`.)

This is called a **hex dump**. In this wrap-up, you write such a tool yourself. And because it can show any memory, you use it on your own program at once, and look at an array, a text and a `double` as they really lie there.

::: goals
- Write a tool that shows bytes clearly
- Work with any data, through a pointer and a length
- Read input of any size with memory that grows, and give everything back
- Find out which chapters deserve a second look
:::

## What you can do now [Core]

| Can you ... | If not, look here |
|---|---|
| say where a `static` variable lives, and where one from `malloc`? | [How memory behaves](07-01-how-memory-behaves.md) |
| write a `malloc` for 20 `double`s without thinking? | [Dynamic memory](07-02-dynamic-memory.md) |
| say what is wrong with `p = realloc(p, n)`? | [Growing memory safely](07-03-growing-memory-safely.md) |
| say for each pointer who has to free it? | [Ownership and memory bugs](07-04-ownership-and-memory-bugs.md) |
| read "definitely lost" in Valgrind? | [Ownership and memory bugs](07-04-ownership-and-memory-bugs.md) |
| explain how a function finds its way back? | [The stack up close](07-05-the-stack-up-close.md) |
| say what fragmentation is? | [How a heap works](07-06-how-a-heap-works.md) |
| get an `int` out of a row of bytes safely? | [Alignment](07-07-alignment.md) |
| say why it is faster to go through a grid row by row than column by column? | [Virtual memory and cache](07-08-virtual-memory-and-cache.md) |

## Project: a hex dump tool [Core]

### What it does

The tool reads *everything* from its standard input into the memory, and then prints it. Each line shows 16 bytes:

```console continue setup="gcc -std=c17 ex1.c -o ex1"
$ ./ex1 < strange.bin
00000000  48 69 21 0d 0a 00 00 01  02 5a 6f c3 ab 0a        |Hi!......Zo...|
0000000e
```

- First the place of the first byte in hex, 8 digits (`%08zx`), and two spaces.
- Then the bytes, each with two hex digits and a space. After the eighth, there is one additional space.
- Then a space, and between two `|` the same bytes as characters. Everything that is not a printable ASCII character becomes a point.
- The last line may have fewer bytes. Then spaces fill the gap, so that the `|` stands in the right column.
- At the end comes a closing line: the place directly behind the last byte that was shown, in hex. If everything is shown, this is the total number of bytes.
- If the input is empty, only the closing line `00000000` is printed.

### Options

| Call | Meaning |
|---|---|
| `./ex1 < file` | everything |
| `./ex1 -n 32 < file` | only the first 32 bytes |
| `./ex1 -s 16 < file` | skip the first 16 bytes. The places are still counted from the beginning. |

Both options can be combined, in any order. The numbers may be from 0 to 1,000,000,000. Everything else is wrong: another option, or an option without a number behind it. Then it prints one line on `stderr` that shows the right call, and returns 1. (How you word it is up to you.) If there is not enough memory, it says so on `stderr`, and also returns 1.

### The plan

Three functions do the main work, each with a clear task. (Two small ones for the options come later.)

| Function | Task | Owner of the memory |
|---|---|---|
| `unsigned char *read_all(size_t *size)` | reads the whole input. Hands back `NULL` if there is not enough memory. | gives it away: the caller frees it |
| `void dump_line(size_t place, const unsigned char *data, size_t count)` | prints one line with at most 16 bytes | only borrows |
| `void dump(const void *data, size_t size, size_t first_place)` | prints a whole area and the closing line. `first_place` is the number that is shown for its first byte: 0, or with `-s 16` the 16. | only borrows |

`dump` gets a `const void *`. So it can show *everything*: the content of a file, but also a variable of your own program.

```flow alt="Read a piece of the input into the buffer. Is the buffer full? Then double it with realloc. Is the input at its end? Then the caller gets the buffer and its size."
Read a piece with `fread` -> Is the input at its end? -no-> Is the buffer full? -yes-> Double it with `realloc` -> Read a piece with `fread`
Is the buffer full? -no-> Read a piece with `fread`
Is the input at its end? -yes-> Hand over the buffer and its size [good]
```

### Reading bytes, not lines

The input may contain zeros, so `fgets` is not suitable: with it, you could not say how many bytes have really arrived. There is a function for raw bytes:

`size_t n = fread(buffer, 1, count, stdin);`

The `1` is the size of one element: a byte. So this reads at most `count` bytes, stores them from the address `buffer` on, and hands back how many there really were. The next call continues in the input where the last one stopped. But where the new bytes go is up to you: behind the old ones, so to `buffer + used`, and there is room for only `capacity - used` of them:

```layers alt="The buffer with a capacity of 256 bytes. The first 100 are used. The next ones go to buffer plus used, and there is room for 156."
Part of the buffer | place 0 to 99 | place 100 to 255
Contains | the bytes so far | nothing yet
In the program | `used` is 100 | the new ones go here: `buffer + used`, at most `capacity - used` = 156
```

If the number is smaller than `count`, the input is at its end, or there was an error. This tool treats both in the same way: it shows what it has got. (You will learn more about `fread` in [Part 9](09-18-binary-files-and-positions.md).) On Linux, the program gets every byte unchanged. (On Windows, the library would turn `\r\n` into `\n` first. In our Linux environment, you need not think about that.)

::: mental-model A row of small photographs
A hex dump is like a page with all the photos of a day next to each other, small and without any text. Nobody has written down what is on them. But somebody with practice finds the damaged one at once.

**Where this breaks down:** in a photo, you recognise faces without having to learn it. With a hex dump, you have to know what you expect. `e8 03 00 00` becomes the number 1000 only if you know that an `int` begins there.
:::

### Step by step

1. **One line.** `dump_line` with fixed data from an array. First 16 bytes, then 5, then 0.
2. **An area.** `dump` calls `dump_line` for every 16 bytes. Try it with an `int` array and a text.
3. **Reading.** `read_all` with a buffer that begins with 256 bytes and doubles.
4. **The options.** Two small functions. `bool parse_size(const char *text, size_t *result)` works like [`parse_int`](06-13-safe-input.md). `bool parse_options(int argc, char *argv[], size_t *skip, size_t *limit)` goes through `argv` and stores the numbers behind `-s` and `-n` through the two pointers. It hands back `false` if something is wrong. In `main`, both variables get a value first that is right if the option is missing: 0 for `skip`, and the largest possible `size_t` for `limit`.
5. **The enemies.** Empty input, exactly 16 bytes, 17 bytes (if you type the input, the Enter key counts as well: it is the byte `0a`), `-s` beyond the end, `-n 0`, a file of 10 MB. (`head -c 10000000 /dev/zero > large.bin` makes one: `/dev/zero` delivers zeros without an end, and `head -c` takes the first 10 million bytes of them.) And everything once with Valgrind. For that, compile it a second time *without* the sanitizers, because the two do not work together.

::: tip Compare with the original
Linux has the tool `hexdump`. With `hexdump -C -v file`, its output is exactly like yours. (Without `-v`, it summarises equal lines with a `*`. And for an empty file, it prints nothing at all.) With `diff`, you can let the computer compare:

`./ex1 < file > mine.txt`, then `hexdump -C -v file > theirs.txt`, then `diff mine.txt theirs.txt`.
:::

::: project 1 The hex dump
Write the tool. Save it as `my-work/07-99/ex1.c`, and check it with `python3 ../../tools/try.py 07-99 1`. Compile it with all warnings and the sanitizers. Then compile it without the sanitizers and run it with Valgrind, which should report 0 errors and 0 lost bytes, also for wrong options.

::: hint
For a line, go through 16 places twice. In the first loop: if `i < count`, print `%02x `, and otherwise three spaces. After `i == 7`, one more space.
:::

::: hint
A character is printable in ASCII if it is from 32 to 126. This is safer than `isprint`, which depends on the settings of the country.
:::

::: hint
`dump` goes through the area in steps of 16: `i` is 0, 16, 32 and so on, as long as it is below `size`. Then `size - i` bytes are left, and `dump_line` gets this number, but at most 16. The place that it shows is `first_place + i`.
:::

::: hint
For `-s`: if `skip` is larger than the size, nothing is left. The closing line shows the place at which the output ended. With 20 bytes and `-s 16 -n 2`, this is 18, so `00000012` in hex. With 20 bytes and `-s 500`, it is 20, because the input ends there.
:::

::: solution
```c file=ex1.c input="Hi!\nThis is a hex dump.\n"
#include <errno.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { PER_LINE = 16, START = 256 };

/* ---- showing: these functions only borrow the data ---- */

static void dump_line(size_t place, const unsigned char *data, size_t count)
{
    printf("%08zx  ", place);
    for (size_t i = 0; i < PER_LINE; i++) {
        if (i < count) {
            printf("%02x ", (unsigned int)data[i]);
        } else {
            printf("   ");
        }
        if (i == PER_LINE / 2 - 1) {
            printf(" ");
        }
    }
    printf(" |");
    for (size_t i = 0; i < count; i++) {
        printf("%c", data[i] >= 32 && data[i] <= 126 ? data[i] : '.');
    }
    printf("|\n");
}

/* Shows size bytes. first_place is the number shown for the first one. */
static void dump(const void *data, size_t size, size_t first_place)
{
    const unsigned char *bytes = data;

    for (size_t i = 0; i < size; i += PER_LINE) {
        size_t left = size - i;

        dump_line(first_place + i, bytes + i, left < PER_LINE ? left : PER_LINE);
    }
    printf("%08zx\n", first_place + size);
}

/* ---- reading ---- */

/* Reads the whole input. The caller must free the result.
   NULL if there is not enough memory. */
static unsigned char *read_all(size_t *size)
{
    size_t capacity = START;
    size_t used = 0;
    unsigned char *data = malloc(capacity);

    if (data == NULL) {
        return NULL;
    }
    for (;;) {
        size_t n = fread(data + used, 1, capacity - used, stdin);

        used += n;
        if (used < capacity) {
            break;    /* less than requested: the end */
        }

        unsigned char *larger = capacity > (size_t)-1 / 2 ? NULL : realloc(data, capacity * 2);

        if (larger == NULL) {
            free(data);
            return NULL;
        }
        data = larger;
        capacity *= 2;
    }
    *size = used;
    return data;
}

/* ---- options ---- */

static bool parse_size(const char *text, size_t *result)
{
    char *end = NULL;

    errno = 0;
    long n = strtol(text, &end, 10);

    if (end == text || *end != '\0' || errno == ERANGE || n < 0 || n > 1000000000) {
        return false;
    }
    *result = (size_t)n;
    return true;
}

static bool parse_options(int argc, char *argv[], size_t *skip, size_t *limit)
{
    for (int i = 1; i < argc; i += 2) {
        size_t *target = NULL;

        if (strcmp(argv[i], "-n") == 0) {
            target = limit;
        } else if (strcmp(argv[i], "-s") == 0) {
            target = skip;
        }
        if (target == NULL || i + 1 >= argc || !parse_size(argv[i + 1], target)) {
            return false;
        }
    }
    return true;
}

int main(int argc, char *argv[])
{
    size_t skip = 0;
    size_t limit = (size_t)-1;
    size_t size = 0;

    if (!parse_options(argc, argv, &skip, &limit)) {
        fprintf(stderr, "Usage: dump [-n COUNT] [-s SKIP] < file\n");
        return 1;
    }

    unsigned char *data = read_all(&size);

    if (data == NULL) {
        fprintf(stderr, "Not enough memory.\n");
        return 1;
    }
    if (skip > size) {
        skip = size;
    }

    size_t left = size - skip;

    dump(data + skip, left < limit ? left : limit, skip);
    free(data);
    return 0;
}
```

```output for=ex1.c
Hi!
This is a hex dump.
00000000  48 69 21 0a 54 68 69 73  20 69 73 20 61 20 68 65  |Hi!.This is a he|
00000010  78 20 64 75 6d 70 2e 0a                           |x dump..|
00000018
```

```output for=ex1.c input=""
00000000
```

```output for=ex1.c input="0123456789abcde"
0123456789abcde
00000000  30 31 32 33 34 35 36 37  38 39 61 62 63 64 65 0a  |0123456789abcde.|
00000010
```

```output for=ex1.c args="-s 16 -n 4" input="0123456789abcdefghijklmnop"
0123456789abcdefghijklmnop
00000010  67 68 69 6a                                       |ghij|
00000014
```

```output for=ex1.c args="-n 0" input="abc"
abc
00000000
```

```output for=ex1.c args="-s 100" input="abc"
abc
00000004
```

```output for=ex1.c args="-n" input="" exit=1
Usage: dump [-n COUNT] [-s SKIP] < file
```

```output for=ex1.c args="-x 5" input="" exit=1
Usage: dump [-n COUNT] [-s SKIP] < file
```
:::
:::

### Now look into your own program

The same idea also works on the variables of your own program, and this is the real gain. For it, a very small `dump` is enough. It prints only the bytes, eight per line, without places and characters:

```c file=look.c varying-output
#include <stdio.h>
#include <string.h>

static void dump(const void *data, size_t size)
{
    const unsigned char *p = data;

    for (size_t i = 0; i < size; i++) {
        printf("%02x%s", (unsigned int)p[i], i % 8 == 7 || i + 1 == size ? "\n" : " ");
    }
}

int main(void)
{
    int numbers[3] = {1, -1, 1000};
    char name[8] = "Zoë";
    double tenth = 0.1;
    const char *text = "Hello";

    printf("three int:\n");
    dump(numbers, sizeof numbers);
    printf("a text in an array:\n");
    dump(name, sizeof name);
    printf("0.1 as a double:\n");
    dump(&tenth, sizeof tenth);
    printf("a pointer:\n");
    dump(&text, sizeof text);
    return 0;
}
```

```output for=look.c
three int:
01 00 00 00 ff ff ff ff
e8 03 00 00
a text in an array:
5a 6f c3 ab 00 00 00 00
0.1 as a double:
9a 99 99 99 99 99 b9 3f
a pointer:
13 40 41 2d ca 64 00 00
```

(The address in the last line is a different one each time you start the program.) Find these things in it:

- the 1000 as `e8 03 00 00`, with the lowest byte first,
- the -1 as `ff ff ff ff` ([two's complement](04-07-how-integers-are-stored.md)),
- the `ë` as `c3 ab`, and the zeros behind it,
- the endless `9999...` of [0.1](04-13-how-floating-point-works.md). Here, too, the lowest byte comes first, so read it from the back: `3f b9 99 99 99 99 99 9a`. The last digit was rounded up from 9 to a,
- the address in the pointer, read from the back to the front.

Half of this book lies in these few lines.

### Make it yours

- **Summarise equal lines.** If several lines in a row contain the same bytes, print the first one, and then a single `*` for all the others, as `hexdump` does. `memcmp` with the previous line helps.
- **The way back.** Write a tool that turns a dump into the original bytes again.
- **Search.** With `-f 0d0a`, show all places at which these bytes occur.

::: in-firmware The most used function of all
In nearly every program for a device, there is a function `dump(address, length)` somewhere, which sends the bytes over a cable to a PC. Is the message from the sensor right? Have the stored settings survived the update? What lies behind the end of this array? If you have no debugger at hand, it is your only eye. Now you have one of your own, and it needs nothing but a function that can print a character.
:::

::: bug-story What the bytes said
In February 2003, the government in London gave a report about the weapons of Iraq to the press and put it on its website, as a file of the program Word. On the screen, one saw the text, and nothing else. Soon it came out that large parts of it had been copied from the article of a student. So many people wanted to know who had written this report.

Somebody looked at the *bytes*. In the file, there was more than Word showed. The program had automatically noted the names of the last people who had worked on the document. Nobody in the office had known that. The names were in the newspapers soon after.

It was not an attack, and no password was broken. Somebody had simply looked at what was really in the file. Think of it when you pass on files yourself. And think of it when you write a program that stores something. Suppose that you write an array of 100 characters into a file, and the text in it has only 5. Then the other 95 go into the file as well, with whatever was in this memory before.
:::

## One more repair [Core]

::: exercise 2 The broken phone list
This program collects entries in a list that grows, sorts them, and prints them. It should print:

```
Ada
Bob
Mia
Tom
Zoe
5 names
```

It has seven mistakes from all over Part 7. Some of them show only with the sanitizers or with Valgrind. Save it as `my-work/07-99/ex2.c`, and check it with `python3 ../../tools/try.py 07-99 2`.

```c file=ex2-starter.c starter
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

char *copy_of(const char *text)
{
    char *copy = malloc(strlen(text));

    strcpy(copy, text);
    return copy;
}

bool append(char **list, size_t *count, size_t *capacity, const char *text)
{
    if (*count == *capacity) {
        *capacity = *capacity * 2;
        list = realloc(list, *capacity);
        if (list == NULL) {
            return false;
        }
    }
    list[*count] = copy_of(text);
    *count += 1;
    return true;
}

int compare(const void *a, const void *b)
{
    const char *const *x = a;
    const char *const *y = b;

    return strcmp(*x, *y);
}

int main(void)
{
    const char *names[] = {"Mia", "Tom", "Ada", "Zoe", "Bob"};
    size_t count = 0;
    size_t capacity = 2;
    char **list = malloc(capacity * sizeof *list);

    for (int i = 0; i < 5; i++) {
        if (!append(list, &count, &capacity, names[i])) {
            return 1;
        }
    }
    qsort(list, count, sizeof *list, compare);
    for (size_t i = 0; i < count; i++) {
        printf("%s\n", list[i]);
    }
    free(list);
    printf("%zu names\n", count);
    return 0;
}
```

(`qsort` is a function of the library. You wrote one of your own with the same parameters in [Void pointers](06-09-void-pointers.md), `sort_any`. Here, it is used correctly.)

::: hint
`append` has to change a pointer of its caller. How many stars does this take? And what happens to the old list if `realloc` fails?
:::

::: hint
Count bytes twice: in `copy_of` and in `realloc`. Look for calls of `malloc` whose result nobody checks. And who frees the names?
:::

::: solution
```c file=ex2.c
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* The caller must free the result. NULL if there is no memory. */
char *copy_of(const char *text)
{
    char *copy = malloc(strlen(text) + 1);

    if (copy != NULL) {
        strcpy(copy, text);
    }
    return copy;
}

bool append(char ***list, size_t *count, size_t *capacity, const char *text)
{
    if (*count == *capacity) {
        char **larger = realloc(*list, *capacity * 2 * sizeof *larger);

        if (larger == NULL) {
            return false;
        }
        *list = larger;
        *capacity *= 2;
    }

    char *copy = copy_of(text);

    if (copy == NULL) {
        return false;
    }
    (*list)[*count] = copy;
    *count += 1;
    return true;
}

int compare(const void *a, const void *b)
{
    const char *const *x = a;
    const char *const *y = b;

    return strcmp(*x, *y);
}

int main(void)
{
    const char *names[] = {"Mia", "Tom", "Ada", "Zoe", "Bob"};
    size_t count = 0;
    size_t capacity = 2;
    char **list = malloc(capacity * sizeof *list);
    bool ok = list != NULL;

    for (int i = 0; i < 5 && ok; i++) {
        ok = append(&list, &count, &capacity, names[i]);
    }
    if (ok) {
        qsort(list, count, sizeof *list, compare);
        for (size_t i = 0; i < count; i++) {
            printf("%s\n", list[i]);
        }
        printf("%zu names\n", count);
    }
    for (size_t i = 0; i < count; i++) {
        free(list[i]);
    }
    free(list);
    return ok ? 0 : 1;
}
```

```output for=ex2.c
Ada
Bob
Mia
Tom
Zoe
5 names
```

The seven: the end mark in `copy_of`, no check there, the missing star in `append`, `realloc` without a second variable, bytes in place of elements, no check of the first `malloc`, and the names that were never freed. (In addition, the way out with an error left everything lying there.)
:::
:::

::: mistake Repairing until it is quiet
The sanitizer reports something. You add a `+ 1`, then a `+ 8` to be on the safe side, then the message is gone.

**Why that is a mistake:** the number of bytes is not a matter of taste. If you cannot say why it is right, the mistake is probably still there, and only the test does not show it any more.

**How to avoid it:** say for each `malloc` aloud what the bytes are for: "the letters, and one for the end mark." If a number is left for which you have no reason, take it out.
:::

## Mixed quiz [Core]

These questions come from Parts 1 to 7.

```quiz
Q: `int *p = malloc(10 * sizeof *p); p++; free(p);` What is wrong?
- [ ] `sizeof *p` is not allowed, because `p` has no value yet :: `sizeof` looks only at the type.
- [ ] Nothing :: The heap would look for its header at a wrong place.
- [x] `free` gets an address that did not come from `malloc` :: Yes. `p` has moved by one element.
why: Only the original address may be given back. (And the check for `NULL` is missing, too.)

Q: Where does the text `"Hello"` live in `char s[] = "Hello";` inside of a function?
- [ ] Only in the read-only data :: The *original* lies there. But `s` is an array of its own.
- [ ] On the heap :: Only what comes from `malloc` lies there.
- [x] On the stack, as a copy :: Yes. That is why you may change `s`.
why: An array contains its elements, and it is a local variable.

Q: A function frees a pointer that it got as a parameter. What belongs in its comment?
- [ ] Nothing, this is the normal case :: The normal case is that a function only borrows.
- [x] That it takes over the memory, and the caller must not use it any more :: Yes.
- [ ] That the caller must free it afterwards :: This would be a double free.
why: Taking over is the exception, and exceptions have to be written down.

Q: `size_t n = 0; if (n - 1 < 10) { printf("yes"); }` What happens?
- [ ] It prints "yes", because -1 is smaller than 10 :: A `size_t` cannot be -1.
- [x] Nothing is printed :: Yes. `n - 1` wraps around to a gigantic number.
- [ ] It crashes :: The wrap-around is defined for unsigned types.
why: Write `n < 11`, or check `n > 0` first.

Q: What does `memcpy(&x, bytes + 3, sizeof x)` do better than `x = *(int *)(bytes + 3)`?
- [ ] It is always faster :: On a PC, both become the same instruction.
- [ ] It turns the order of the bytes round :: It copies them as they are.
- [x] It works at every address, and does not break any rule about types :: Yes.
why: Bytes may lie anywhere.

Q: A program needs 1 KB more memory every minute, although always the same thing happens. What is it?
- [x] A leak :: Yes. Something is requested for each round and not given back.
- [ ] Fragmentation :: This makes requests fail, but it does not grow so evenly.
- [ ] The cache :: It has a fixed size and is not counted as the memory of the program.
why: Growing with every repetition is the typical sign.

Q: `for (int i = 0; i <= 10; i++) { a[i] = 0; }` with `int a[10];`. What can happen?
- [ ] The compiler reports an error in every case :: At most a warning.
- [ ] The last element stays unchanged :: All ten are set, and one too many.
- [x] Something behind the array is overwritten, and nobody can say what :: Yes, undefined behaviour.
why: From 0, *smaller* than the size.

Q: Why is `const void *data, size_t size` a good pair of parameters for a function that shows memory?
- [ ] Because `void *` knows how large the data are :: It knows nothing about them. That is why the size is there.
- [x] It accepts the address of any data, promises not to change it, and knows where the end is :: Yes.
- [ ] Because this makes copying the data unnecessary, unlike with an `int *` :: With an `int *`, nothing is copied either.
why: Address, promise and length: with these, a function can work safely.

Q: A recursive function sorts a list of a million elements. It halves the list, calls itself for the left half, and when this call has ended, for the right half. How deep does the stack become?
- [x] About 20 calls :: Yes, because 2^20 is about a million.
- [ ] A million calls :: This would be so if each call took away only one element.
- [ ] 2 calls :: Each half is halved again.
why: Halving is harmless, and taking away one at a time is not.

Q: What does `free(NULL)` do?
- [ ] It crashes :: This would be very impractical for tidying up.
- [ ] It gives back all the memory of the program :: Nobody can do that with one call.
- [x] Nothing :: Yes, and it is guaranteed.
why: That is why pointers that have not been filled yet are set to `NULL`.
```

## Summary [Core]

::: summary
- A hex dump shows bytes without interpreting them: place, numbers, characters.
- With `const void *` and a size, a function can show any data.
- `fread` reads raw bytes and says how many there were. Lines and end marks play no role.
- Input of unknown size: a buffer that doubles, and an owner who frees it in the end.
- Whoever can read bytes finds mistakes that nobody else sees.

| Building block | Where it is in the tool |
|---|---|
| read everything | `read_all` with `fread` and `realloc` |
| give it away | the comment "The caller must free the result" |
| only borrow | `const unsigned char *data` |
| options in any order | `parse_options`, with a pointer to each variable that is to be set |
| not more than there is | the smaller one of the two: what is left, and the number behind `-n` |
:::

You can now make memory of any size. But it still consists only of rows of equal things: ten numbers, a hundred characters. A person has a name *and* an age *and* an address. In Part 8, you build types of your own, and the thermostat finally gets its state into one single variable.
