# Reading and writing files

Until now, everything your programs knew was gone as soon as they ended. This one remembers how many times you have called it:

```c file=counter.c part
#include <stdio.h>

int main(void)
{
    int count = 0;
    FILE *file = fopen("counter.txt", "r");

    if (file != NULL) {
        if (fscanf(file, "%d", &count) != 1) {
            count = 0;
        }
        fclose(file);
    }
    count++;

    file = fopen("counter.txt", "w");
    if (file == NULL) {
        perror("counter.txt");
        return 1;
    }
    fprintf(file, "%d\n", count);
    if (fclose(file) != 0) {
        perror("counter.txt");
        return 1;
    }
    printf("call number %d\n", count);
    return 0;
}
```

```console
$ gcc -std=c17 counter.c -o counter
$ ./counter
call number 1
$ ./counter
call number 2
$ ./counter
call number 3
$ cat counter.txt
3
```

At the first start, there is no `counter.txt` yet. This is not an error here: `fopen` gives `NULL`, and the count stays 0. Then the program creates the file and writes the 1 into it. At the next start, it finds the 1, and so on.

Look at the functions: `fscanf`, `fprintf`. You know them already, only with one more letter in front. That is no coincidence. You have been working with files all the time: the keyboard and the screen *are* files for C. Now you only learn how to open some of your own.

::: goals
- Open files, read them, write them and close them, and check each step
- Read a text file line by line, up to the end
- Tell the end of a file from an error
- Know what each of the modes `r`, `w` and `a` does, before one of them deletes something
:::

## Open, use, close [Core]

Working with a file always has the same three steps:

```c file=write.c
#include <stdio.h>

int main(void)
{
    FILE *file = fopen("shopping.txt", "w");        /* 1. open */

    if (file == NULL) {
        perror("shopping.txt");
        return 1;
    }
    fprintf(file, "bread %d\n", 2);                  /* 2. use */
    fputs("milk 1\n", file);
    if (fclose(file) != 0) {                         /* 3. close */
        perror("shopping.txt");
        return 1;
    }
    printf("saved\n");
    return 0;
}
```

```output for=write.c
saved
```

**1. `fopen(name, mode)`** gives a pointer of the type `FILE *`, or `NULL` if it did not work. `FILE` is an opaque type: what is inside is none of your business. This pointer is called a **stream**, because the data flows through it, one character after the other.

**2. Use it.** For each function that you know from the keyboard and the screen, there is one for any stream:

| Keyboard and screen | Any file |
|---|---|
| `printf(...)` | `fprintf(file, ...)` |
| `scanf(...)` | `fscanf(file, ...)` |
| `putchar(c)` | `fputc(c, file)` |
| `getchar()` | `fgetc(file)` |
| `puts(text)` | `fputs(text, file)` (`fputs` does not add a `\n`, `puts` does) |
| `fgets(line, sizeof line, stdin)` | `fgets(line, sizeof line, file)` |

**3. `fclose(file)`** finishes the work. Only now is it certain that everything has arrived (see [Buffering](09-17-buffering.md)). It returns 0 if everything is all right. That is why one checks its return value after *writing*. If the disk is full, it is often noticed only here.

Three streams are open from the start: **`stdin`** (keyboard), **`stdout`** (screen) and **`stderr`** (messages). `printf(...)` is nothing else than `fprintf(stdout, ...)`.

## The modes [Core]

The second parameter of `fopen` decides what may happen:

| Mode | Reading | Writing | If the file exists | If it does not |
|---|---|---|---|---|
| `"r"` | yes | no | begins at the front | `NULL` |
| `"w"` | no | yes | **is emptied at once** | is created |
| `"a"` | no | yes, always at the end | the content stays | is created |
| `"r+"` | yes | yes | begins at the front, the content stays | `NULL` |
| `"w+"` | yes | yes | **is emptied at once** | is created |
| `"wx"` | no | yes | `NULL` | is created |

Read the second row once more. `fopen("letter.txt", "w")` deletes the content of the letter *in this moment*, before you have written a single character. There is no question, and there is no way back. Whoever wants to *add* something takes `"a"`. And whoever wants to be sure that nothing is overwritten takes `"wx"`: then `fopen` fails if the file is already there.

