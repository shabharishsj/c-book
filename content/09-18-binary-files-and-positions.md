# Binary files and positions

The number 1000000, written into two files in two ways. (`fwrite` writes bytes from the memory into a file, and `ftell` says how many bytes there are up to the present place. Both are explained below.)

```c file=two-ways.c
#include <stdio.h>

int main(void)
{
    int number = 1000000;
    FILE *text = fopen("text.tmp", "w");
    FILE *binary = fopen("binary.tmp", "wb");

    if (text == NULL || binary == NULL) {
        return 1;
    }
    fprintf(text, "%d", number);
    fwrite(&number, sizeof number, 1, binary);
    printf("text: %ld bytes, binary: %ld bytes\n", ftell(text), ftell(binary));
    fclose(text);
    fclose(binary);
    remove("text.tmp");
    remove("binary.tmp");
    return 0;
}
```

```output for=two-ways.c
text: 7 bytes, binary: 4 bytes
```

The first file contains the characters `1`, `0`, `0`, `0`, `0`, `0`, `0`. You can read them in any editor. The second one contains the four bytes of the `int`, exactly as they are in the memory: `40 42 0f 00`. In an editor, this is rubbish.

But the binary form has an advantage that is not visible here yet: *every* `int` has exactly four bytes. If there are many numbers one behind the other, counted from 0, then number 5000 begins at byte 5000 × 4 = 20000. One can jump there at once, without reading the 5000 numbers before it. In a text file, nobody knows where it begins.

::: goals
- Read and write raw bytes with `fread` and `fwrite`
- Jump to any place in a file, and find out how large it is
- Change one record in the middle, without writing the whole file again
- Replace a file so that nothing is lost if something fails in the middle
:::

## Raw bytes [Core]

```c part
size_t fwrite(const void *data, size_t size, size_t count, FILE *file);
size_t fread(void *data, size_t size, size_t count, FILE *file);
```

Both have the same four parameters: the address, the size of *one* element, the number of elements, and the stream. They return how many *elements* really were written or read. You have already used `fread` in [the hex dump tool](07-99-wrap-up.md).

```c file=records.c
#include <stdint.h>
#include <stdio.h>

struct reading {
    int32_t minute;
    int32_t tenths;
};

int main(void)
{
    const struct reading out[] = {{0, 201}, {10, 205}, {20, 198}};
    struct reading in[3] = {{0, 0}};
    FILE *file = fopen("readings.tmp", "wb");

    if (file == NULL) {
        perror("readings.tmp");
        return 1;
    }

    size_t written = fwrite(out, sizeof out[0], 3, file);

    if (fclose(file) != 0 || written != 3) {
        perror("readings.tmp");
        return 1;
    }

    file = fopen("readings.tmp", "rb");
    if (file == NULL) {
        perror("readings.tmp");
        return 1;
    }

    size_t count = fread(in, sizeof in[0], 3, file);

    fclose(file);
    for (size_t i = 0; i < count; i++) {
        printf("%d: %d\n", (int)in[i].minute, (int)in[i].tenths);
    }
    remove("readings.tmp");
    return 0;
}
```

```output for=records.c
0: 201
10: 205
20: 198
```

The **`b`** in the mode means *binary*. On Linux, it has no effect. On Windows, a file without `b` is treated as text: each byte with the value of `\n` becomes the two bytes `\r\n` when writing, and when reading, the byte 26 can mean "end of the file". In a picture, such bytes can appear anywhere. It would be destroyed, or read only in part. So always write the `b` for binary data. It costs nothing.

If `fread` returns fewer elements than you wanted, it is the same as with `fgets`: afterwards, ask `ferror` and `feof` for the reason.

And one warning: here, a structure was written as it lies in the memory. This is all right as long as the *same* program on the *same* kind of computer reads it again. Everything about files that are to travel comes in [the next chapter](09-19-saving-data-that-travels.md).

| | Text file | Binary file |
|---|---|---|
| readable in an editor | yes | no |
| size | often larger | often smaller, and equal for each number |
| jump to record number n | not possible directly | yes, if all have the same size |
| reading | the program must turn the letters into numbers | directly into the memory |
| runs on other computers | nearly always | only if you take care of it |

If in doubt, take text. Binary is for large amounts of data, and for formats that somebody else has fixed.

## The position in the file [Core]