```c file=append.c
#include <stdio.h>

static int add_line(const char *name, const char *text)
{
    FILE *file = fopen(name, "a");

    if (file == NULL) {
        return -1;
    }
    fprintf(file, "%s\n", text);
    return fclose(file);
}

int main(void)
{
    remove("diary.txt");        /* delete an old one */
    if (add_line("diary.txt", "Monday: rain") != 0
        || add_line("diary.txt", "Tuesday: sun") != 0) {
        perror("diary.txt");
        return 1;
    }

    FILE *file = fopen("diary.txt", "r");
    char line[80] = "";

    if (file == NULL) {
        perror("diary.txt");
        return 1;
    }
    while (fgets(line, sizeof line, file) != NULL) {
        fputs(line, stdout);
    }
    fclose(file);
    remove("diary.txt");
    return 0;
}
```

```output for=append.c
Monday: rain
Tuesday: sun
```

::: mental-model A book and a finger
Opening a file is like taking a book from the shelf and putting a finger on the first letter. Everything you read or write happens at the finger, and the finger moves on by itself. You cannot read the same thing twice, unless you move the finger back (this is possible, see [Binary files and positions](09-18-binary-files-and-positions.md)).

`"a"` puts the finger behind the last letter. `"w"` tears out all the pages first. And whoever has finished puts the book back. If you never put any book back, there is no room on your table one day, and you cannot take a new one.

When you write in the middle of a file (with `"r+"`), the new letters *replace* the old ones. Nothing is pushed aside.

**Where this breaks down:** two people can each have a finger in the same file at the same time. Then both write, and nobody notices anything about the other.
:::

## Reading up to the end [Core]

The pattern for text files, which you will need a hundred times:

```c part
char line[256] = "";

while (fgets(line, sizeof line, file) != NULL) {
    /* do something with the line */
}
```

`fgets` gives `NULL` when nothing more comes. But "nothing more comes" can have **two reasons**: the file has ended, or an error has occurred (somebody has pulled out the USB stick). The loop looks the same in both cases. That is why there are two functions with which one asks *afterwards*:

```c file=sum.c input="12\n30\n8\n"
#include <stdio.h>

/* Without an argument, it reads from the keyboard. */
int main(int argc, char *argv[])
{
    const char *name = argc > 1 ? argv[1] : "stdin";
    FILE *file = argc > 1 ? fopen(name, "r") : stdin;
    int number = 0;
    long sum = 0;

    if (file == NULL) {
        perror(name);
        return 1;
    }
    while (fscanf(file, "%d", &number) == 1) {
        sum += number;
    }
    if (ferror(file)) {
        perror(name);
        fclose(file);
        return 1;
    }
    if (!feof(file)) {
        fprintf(stderr, "%s: not a number\n", name);
        fclose(file);
        return 1;
    }
    fclose(file);
    printf("sum %ld\n", sum);
    return 0;
}
```

```output for=sum.c
12
30
8
sum 50
```

```output for=sum.c input="12\nthirty\n" exit=1
12
thirty
stdin: not a number
```

```output for=sum.c args="missing.txt" input="" exit=1
missing.txt: No such file or directory
```

```output for=sum.c args="/etc" input="" exit=1
/etc: Is a directory
```

- **`ferror(file)`**: has there been an error with this stream?
- **`feof(file)`**: did somebody already try to read *beyond* the end?

So there are three possible reasons for the end of the loop, and the program tells all three apart: error, unexpected content, and real end. (Look at the last test: on Linux, a folder can be opened, but not read. And one shortcut: if the program reads from the keyboard, it closes `stdin`, although it has not opened it. That does no harm here, because the program ends directly after it.)

**`feof` looks back, and not forward.** It does not say "there is nothing left", but "the last attempt failed because of the end". That is why it does *not* belong into the condition of the loop. See the first mistake below.

```flow alt="A reading function has delivered nothing. Was there an error? ferror. If yes, report it with perror. If not: is it the end? feof. If yes, everything has been read. If not, there is something in the file that does not fit."
A reading function has delivered nothing -> Does `ferror(file)` say that there was an error? -no-> Does `feof(file)` say that the file is at its end? -yes-> Everything has been read [good]
Does `ferror(file)` say that there was an error? -yes-> Report it, for example with `perror` [bad]
Does `feof(file)` say that the file is at its end? -no-> There is something in the file that does not fit the format [bad]
```

```quiz
Q: What happens with `fopen("notes.txt", "w")` if `notes.txt` contains 100 lines?
- [ ] The new lines are added at the end :: For this, there is `"a"`.
- [x] The 100 lines are gone at once :: Yes, even if you do not write anything afterwards.
- [ ] `fopen` gives `NULL` :: This would be so with `"wx"`.
why: `"w"` means: begin with an empty file.
```

## A whole program: number the lines [Core]

```c file=number-lines.c part
#include <stdio.h>
#include <string.h>

/* Copies in to out, with a number in front of each line. 0: ok, -1: error. */
static int number_lines(FILE *in, FILE *out)
{
    char line[256] = "";
    int number = 0;
    int at_start = 1;           /* a very long line comes in several pieces */

    while (fgets(line, sizeof line, in) != NULL) {
        if (at_start) {
            number++;
            fprintf(out, "%3d  ", number);
        }
        fputs(line, out);
        at_start = strchr(line, '\n') != NULL;
    }
    return ferror(in) || ferror(out) ? -1 : 0;
}

int main(int argc, char *argv[])
{
    if (argc != 3) {
        fprintf(stderr, "Usage: number-lines from to\n");
        return 1;
    }

    FILE *in = fopen(argv[1], "r");

    if (in == NULL) {
        perror(argv[1]);
        return 1;
    }

    FILE *out = fopen(argv[2], "w");

    if (out == NULL) {
        perror(argv[2]);
        fclose(in);
        return 1;
    }

    int result = number_lines(in, out);

    if (result != 0) {
        fprintf(stderr, "error while reading or writing\n");
    }
    fclose(in);
    if (fclose(out) != 0) {
        perror(argv[2]);
        result = -1;
    }
    if (result != 0) {
        return 1;
    }
    printf("done\n");
    return 0;
}
```

First, `printf` in the terminal writes a small example into `poem.txt`. Then our program numbers its lines:

```console
$ printf 'Roses are red,\nviolets are blue,\n\nthis is line four.\n' > poem.txt
$ gcc -std=c17 number-lines.c -o number-lines && ./number-lines poem.txt numbered.txt
done
$ cat numbered.txt
  1  Roses are red,
  2  violets are blue,
  3  
  4  this is line four.
```

Three things in it are worth copying:

1. **The work is done by a function that gets two `FILE *`.** It does not know where they come from. For a test, one can hand over `stdin` and `stdout`: `number_lines(stdin, stdout)`.
2. **Writing errors are collected.** One need not check every `fprintf`. If one of them fails, the stream remembers it, and one single `ferror` at the end tells you about it. And `fclose` writes the last part of the data, so its result is checked as well. (The very short examples at the beginning of this chapter only check `fclose`. For a few lines, nothing is written before it.)
3. **Whatever was opened is closed**, on every way out.

::: in-firmware Files without a disk
Most small chips have no files: there is nothing there but memory with addresses. If a device has an SD card, a library is added that understands the format of the card, for example *FatFs*. Its functions are called `f_open`, `f_write` and `f_close`, and they work nearly as here. Two things are more important there: writing takes long and at irregular times (sometimes a hundred milliseconds), and somebody can switch off the device in the middle of it. So one writes rarely, closes quickly, and builds the file so that the program can recognise a last entry of which only one half was written. See [Saving data that travels](09-19-saving-data-that-travels.md).
:::

## Mistakes everyone makes [Core]

::: mistake feof in the condition of the loop
```c file=feof-loop.c broken
#include <stdio.h>

int main(void)
{
    FILE *file = fopen("numbers.txt", "w+");
    int number = 0;

    if (file == NULL) {
        return 1;
    }
    fputs("1\n2\n3\n", file);
    rewind(file);               /* back to the beginning */

    while (!feof(file)) {
        if (fscanf(file, "%d", &number) == EOF) {
            /* nothing was read, but the loop goes on */
        }
        printf("%d ", number);
    }
    printf("\n");
    fclose(file);
    remove("numbers.txt");
    return 0;
}
```

```output for=feof-loop.c
1 2 3 3
```

**What you see:** the last number appears twice.

**Why:** after the 3 has been read, there is still the newline. Nobody has tried to read *beyond* the end yet. So `feof` says "no". The loop runs once more, `fscanf` fails, and `number` still has its old value.

**Fixed:** `while (fscanf(file, "%d", &number) == 1)`

**How to avoid it:** the condition of the loop is the *reading function itself*. `feof` comes only afterwards, in order to find out the reason.
:::

::: mistake Not checking fopen
```c file=unchecked.c broken exit=SIGSEGV
#include <stdio.h>

int main(void)
{
    FILE *file = fopen("does-not-exist.txt", "r");
    char line[80] = "";

    printf("reading ...\n");
    fflush(stdout);
    if (fgets(line, sizeof line, file) != NULL) {
        printf("%s", line);
    }
    return 0;
}
```