Every stream has a **position**: the number of the byte that comes next. (This is the finger in the book from [Reading and writing files](09-16-reading-and-writing-files.md).) Each reading and writing moves it on. With `fseek`, you put it somewhere else. The names `SEEK_SET`, `SEEK_CUR` and `SEEK_END` come from `stdio.h`:

| Call | Meaning |
|---|---|
| `ftell(file)` | where am I? A `long`, in bytes from the beginning. -1 for an error |
| `fseek(file, n, SEEK_SET)` | to byte `n` |
| `fseek(file, n, SEEK_CUR)` | `n` bytes on from here, or back if negative |
| `fseek(file, n, SEEK_END)` | to the end, and `n` bytes on. So 0 is the end itself, and -1 is the last byte |
| `rewind(file)` | to the beginning, and forget errors |

`fseek` returns 0 if it worked. With it, one can treat a file like an array on the disk:

```c file=random-access.c
#include <stdint.h>
#include <stdio.h>

/* The records are int32_t, one behind the other. 0: ok, -1: error. */
static int read_at(FILE *file, long index, int32_t *value)
{
    if (fseek(file, index * (long)sizeof *value, SEEK_SET) != 0) {
        return -1;
    }
    return fread(value, sizeof *value, 1, file) == 1 ? 0 : -1;
}

static int write_at(FILE *file, long index, int32_t value)
{
    if (fseek(file, index * (long)sizeof value, SEEK_SET) != 0) {
        return -1;
    }
    return fwrite(&value, sizeof value, 1, file) == 1 ? 0 : -1;
}

int main(void)
{
    FILE *file = fopen("squares.tmp", "w+b");
    int32_t value = 0;

    if (file == NULL) {
        perror("squares.tmp");
        return 1;
    }
    for (int32_t i = 0; i < 1000; i++) {
        write_at(file, i, i * i);
    }
    if (read_at(file, 30, &value) == 0) {
        printf("number 30: %d\n", (int)value);
    }
    write_at(file, 30, -1);                     /* change only this one */
    read_at(file, 30, &value);
    printf("number 30: %d\n", (int)value);

    if (fseek(file, 0, SEEK_END) == 0) {
        printf("%ld records\n", ftell(file) / (long)sizeof value);
    }
    fclose(file);
    remove("squares.tmp");
    return 0;
}
```

```output for=random-access.c
number 30: 900
number 30: -1
1000 records
```

The last part of `main` shows the usual way to find out the **size** of a file: jump to the end, and ask for the position.

The mode here is `"w+b"`: create it new, and allow reading as well. For an existing file whose content is to stay, it is `"r+b"`. And whenever you change between writing and reading on the same stream, in either direction, call `fseek` or `rewind` in between. Otherwise, the behaviour is undefined, because there is only one buffer for both. Here, this happens by itself, because each function begins with a `fseek`.

::: mental-model A cassette and a cinema
A text file is like a music cassette, a long tape with songs. If you want to hear the seventh song, you must run through the tape from the beginning and count the songs. They have different lengths, and so nobody can say where the seventh one begins.

A binary file with records of equal size is like a cinema with numbered seats. Suppose that each row has 10 seats, and that they are numbered from 0. Then seat 30 is the first one in the fourth row. You can calculate this, and go straight there.

**Where this breaks down:** in a cinema, one can also add a chair in the middle of a row. In a file, this is not possible. One can overwrite bytes and add some at the end. If something is to be *inserted* or *removed* in the middle, everything after it must be written again.
:::

```quiz
Q: A file contains records of 20 bytes. Where does record number 7 begin (counted from 0)?
- [x] At byte 140 :: Yes: 7 × 20.
- [ ] At byte 7 :: This is in the middle of record 0.
- [ ] One has to read the first seven in order to know it :: Only with records of different lengths.
why: Equal sizes, so one can calculate instead of searching.
```

## Rename, delete, temporary files [Core]

Two functions work with the *name* of a file, and not with a stream:

- **`remove(name)`** deletes it at once. It cannot be brought back.
- **`rename(old, new)`** gives it a new name. On Linux, an existing file with the new name is *replaced*.

And for files that are only needed for a short time, there is **`tmpfile()`**. It creates a nameless file, opened with `"w+b"`, which disappears by itself when it is closed, or when the program ends:

```c file=temporary.c
#include <stdio.h>

int main(void)
{
    FILE *file = tmpfile();
    char line[32] = "";

    if (file == NULL) {
        perror("tmpfile");
        return 1;
    }
    fputs("only for a moment\n", file);
    rewind(file);
    if (fgets(line, sizeof line, file) != NULL) {
        printf("%s", line);
    }
    fclose(file);               /* and it is gone */
    return 0;
}
```