```output for=unchecked.c
reading ...
```

**What you see:** a crash.

**Why:** `fopen` has returned `NULL`, and `fgets` follows this pointer.

**Fixed:** `if (file == NULL) { perror("does-not-exist.txt"); return 1; }`

**How to avoid it:** write the check at the same moment as the `fopen`, before you think about anything else.
:::

Some shorter ones:

- **`char c = fgetc(file)`** in place of `int`. Then `EOF` cannot be told apart from a real character. You know this from [Reading characters](06-13-safe-input.md).
- **Forgetting `fclose`.** The number of files that may be open at the same time is limited, often to 1024. After that, `fopen` fails, and nobody understands why.
- **Using a stream after `fclose`.** This is like a pointer after `free`: undefined.
- **Paths on Windows**: `"C:\new\test.txt"` contains `\n` and `\t`. Write `"C:/new/test.txt"`, this works there as well.
- **Searching for the file in the wrong folder.** A name without a path means "in the folder in which the program was *started*", and not in the one in which it lies.

::: wondering
**Why does `printf` not need any `fopen`?** `stdout` is opened before `main` begins. This is done by the C library during the start.

**Can I change a file while I am reading it?** With `"r+"`, it is possible, but only if the new text is exactly as long as the old one. The usual method: read from the old one, write to a new one with a different name, and in the end, replace the old one with `rename`. See [Binary files and positions](09-18-binary-files-and-positions.md).

**What is `/dev/stdin`?** On Linux, a file name that means the standard input. In this way, a program that wants a file name can also read from the keyboard.
:::

::: tip Take FILE * as a parameter
Write functions that work with an *open* stream, and do not open anything themselves: `int load(FILE *in, struct settings *s)`. Then you can feed them from a file, from the keyboard, or in a test from a string in memory. (The POSIX function `fmemopen(text, strlen(text), "r")` gives you a `FILE *` for it.) And the function that opens is also the one that closes. So it is always clear who is responsible.
:::

::: bug-story Nine tenths of a film
In 1998, the film studio Pixar was working on *Toy Story 2*. All the characters, scenes and models were files on Unix computers. One day, somebody typed a command for deleting files in the wrong folder. The computer did what it had been told, and began to go through the whole project.

Oren Jacob, one of the technical directors, was just looking at the folder with a character. On the screen, there was less and less in it from one moment to the next. He called the people who looked after the computers and told them to pull the plug of the machine with the film. When it was running again, about nine tenths of the film were gone.

No problem, there was a backup. But the backups had been failing for weeks. The program that made them had not told anybody, and nobody had tried to read one of them.

What saved the film was a coincidence: Galyn Susman, a technical director as well, had been working at home because of a new baby, and had a copy of the film on her computer there. The computer was carefully brought to the studio. With its files and other remains, the film could be put together again. (Some time later, the studio decided that the story was not good enough, and made most of the film anew.)

Two lessons for this chapter: something that deletes does not ask. And something that is supposed to save must *say* whether it has worked, and somebody has to listen.
:::

## Putting a character back [Deeper]

Sometimes, one only knows from the *next* character that one has already read too far. For numbers in a text, for example: the number ends at the first character that is not a digit. But this one belongs to the next word. `ungetc(c, file)` puts it back:

```c file=ungetc.c input="12apples 7pears"
#include <ctype.h>
#include <stdio.h>

/* Skips white space, and reads digits. The first other character stays in the stream. */
static int read_number(FILE *in)
{
    int value = 0;
    int c = fgetc(in);

    while (c != EOF && isspace(c)) {
        c = fgetc(in);
    }
    while (c != EOF && isdigit(c)) {
        value = value * 10 + (c - '0');
        c = fgetc(in);
    }
    if (c != EOF) {
        ungetc(c, in);
    }
    return value;
}

int main(void)
{
    char word[32] = "";
    int number = read_number(stdin);

    while (scanf("%31s", word) == 1) {
        printf("%d of %s\n", number, word);
        number = read_number(stdin);
    }
    return 0;
}
```

```output for=ungetc.c
12apples 7pears
12 of apples
7 of pears
```

At least *one* character can always be put back. More is not guaranteed. The file itself is not changed: the character only waits in the memory of the stream.

And one word about **`fscanf`**: it has the same traps as `scanf`. If something does not fit, the text stays in the stream, and the next call fails at the same place again. So for files that people edit by hand, another way is better: read a line with `fgets`, and then take it apart with `sscanf`. If a line is wrong, you can name its number, and go on with the next one.

## The exact rules [Expert]

- `EOF` is a negative constant, usually -1. The functions that hand back a character return it as an `unsigned char` converted to `int`, or `EOF`.
- If a file is opened with a `+` for both, you must not simply change between writing and reading. After writing, call `fflush`, `rewind` or `fseek` (see [Binary files and positions](09-18-binary-files-and-positions.md)) before you read. After reading, call `rewind` or `fseek` before you write. Otherwise, the behaviour is undefined.
- At the normal end of the program (`return` from `main` or `exit`), all open streams are closed. After `abort` or a crash, they are not.
- `"x"` has existed since C11. It can be combined only with `w`.
- The modes in this chapter open a file as *text*. For text, the system may change characters. On Windows, `\n` becomes the two bytes `\r\n` when writing. On Linux, nothing is changed.
- Whether the last line of a text file needs a newline is implementation-defined. Your program should be able to cope with both.
- `fgets` gives `NULL` at the end if *no* character was read. If the last line has no newline, it is handed over normally.
- `FOPEN_MAX` (at least 8) and `FILENAME_MAX` name the limits of the library.

## Exercises [Core]

Save your answers in `my-work/09-16/`, and check them from there with
`python3 ../../tools/try.py 09-16 1`.

::: exercise 1 Predict, then change
What does this program print?

```c file=ex1-start.c
#include <stdio.h>

static void put(const char *mode, const char *text)
{
    FILE *file = fopen("ex1.tmp", mode);

    if (file != NULL) {
        fputs(text, file);
        fclose(file);
    }
}

int main(void)
{
    put("w", "one ");
    put("a", "two ");
    put("w", "three ");
    put("a", "four ");
    put("r", "five ");

    FILE *file = fopen("ex1.tmp", "r");
    char line[80] = "";

    if (file != NULL && fgets(line, sizeof line, file) != NULL) {
        printf("%s\n", line);
    }
    if (file != NULL) {
        fclose(file);
    }
    remove("ex1.tmp");
    return 0;
}
```

```output for=ex1-start.c predict
three four
```

Save it as `ex1.c`, and change one single letter in `main` so that the output is `one two three four`.

::: hint
Which mode empties the file?
:::

::: hint
Writing to a stream that was opened with `"r"` fails, and here, nobody looks at it.
:::

::: solution
```c file=ex1.c
#include <stdio.h>

static void put(const char *mode, const char *text)
{
    FILE *file = fopen("ex1.tmp", mode);

    if (file != NULL) {
        fputs(text, file);
        fclose(file);
    }
}

int main(void)
{
    put("w", "one ");
    put("a", "two ");
    put("a", "three ");
    put("a", "four ");
    put("r", "five ");

    FILE *file = fopen("ex1.tmp", "r");
    char line[80] = "";

    if (file != NULL && fgets(line, sizeof line, file) != NULL) {
        printf("%s\n", line);
    }
    if (file != NULL) {
        fclose(file);
    }
    remove("ex1.tmp");
    return 0;
}
```

```output for=ex1.c
one two three four
```
:::
:::

::: exercise 2 Complete the statistics
Complete `count_text`. It reads a stream up to its end, and counts lines, words and characters, like the tool `wc`. A line is counted at each `\n`. A word is a group of characters without white space. Every character counts, also spaces and `\n`. For `two words\n`, the result is `1 2 10`. Save the program as `ex2.c`.

```c file=ex2-starter.c starter
#include <ctype.h>
#include <stdbool.h>
#include <stdio.h>

struct counts {
    long lines;
    long words;
    long characters;
};

/* Returns false if reading failed. */
static bool count_text(FILE *in, struct counts *c)
{
    /* your code here */
}

int main(void)
{
    struct counts c = {0};

    if (!count_text(stdin, &c)) {
        perror("stdin");
        return 1;
    }
    printf("%ld %ld %ld\n", c.lines, c.words, c.characters);
    return 0;
}
```

::: hint
Read with `fgetc` into an `int`. Remember whether you are in a word at the moment.
:::

::: hint
A new word begins if the character is not white space, and you were not in a word before.
:::