```output for=temporary.c
only for a moment
```

## Replacing a file safely [Core]

You want to store the settings again. The obvious way: `fopen("settings.txt", "w")`, write, close. What happens if the power fails exactly in between? The old content was deleted by `"w"`, and the new one is not there yet. Both are gone.

The safe way never touches the old file until the new one is complete:

```c file=safe-save.c
#include <errno.h>
#include <stdbool.h>
#include <stdio.h>

/* Either the new content is there completely, or the old one still is. */
static bool save(const char *name, const char *content)
{
    char temporary[256] = "";
    int length = snprintf(temporary, sizeof temporary, "%s.new", name);

    if (length < 0 || (size_t)length >= sizeof temporary) {
        return false;
    }

    FILE *file = fopen(temporary, "w");         /* 1. write a new file */

    if (file == NULL) {
        return false;
    }
    fputs(content, file);

    bool ok = !ferror(file);

    if (fclose(file) != 0) {                    /* 2. check everything */
        ok = false;
    }
    if (ok && rename(temporary, name) == 0) {   /* 3. swap the names */
        return true;
    }

    int error = errno;                          /* remove could change it */

    remove(temporary);
    errno = error;
    return false;
}

int main(void)
{
    char line[40] = "";

    if (!save("settings.tmp", "target = 20\n") || !save("settings.tmp", "target = 21\n")) {
        perror("settings.tmp");
        return 1;
    }

    FILE *file = fopen("settings.tmp", "r");

    if (file != NULL) {
        if (fgets(line, sizeof line, file) != NULL) {
            printf("%s", line);
        }
        fclose(file);
    }
    remove("settings.tmp");
    return 0;
}
```

```output for=safe-save.c
target = 21
```

On Linux, `rename` is **atomic**: at each moment, there is either the old file or the new one under this name, never half of it. (On Windows, `rename` fails if the new name exists already, and so this program does not work there. One needs the function `MoveFileEx` of the system in its place.)

This protects against a crash of your *program*. If the computer itself can lose power, the data must also have reached the disk before the renaming. For this, two calls belong directly in front of `fclose` (POSIX, with `#define _POSIX_C_SOURCE 200809L` and `#include <unistd.h>`):

```c part
if (fflush(file) != 0 || fsync(fileno(file)) != 0) {
    ok = false;
}
```

You know both from [Buffering](09-17-buffering.md): `fflush` empties the buffer of the C library, and `fsync` the one of the operating system.

```flow alt="Write to a new file with a different name. Did everything work, including fclose? If no, delete the new file, and the old one is still there. If yes, rename it to the old name."
Write everything into a new file, `settings.new` -> Did everything work, also `fclose`? -yes-> Rename it to `settings`: this replaces the old file in one step [good]
Did everything work, also `fclose`? -no-> Remove `settings.new`. The old file is still complete
```

::: in-firmware Two places, taken in turn
A small chip has a memory that keeps its content without power, but no files, and so no `rename`. One takes two fixed places in it, A and B. Each contains the settings, a counter that grows by 1 each time, and a *checksum*. This is a number that is calculated from all the bytes. If a byte is wrong, it no longer fits. When storing, one always overwrites the *older* one of the two. At the start, both are read. The one with the right checksum and the higher counter is valid. If the power fails in the middle of writing, the checksum of this one is wrong, and the other one is still there. It is the same idea as with the renaming: never destroy the last good copy.
:::

## Mistakes everyone makes [Core]

::: mistake Swapping size and count
```c file=swapped.c broken
#include <stdio.h>

int main(void)
{
    char data[100] = "";
    FILE *file = tmpfile();

    if (file == NULL) {
        return 1;
    }
    fputs("only 26 bytes are in here\n", file);
    rewind(file);

    size_t got = fread(data, 100, 1, file);

    printf("%zu\n", got);
    fclose(file);
    return 0;
}
```

```output for=swapped.c
0
```

**What you see:** 0, although the file contains 26 bytes.

**Why:** you have asked for *one* element of 100 bytes. There is no complete one, so 0.

**Fixed:** `fread(data, 1, 100, file)`: up to 100 elements of one byte. This gives 26.

**How to avoid it:** for bytes, the size is 1. For structures, it is `sizeof` of one of them.
:::

::: mistake Writing a pointer into a file
```c part
struct person {
    char *name;
    int age;
};

fwrite(&ada, sizeof ada, 1, file);
```

**What you see:** the file has 16 bytes. If another run of the program reads it, the age is right, but printing the name crashes.

**Why:** the *address* was written, and not the letters. In the next run, something completely different lies at this address.

**Fixed:** put the letters into the structure, `char name[32]`. Then they are written, too. Or write a text file.

**How to avoid it:** only structures without pointers may be written with `fwrite`. An address has a meaning only in the program in which it came into being.
:::

Some shorter ones:

- **`fseek(file, index, SEEK_SET)`.** The position is counted in bytes, and not in records. So it must be `fseek(file, index * (long)sizeof record, SEEK_SET)`.
- **Forgetting the `b`.** The program works on Linux, and destroys the data on Windows.
- **`ftell` for files over 2 GB** on systems on which `long` has only 32 bits. There, one needs `fseeko` and `ftello` (POSIX).
- **Renaming to another disk.** `rename` then fails (`errno` is `EXDEV`, "other device"). One must copy.
- **`tmpnam`.** This function only invents a name for a temporary file. Until you open it, another program can create a file with this name. GCC warns about it. Use `tmpfile`, or if you need a name, `mkstemp` (POSIX), which chooses a name and creates the file in one step.

::: wondering
**Can I make a file shorter?** Not with standard C. POSIX has `ftruncate`. Otherwise: write a new one, and rename it.

**What happens if I jump beyond the end and write there?** On Linux, the gap in between is filled with zeros. The standard leaves it open.

**Is a text file not a binary file, too?** Yes. All files consist of bytes. "Text" only means that one has agreed to interpret them as characters.
:::

::: tip Give every binary file a beginning
Write a few fixed letters at the beginning of your own format, and after them a version number. Then your program recognises at once whether somebody has given it the wrong file. All known formats do this: a PNG picture begins with `89 50 4e 47`, a PDF with `%PDF`, and a program on Linux with the byte `7f` and then `45 4c 46`, the letters `ELF`. You can check this with your own hex dump.
:::

::: bug-story Files with zero bytes
In January 2009, testers of a new version of Ubuntu reported something frightening. After a crash of the computer, many files were suddenly *empty*. Settings of the desktop, documents, all with a length of 0 bytes.

The computers were using a new *file system*, ext4. This is the part of the operating system that organises the files on the disk. It was faster than the old one, among other things because it waited longer before it really wrote the content of a file to the disk. And so this could happen:

1. A program stored its settings. Some did it in the simple way: open with `"w"`, write, close. Others wrote a new file and renamed it, but without `fsync`.
2. The change of the file itself reached the disk soon: "the file is empty now", or "the new file has the old name now".
3. The new *content* was still in the buffer of the operating system.
4. The computer crashed. On the disk, there was a file with the right name and 0 bytes.

A long discussion followed. Theodore Ts'o, who was developing ext4, explained: nobody had ever promised the programs that this is safe. They must write a new file, call `fsync`, and only then rename it. Others answered: with the old file system, it had always worked!

In the end, both sides changed something. If a program empties a file and writes it anew, or renames a new file to an old name, ext4 now writes the content to the disk earlier. And programs learned to save properly: new file, check everything, `fsync`, rename. Now you can do it as well.
:::

## Large files as an array [Deeper]

With `mmap` (POSIX), one can let the operating system show a file in the memory. Then it really *is* an array: `data[5000]` reads the right place, and the pages come only when they are needed, as you know from [Virtual memory and cache](07-08-virtual-memory-and-cache.md). This is the way in which databases and the loader itself work. More in Part 15.

For sorting or searching in large files, there is a trick with the position: a **binary search on the disk**. If the records are sorted and of equal size, 20 jumps are enough for a million of them. You will do this in the challenge.

## The exact rules [Expert]

- In a *text* stream, only these positions are allowed for `fseek`: 0, or a value that `ftell` has returned earlier, with `SEEK_SET`. For binary streams, `SEEK_END` need not be supported meaningfully by an implementation (a system is allowed to fill up binary files with zeros at the end, and then the size is too large). On Linux, Windows and macOS, the way with `SEEK_END` works.
- `fgetpos` and `fsetpos` store a position in an `fpos_t`. They also work for files that are too large for a `long`.
- `fseek` makes `feof` say "no" again, and forgets a character that was put back with `ungetc`. `rewind` does the same for `ferror`, and does not report whether it worked.
- What `rename` does if the new name exists already is implementation-defined in C. POSIX fixes the replacement.
- If a file is still open when `remove` is called, this is implementation-defined. On Linux, the name disappears at once. The content is deleted only when the last stream has been closed. `tmpfile` makes use of exactly this.
- `fread` with a size or a number of 0 returns 0, and changes nothing.