::: solution
```c file=ex2.c input="two words\n\n  three  more words\n"
#include <ctype.h>
#include <stdbool.h>
#include <stdio.h>

struct counts {
    long lines;
    long words;
    long characters;
};

/* Returns false if reading failed. */
static bool count_text(FILE *in, struct counts *c)
{
    bool in_word = false;

    for (int ch = fgetc(in); ch != EOF; ch = fgetc(in)) {
        c->characters++;
        if (ch == '\n') {
            c->lines++;
        }
        if (isspace(ch)) {
            in_word = false;
        } else if (!in_word) {
            in_word = true;
            c->words++;
        }
    }
    return !ferror(in);
}

int main(void)
{
    struct counts c = {0};

    if (!count_text(stdin, &c)) {
        perror("stdin");
        return 1;
    }
    printf("%ld %ld %ld\n", c.lines, c.words, c.characters);
    return 0;
}
```

```output for=ex2.c
two words

  three  more words
3 5 31
```

```output for=ex2.c input=""
0 0 0
```

```output for=ex2.c input="no newline"
no newline
1 2 11
```
:::
:::

::: exercise 3 Repair the high score
The program stores the highest score in a file. For each score that is handed over as an argument, it reads the old record and writes a new one if necessary. For `./ex3 50 30 70`, it should print `new record: 50`, `record stays 50`, `new record: 70`. There are four mistakes, all in `play`. (`atoi` in `main` makes an `int` out of a text, without any check. For a small game, this is enough.) Save it as `ex3.c`.

```c file=ex3-starter.c starter
#include <stdio.h>
#include <stdlib.h>

static const char *const file_name = "score.tmp";

static void play(int score)
{
    int record = 0;
    FILE *file = fopen(file_name, "w");

    fscanf(file, "%d", &record);

    if (score > record) {
        file = fopen(file_name, "a");
        fprintf(file, "%d", score);
        printf("new record: %d\n", score);
    } else {
        printf("record stays %d\n", record);
    }
}

int main(int argc, char *argv[])
{
    remove(file_name);
    for (int i = 1; i < argc; i++) {
        play(atoi(argv[i]));
    }
    remove(file_name);
    return 0;
}
```

::: hint
For each `fopen`: which mode is right? And what if the file does not exist yet?
:::

::: hint
How many times is something opened, and how many times closed?
:::

::: solution
```c file=ex3.c args="50 30 70"
#include <stdio.h>
#include <stdlib.h>

static const char *const file_name = "score.tmp";

static void play(int score)
{
    int record = 0;
    FILE *file = fopen(file_name, "r");

    if (file != NULL) {                     /* no file: no record yet */
        if (fscanf(file, "%d", &record) != 1) {
            record = 0;
        }
        fclose(file);
    }

    if (score <= record) {
        printf("record stays %d\n", record);
        return;
    }
    file = fopen(file_name, "w");
    if (file == NULL) {
        perror(file_name);
        return;
    }
    fprintf(file, "%d\n", score);
    if (fclose(file) != 0) {
        perror(file_name);
        return;
    }
    printf("new record: %d\n", score);
}

int main(int argc, char *argv[])
{
    remove(file_name);
    for (int i = 1; i < argc; i++) {
        play(atoi(argv[i]));
    }
    remove(file_name);
    return 0;
}
```

```output for=ex3.c
new record: 50
record stays 50
new record: 70
```

The four: `"w"` for reading (which even deletes the record), `"a"` for writing, no check for `NULL`, and no `fclose`.
:::
:::

::: exercise 4 From an empty file
Write a program `ex4.c` that reads a file with settings from the standard input. Each line has the form `name = value`. Empty lines and lines beginning with `#` are passed over. For each wrong line, print the number of the line on `stderr`, and go on. At the end, print all the settings in the order of the file. If a name appears twice, the last value counts, at the place of the first one.

For the input

```
# device
name = kitchen

target = 21
this is wrong
target = 19
```

the output is

```
line 5: expected name = value
name: kitchen
target: 19
```

At most 20 settings, names and values with at most 31 characters without spaces. A 21st setting counts as a wrong line. If there were wrong lines, return 1.

::: hint
`fgets` for the line, then `sscanf(line, " %31[^ =] = %31s", name, value) == 2`. (`%31[^ =]` reads up to 31 characters that are neither a space nor an equals sign.)
:::

::: hint
Recognise a comment by the first character that is not white space. `sscanf(line, " %c", &first)` gives it, or does not return 1 for an empty line.
:::

::: solution
```c file=ex4.c input="# device\nname = kitchen\n\ntarget = 21\nthis is wrong\ntarget = 19\n" exit=1
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

enum { SETTINGS = 20, LENGTH = 32 };

struct setting {
    char name[LENGTH];
    char value[LENGTH];
};

static struct setting settings[SETTINGS];
static int setting_count;

static bool set(const char *name, const char *value)
{
    int i = 0;

    while (i < setting_count && strcmp(settings[i].name, name) != 0) {
        i++;
    }
    if (i == SETTINGS) {
        return false;
    }
    if (i == setting_count) {
        strcpy(settings[i].name, name);
        setting_count++;
    }
    strcpy(settings[i].value, value);
    return true;
}

/* Hands back the number of wrong lines. */
static int load(FILE *in)
{
    char line[200] = "";
    int number = 0;
    int errors = 0;

    while (fgets(line, sizeof line, in) != NULL) {
        char first = ' ';
        char name[LENGTH] = "";
        char value[LENGTH] = "";

        number++;
        if (sscanf(line, " %c", &first) != 1 || first == '#') {
            continue;
        }
        if (sscanf(line, " %31[^ =] = %31s", name, value) != 2) {
            fprintf(stderr, "line %d: expected name = value\n", number);
            errors++;
        } else if (!set(name, value)) {
            fprintf(stderr, "line %d: too many settings\n", number);
            errors++;
        }
    }
    return errors;
}

int main(void)
{
    int errors = load(stdin);

    if (ferror(stdin)) {
        perror("stdin");
        return 1;
    }
    for (int i = 0; i < setting_count; i++) {
        printf("%s: %s\n", settings[i].name, settings[i].value);
    }
    return errors == 0 ? 0 : 1;
}
```

```output for=ex4.c
# device
name = kitchen

target = 21
this is wrong
line 5: expected name = value
target = 19
name: kitchen
target: 19
```

```output for=ex4.c input="a=1\n  b =2" exit=0
a=1
  b =2
a: 1
b: 2
```

`load` works with any stream. In the wrap-up of this part, the thermostat will use exactly this function for its settings.
:::
:::

::: challenge 5 The merge
Two files contain numbers, one per line, each file sorted in ascending order. Write a program `ex5 first second result` that merges them into a third file, which is sorted as well. The files can be larger than the memory. So you must never read a whole file. At the end, print how many numbers there were, as in `7 numbers`.

For problems (a file cannot be opened, something in it is not a number, writing fails), print a message on `stderr` and return 1. All the files that are open must be closed in any case.

So that the program can be checked, it creates two example files itself if it is called without arguments, `a.tmp` with 1, 4, 4, 9 and `b.tmp` with 2, 4, 10. It merges them into `ab.tmp`. Only in this case, it also prints the numbers in one line, before the line with how many there are.

```
1 2 4 4 4 9 10
7 numbers
```

::: hint
Keep one number from each file in the memory, and a `bool` that says whether there is one. Write the smaller one, and read the next one from *its* file.
:::

::: hint
A function `bool next(FILE *in, int *value)` for the reading. After the loop, ask `ferror` and `feof` for both files.
:::

::: solution
```c file=ex5.c
#include <stdbool.h>
#include <stdio.h>

static bool next(FILE *in, int *value)
{
    return fscanf(in, "%d", value) == 1;
}

/* Hands back how many numbers were written, or -1. */
static long merge(FILE *a, FILE *b, FILE *out)
{
    int x = 0;
    int y = 0;
    bool have_x = next(a, &x);
    bool have_y = next(b, &y);
    long count = 0;

    while (have_x || have_y) {
        if (have_x && (!have_y || x <= y)) {
            fprintf(out, "%d\n", x);
            have_x = next(a, &x);
        } else {
            fprintf(out, "%d\n", y);
            have_y = next(b, &y);
        }
        count++;
    }
    /* both must have come to a real end */
    return feof(a) && feof(b) && !ferror(out) ? count : -1;
}

static bool create(const char *name, const char *content)
{
    FILE *file = fopen(name, "w");

    if (file == NULL) {
        return false;
    }
    fputs(content, file);
    return fclose(file) == 0;
}

static long merge_files(const char *first, const char *second, const char *result)
{
    long count = -1;
    FILE *a = fopen(first, "r");
    FILE *b = fopen(second, "r");
    FILE *out = a != NULL && b != NULL ? fopen(result, "w") : NULL;

    if (a == NULL) {
        perror(first);
    } else if (b == NULL) {
        perror(second);
    } else if (out == NULL) {
        perror(result);
    } else {
        count = merge(a, b, out);
        if (count < 0) {
            fprintf(stderr, "wrong content, or reading or writing failed\n");
        }
    }
    if (a != NULL) {
        fclose(a);
    }
    if (b != NULL) {
        fclose(b);
    }
    if (out != NULL && fclose(out) != 0) {
        perror(result);
        count = -1;
    }
    return count;
}

int main(int argc, char *argv[])
{
    const char *names[] = {"a.tmp", "b.tmp", "ab.tmp"};

    if (argc == 4) {
        for (int i = 0; i < 3; i++) {
            names[i] = argv[i + 1];
        }
    } else if (argc != 1) {
        fprintf(stderr, "Usage: ex5 [first second result]\n");
        return 1;
    } else if (!create(names[0], "1\n4\n4\n9\n") || !create(names[1], "2\n4\n10\n")) {
        perror("creating the examples");
        return 1;
    }

    long count = merge_files(names[0], names[1], names[2]);

    if (count < 0) {
        return 1;
    }
    if (argc == 1) {
        FILE *file = fopen(names[2], "r");
        int value = 0;

        for (long i = 0; file != NULL && next(file, &value); i++) {
            printf("%d%s", value, i + 1 < count ? " " : "\n");
        }
        if (file != NULL) {
            fclose(file);
        }
        for (int i = 0; i < 3; i++) {
            remove(names[i]);
        }
    }
    printf("%ld numbers\n", count);
    return 0;
}
```