## Exercises [Core]

Save your answers in `my-work/09-18/`, and check them from there with
`python3 ../../tools/try.py 09-18 1`.

::: exercise 1 Predict, then change
What does this program print?

```c file=ex1-start.c
#include <stdio.h>

int main(void)
{
    FILE *file = tmpfile();

    if (file == NULL) {
        return 1;
    }
    fputs("ABCDEFGHIJ", file);
    fseek(file, 2, SEEK_SET);
    printf("%c", fgetc(file));
    printf("%c", fgetc(file));
    fseek(file, 2, SEEK_CUR);
    printf("%c", fgetc(file));
    fseek(file, -1, SEEK_END);
    printf("%c", fgetc(file));
    printf(" %ld\n", ftell(file));
    fclose(file);
    return 0;
}
```

```output for=ex1-start.c predict
CDGJ 10
```

Save it as `ex1.c`, and change one number so that the output is `CDIJ 10`.

::: hint
Each `fgetc` moves the finger on by one. After C and D, it stands on E.
:::

::: hint
From E to I: how many places?
:::

::: solution
```c file=ex1.c
#include <stdio.h>

int main(void)
{
    FILE *file = tmpfile();

    if (file == NULL) {
        return 1;
    }
    fputs("ABCDEFGHIJ", file);
    fseek(file, 2, SEEK_SET);
    printf("%c", fgetc(file));
    printf("%c", fgetc(file));
    fseek(file, 4, SEEK_CUR);
    printf("%c", fgetc(file));
    fseek(file, -1, SEEK_END);
    printf("%c", fgetc(file));
    printf(" %ld\n", ftell(file));
    fclose(file);
    return 0;
}
```

```output for=ex1.c
CDIJ 10
```
:::
:::

::: exercise 2 Complete the file detective
Many formats can be recognised by their first bytes. Complete `detect`. It gets a stream whose position is at the first byte, and puts the finger back there afterwards. Save the program as `ex2.c`.

```c file=ex2-starter.c starter
#include <assert.h>
#include <stdio.h>
#include <string.h>

struct format {
    const char *name;
    size_t length;
    unsigned char start[4];
};

static const struct format formats[] = {
    {"PNG picture", 4, {0x89, 'P', 'N', 'G'}},
    {"PDF document", 4, {'%', 'P', 'D', 'F'}},
    {"Linux program", 4, {0x7f, 'E', 'L', 'F'}},
    {"GIF picture", 3, {'G', 'I', 'F', 0}}
};

/* The name of the format, or "unknown". The position is at the start afterwards. */
static const char *detect(FILE *file)
{
    /* your code here */
}

static void test(const void *data, size_t size, const char *expected)
{
    FILE *file = tmpfile();

    assert(file != NULL);
    fwrite(data, 1, size, file);
    rewind(file);
    assert(strcmp(detect(file), expected) == 0);
    assert(ftell(file) == 0);
    fclose(file);
}

int main(void)
{
    test("\x89PNG\r\n", 6, "PNG picture");
    test("%PDF-1.7", 8, "PDF document");
    test("GIF89a", 6, "GIF picture");
    test("\x7f" "EL", 3, "unknown");
    test("", 0, "unknown");
    printf("All tests passed.\n");
    return 0;
}
```

::: hint
Read up to 4 bytes, and remember how many it really were.
:::

::: hint
A format fits if at least its `length` bytes were read, and `memcmp` gives 0.
:::

::: solution
```c file=ex2.c
#include <assert.h>
#include <stdio.h>
#include <string.h>

struct format {
    const char *name;
    size_t length;
    unsigned char start[4];
};

static const struct format formats[] = {
    {"PNG picture", 4, {0x89, 'P', 'N', 'G'}},
    {"PDF document", 4, {'%', 'P', 'D', 'F'}},
    {"Linux program", 4, {0x7f, 'E', 'L', 'F'}},
    {"GIF picture", 3, {'G', 'I', 'F', 0}}
};

/* The name of the format, or "unknown". The position is at the start afterwards. */
static const char *detect(FILE *file)
{
    unsigned char bytes[4] = {0};
    size_t got = fread(bytes, 1, sizeof bytes, file);

    rewind(file);
    for (size_t i = 0; i < sizeof formats / sizeof formats[0]; i++) {
        if (got >= formats[i].length
            && memcmp(bytes, formats[i].start, formats[i].length) == 0) {
            return formats[i].name;
        }
    }
    return "unknown";
}

static void test(const void *data, size_t size, const char *expected)
{
    FILE *file = tmpfile();

    assert(file != NULL);
    fwrite(data, 1, size, file);
    rewind(file);
    assert(strcmp(detect(file), expected) == 0);
    assert(ftell(file) == 0);
    fclose(file);
}

int main(void)
{
    test("\x89PNG\r\n", 6, "PNG picture");
    test("%PDF-1.7", 8, "PDF document");
    test("GIF89a", 6, "GIF picture");
    test("\x7f" "EL", 3, "unknown");
    test("", 0, "unknown");
    printf("All tests passed.\n");
    return 0;
}
```

```output for=ex2.c
All tests passed.
```

The Linux tool `file` works in this way, with a list of several thousand formats.
:::
:::

::: exercise 3 Repair the seats
A cinema stores for each seat one `int32_t`: 0 means free, otherwise it is the number of the ticket. The program should print `seat 3: 77`, `seat 4: free`, `10 seats`. There are three mistakes that change the output. And a fourth thing is dangerous: if a seat cannot be read, `seat_get` reports "free". It should return -1 then. Save it as `ex3.c`.

```c file=ex3-starter.c starter
#include <stdint.h>
#include <stdio.h>

enum { SEATS = 10 };

static int32_t seat_get(FILE *file, int seat)
{
    int32_t ticket = 0;

    fseek(file, seat, SEEK_SET);
    fread(&ticket, 1, sizeof ticket, file);
    return ticket;
}

static void seat_set(FILE *file, int seat, int32_t ticket)
{
    fseek(file, seat * (long)sizeof ticket, SEEK_CUR);
    fwrite(&ticket, sizeof ticket, 1, file);
}

int main(void)
{
    FILE *file = tmpfile();

    if (file == NULL) {
        return 1;
    }
    for (int i = 0; i < SEATS; i++) {
        seat_set(file, i, 0);
    }
    seat_set(file, 3, 77);
    printf("seat 3: %d\n", (int)seat_get(file, 3));
    printf("seat 4: %s\n", seat_get(file, 4) == 0 ? "free" : "taken");
    printf("%ld seats\n", ftell(file) / (long)sizeof(int32_t));
    fclose(file);
    return 0;
}
```

::: hint
In which unit does `fseek` count, and from where?
:::

::: hint
`ftell` says where the finger is. How do you get it to the end first? And if a seat cannot be read, what does `seat_get` report?
:::

::: solution
```c file=ex3.c
#include <stdint.h>
#include <stdio.h>

enum { SEATS = 10 };

/* -1 if the seat cannot be read. */
static int32_t seat_get(FILE *file, int seat)
{
    int32_t ticket = 0;

    if (fseek(file, seat * (long)sizeof ticket, SEEK_SET) != 0
        || fread(&ticket, sizeof ticket, 1, file) != 1) {
        return -1;
    }
    return ticket;
}

static void seat_set(FILE *file, int seat, int32_t ticket)
{
    if (fseek(file, seat * (long)sizeof ticket, SEEK_SET) == 0) {
        fwrite(&ticket, sizeof ticket, 1, file);
    }
}

int main(void)
{
    FILE *file = tmpfile();

    if (file == NULL) {
        return 1;
    }
    for (int i = 0; i < SEATS; i++) {
        seat_set(file, i, 0);
    }
    seat_set(file, 3, 77);
    printf("seat 3: %d\n", (int)seat_get(file, 3));
    printf("seat 4: %s\n", seat_get(file, 4) == 0 ? "free" : "taken");
    if (fseek(file, 0, SEEK_END) == 0) {
        printf("%ld seats\n", ftell(file) / (long)sizeof(int32_t));
    }
    fclose(file);
    return 0;
}
```

```output for=ex3.c
seat 3: 77
seat 4: free
10 seats
```

The four: the number of the seat in place of the number of the byte, `SEEK_CUR` in place of `SEEK_SET`, no `fseek` to the end before `ftell`, and results of `fseek` and `fread` that nobody looked at.
:::
:::