```output for=ex5.c
1 2 4 4 4 9 10
7 numbers
```

```output for=ex5.c args="no.tmp none.tmp out.tmp" exit=1
no.tmp: No such file or directory
```

This is the second half of a merge sort. In this way, one can sort files that are a hundred times larger than the memory: sort pieces that fit, and then merge them.
:::
:::

## Quiz [Core]

```quiz
Q: What is the right condition for reading all the lines of a file?
- [ ] `while (!feof(file))` :: `feof` says "yes" only after an attempt has failed. So the last line comes twice.
- [x] `while (fgets(line, sizeof line, file) != NULL)` :: Yes. The reading function says itself whether it has read something.
- [ ] `while (file != NULL)` :: The pointer does not change by reading.
why: Read, and look at the result of the reading.

Q: Why should one check the return value of `fclose` after writing?
- [x] Because some errors, such as a full disk, are only noticed then :: Yes. Only when closing is the rest really written.
- [ ] Because the file stays open otherwise :: It is closed anyway.
- [ ] Because `fclose` returns the number of characters :: It returns 0 or `EOF`.
why: Until `fclose`, a part of the data may still be in the memory.

Q: You want to add a line to an existing file. Which mode?
- [x] `"a"` :: Yes, *append*.
- [ ] `"w"` :: This would delete everything.
- [ ] `"r"` :: With it, one cannot write.
why: `"a"` always writes at the end.

Q: The reading loop has ended. How do you find out whether there was an error?
- [ ] With `errno` alone :: It could contain something old.
- [ ] Not at all :: This is exactly what the two functions are for.
- [x] With `ferror(file)` :: Yes. And with `feof(file)`, whether the end was reached.
why: End and error look the same in the loop. After it, one asks.
```

## Summary [Core]

::: summary
- Open, check, use, close. Always in this order, and always all four.
- `"r"` reads, `"w"` **empties** and writes, `"a"` appends, `"wx"` refuses if the file exists.
- `fprintf`, `fscanf`, `fgets`, `fputs`, `fgetc` and `fputc` work with any stream, also with `stdin`, `stdout` and `stderr`.
- The condition of a reading loop is the reading function itself, and never `feof`.
- After the loop: `ferror` for an error, `feof` for the end.
- Functions should get a `FILE *`. Whoever opens also closes.

| To do this | Write this |
|---|---|
| open | `FILE *f = fopen(name, "r"); if (f == NULL) { perror(name); return 1; }` |
| line by line | `while (fgets(line, sizeof line, f) != NULL)` |
| character by character | `for (int c = fgetc(f); c != EOF; c = fgetc(f))` |
| write | `fprintf(f, "%d\n", x)` |
| finish writing | `if (fclose(f) != 0) perror(name);` |
| put a character back | `ungetc(c, f)` |
:::

"Only when closing is it certain that everything has arrived." Where is the data until then? And why do the last lines of the output sometimes disappear when a program crashes, although `printf` was called long before? Between your program and the disk, there is a waiting room. The next chapter is about it.