::: exercise 4 From an empty file
Write a program `ex4.c` that prints the last lines of a text, like the tool `tail`. It copies the standard input into a temporary file first (because one cannot jump around in the keyboard). Then it searches *backwards* from the end for the beginning of the last `n` lines, and prints from there. `n` is an argument (1 to 1000).

```
$ printf 'a\nb\nc\nd\n' | ./ex4 2
c
d
```

If there are fewer lines, it prints all of them. The last line may have no newline.

::: hint
Go back byte by byte with `fseek(file, position, SEEK_SET)`, and count the newlines. The newline at the very end does not count.
:::

::: hint
Start at the last byte but one, and count the newlines on the way back. Directly behind the `n`-th one, the output begins.
:::

::: solution
```c file=ex4.c args="2" input="a\nb\nc\nd\n"
#include <stdio.h>
#include <stdlib.h>

/* Where do the last n lines begin? -1: error. */
static long find_start(FILE *file, long n)
{
    long found = 0;

    if (fseek(file, 0, SEEK_END) != 0) {
        return -1;
    }

    long end = ftell(file);

    /* the byte at end - 1 may be the newline of the last line: skip it */
    for (long position = end - 2; position >= 0; position--) {
        if (fseek(file, position, SEEK_SET) != 0) {
            return -1;
        }
        if (fgetc(file) == '\n') {
            found++;
            if (found == n) {
                return position + 1;
            }
        }
    }
    return end < 0 ? -1 : 0;
}

int main(int argc, char *argv[])
{
    long n = argc == 2 ? strtol(argv[1], NULL, 10) : 0;

    if (n < 1 || n > 1000) {
        fprintf(stderr, "Usage: ex4 lines (1 to 1000)\n");
        return 1;
    }

    FILE *file = tmpfile();

    if (file == NULL) {
        perror("tmpfile");
        return 1;
    }
    for (int c = getchar(); c != EOF; c = getchar()) {
        fputc(c, file);
    }

    long start = find_start(file, n);

    if (ferror(file) || start < 0 || fseek(file, start, SEEK_SET) != 0) {
        perror("temporary file");
        fclose(file);
        return 1;
    }
    for (int c = fgetc(file); c != EOF; c = fgetc(file)) {
        putchar(c);
    }
    fclose(file);
    return 0;
}
```

```output for=ex4.c
a
b
c
d
c
d
```

```output for=ex4.c args="1" input="one\ntwo"
one
two
two
```

```output for=ex4.c args="9" input="x\ny\n"
x
y
x
y
```

The real `tail` reads backwards in blocks of a few thousand bytes, and not byte by byte. For a file of many gigabytes, it needs only the last block.
:::
:::

::: challenge 5 A telephone book on the disk
Write a program that searches in a sorted file with records of equal size, without reading it completely. Each record has 16 bytes for the name (filled up with zeros), and 4 bytes for the number (`int32_t`).

The program needs no arguments. It creates `phone.tmp` with 1000 entries, sorted by name: `user0000` to `user0999`, with the numbers 5000 to 5999. Then it searches for `user0500`, `user0000`, `user0999` and `nobody`, prints the results and whether each search managed with at most 10 reads, and deletes the file.

```
user0500: 5500
user0000: 5000
user0999: 5999
nobody: not found
at most 10 reads per search: yes
```

::: hint
A binary search as in memory: read the record in the middle, compare the names, and go on only in the half in which the name must be. In place of `table[middle]`, there is `fseek` and `fread`.
:::

::: hint
The number of records comes from the size of the file. A thousand records need at most 10 steps, because 2 to the power of 10 is 1024.
:::

::: solution
```c file=ex5.c
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

enum { ENTRIES = 1000 };

struct entry {
    char name[16];
    int32_t number;
};

_Static_assert(sizeof(struct entry) == 20, "a record must have 20 bytes");

static bool create(const char *name)
{
    FILE *file = fopen(name, "wb");

    if (file == NULL) {
        return false;
    }
    for (int i = 0; i < ENTRIES; i++) {
        struct entry e = {.number = 5000 + i};

        snprintf(e.name, sizeof e.name, "user%04d", i % 10000);
        fwrite(&e, sizeof e, 1, file);
    }

    bool ok = !ferror(file);

    return fclose(file) == 0 && ok;
}

static long record_count(FILE *file)
{
    if (fseek(file, 0, SEEK_END) != 0) {
        return -1;
    }
    return ftell(file) / (long)sizeof(struct entry);
}

/* *reads becomes the number of records that were read. */
static bool find(FILE *file, const char *name, int32_t *number, int *reads)
{
    long low = 0;
    long high = record_count(file);

    *reads = 0;
    while (low < high) {
        long middle = low + (high - low) / 2;
        struct entry e = {.number = 0};

        if (fseek(file, middle * (long)sizeof e, SEEK_SET) != 0
            || fread(&e, sizeof e, 1, file) != 1) {
            return false;
        }
        (*reads)++;

        int order = strncmp(name, e.name, sizeof e.name);

        if (order == 0) {
            *number = e.number;
            return true;
        }
        if (order < 0) {
            high = middle;
        } else {
            low = middle + 1;
        }
    }
    return false;
}

int main(void)
{
    const char *names[] = {"user0500", "user0000", "user0999", "nobody"};
    const char *file_name = "phone.tmp";
    bool fast = true;

    if (!create(file_name)) {
        perror(file_name);
        return 1;
    }

    FILE *file = fopen(file_name, "rb");

    if (file == NULL) {
        perror(file_name);
        return 1;
    }
    for (int i = 0; i < 4; i++) {
        int32_t number = 0;
        int reads = 0;

        if (find(file, names[i], &number, &reads)) {
            printf("%s: %d\n", names[i], (int)number);
        } else {
            printf("%s: not found\n", names[i]);
        }
        fast = fast && reads <= 10;
    }
    printf("at most 10 reads per search: %s\n", fast ? "yes" : "no");
    fclose(file);
    remove(file_name);
    return 0;
}
```

```output for=ex5.c
user0500: 5500
user0000: 5000
user0999: 5999
nobody: not found
at most 10 reads per search: yes
```

With a million entries, it would be 20 reads in place of 10. This is the basic idea of an index in a database.
:::
:::

## Quiz [Core]

```quiz
Q: What does `fread(buffer, 4, 10, file)` return if there are only 22 bytes left?
- [ ] 22 :: It returns elements, and not bytes.
- [x] 5 :: Yes: five complete elements of 4 bytes.
- [ ] 0 :: This would be so with one element of 40 bytes.
why: Only complete elements are counted.

Q: How do you find out the size of a file with the functions of this chapter?
- [x] `fseek(file, 0, SEEK_END)`, and then `ftell(file)` :: Yes. Go to the end, and ask where you are.
- [ ] `sizeof file` :: This is the size of the pointer.
- [ ] `fsize(file)` :: There is no such function.
why: The position at the end is the number of the bytes.

Q: What is the safe way to replace a file with settings?
- [ ] Open with `"w"`, and write quickly :: Between emptying and closing, there is nothing left to save you.
- [ ] Delete the old one first, and then write the new one :: Then, for a moment, there is neither of them.
- [x] Write a new file, check everything, and then rename it :: Yes. The old one is there until the new one is complete.
why: Never destroy the last good copy.

Q: Why must a structure with a `char *` not be written with `fwrite`?
- [ ] `fwrite` accepts only numbers :: It accepts any bytes.
- [x] Only the address is written, and it is worthless later :: Yes. The letters are somewhere else.
- [ ] The file would become too large :: It would even be surprisingly small.
why: An address is valid only in the program in which it came into being.
```

## Summary [Core]

::: summary
- `fwrite` and `fread` transfer raw bytes: address, size of one element, number, stream. They return the number of complete elements.
- Always open binary files with `b`.
- `fseek` moves the position, `ftell` tells it. The size: go to the end, and ask.
- With records of equal size, record n begins at `n * size`. One can read and change it by itself.
- Replace safely: new file, check, `rename`.
- `tmpfile` creates a file that disappears by itself.
- Never write pointers into a file.

| To do this | Write this |
|---|---|
| write records | `fwrite(list, sizeof list[0], n, f)` |
| read bytes | `n = fread(buffer, 1, sizeof buffer, f)` |
| go to record i | `fseek(f, i * (long)sizeof r, SEEK_SET)` |
| size | `fseek(f, 0, SEEK_END); size = ftell(f);` |
| to the beginning | `rewind(f)` |
| delete, rename | `remove(name)`, `rename(old, new)` |
:::

The records of this chapter are readable only on a computer that is built like yours. If you send the file to a colleague with a different processor, or read it in ten years with a new version of your program, then it depends on details that you have never thought about. How to build a format that survives this is the topic of the next chapter.
