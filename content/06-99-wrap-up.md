# Part 6 wrap-up

In 1986, Jon Bentley wrote a regular column in a well-known magazine for computer scientists. For one of them, he gave a task to Donald Knuth, one of the most famous computer scientists of all: read a text and print the most frequent words in it, with their numbers. Knuth wrote a program for it, several pages long, with a clever way of storing the words. It was written so that one could read it like an essay.

Bentley asked Doug McIlroy, from the team that had made the Unix system, for his opinion about Knuth's program. McIlroy praised it. But he found it too much work to write such a thing from the beginning, for one single task. He showed how he would do it himself: with six calls of small programs that every Unix system already had. Here is the same idea on your computer:

```console
$ printf 'The cat saw the dog.\nThe dog saw the cat, too.\n' > cat.txt
$ tr -cs A-Za-z '\n' < cat.txt | tr A-Z a-z | sort | uniq -c | sort -rn | head -n 3
      4 the
      2 saw
      2 dog
```

The sign `|` connects two programs: what the left one prints becomes the input of the right one. So the text runs through all six, one after the other. The first `tr` puts each word on a line of its own, and the second one makes capital letters small. `sort` brings equal words together. `uniq -c` counts neighbours that are equal, and the second `sort` puts the largest number first. `head` shows the first three lines. (You need not learn the letters behind the `-` by heart. They are options, and the manual page of each program explains them.) (Among words that occur equally often, the order here is not that of the alphabet. Your tool will do better.)

Both had shown something important: Knuth, how one builds a good tool, and McIlroy, how much one can do by combining small tools. In this wrap-up, you build such a tool yourself: small, reliable, and suited to be combined with others.

::: goals
- Build a command-line tool that reads any text and has options
- Bring together pointers, strings, function pointers and safe input
- Handle errors as a good tool does
- Find out which chapters deserve a second look
:::

## What you can do now [Core]

| Can you ... | If not, look here |
|---|---|
| draw what `*p = 5` and `p = &b` do? | [Addresses and pointers](06-01-addresses-and-pointers.md) |
| let a function hand back two results? | [The swap example](06-02-the-swap-example.md) |
| say why `p + 1` moves by 4 bytes? | [Pointer arithmetic](06-03-pointer-arithmetic.md) |
| say when an array is not a pointer? | [Arrays versus pointers](06-04-arrays-versus-pointers.md) |
| say what is constant in `int *const p`? | [Const correctness](06-05-const-correctness.md) |
| read `const char *list[10]` and `int (*row)[4]`? | [Reading declarations](06-07-reading-declarations.md) |
| hand over a rule to a sorting function? | [Function pointers](06-08-function-pointers.md) |
| say why `strncpy` is a trap? | [String functions](06-10-string-functions.md) |
| choose between `memcpy` and `memmove`? | [Memory functions](06-11-memory-functions.md) |
| find out whether `snprintf` cut something off? | [Building and splitting strings](06-12-building-and-splitting-strings.md) |
| read a number so that nothing can go wrong? | [Safe input](06-13-safe-input.md) |
| count the characters in `Zoë`? | [Unicode and UTF-8](06-14-unicode-and-utf-8.md) |

## Project: a word counter [Core]

### What it does

The tool reads a text from its standard input and prints statistics. You start it with a file like this: `./ex1 < cat.txt`. For the file from above, it prints:

```
lines 2
words 11
characters 47
```

With options, it does more:

| Call | Prints in addition |
|---|---|
| `./ex1 -t 3` | the 3 most frequent words, with their numbers |
| `./ex1 -a` | all words in alphabetical order, with their numbers |

### The rules

- A **line** is counted for each `\n`. If there is still something behind the last one, that counts as a line as well.
- A **word** consists of letters, digits, apostrophes (`'`), and all bytes from 128 on. Everything else separates words. So `don't` and `Zoë` are one word each.
- **Characters** are code points of UTF-8. So count every byte that is not a continuation byte, also the spaces and the `\n`.
- Capital and small letters count as the same in the lists. For that, ASCII letters are turned into small ones. (Others stay as they are. A full solution would need a library.)
- With `-t`, the most frequent word comes first. For equal numbers, the alphabet decides.
- The lists look like this: the number, 5 places wide, a space, and the word.
- At most 1000 different words are remembered, with at most 31 bytes each. Longer words are cut off. When the table is full, further *new* words are not entered. They still count for the number of words, and words that are already in the table are still counted there. At the end, the tool prints one message on `stderr`, such as `Only the first 1000 different words were listed.`
- The two options cannot be combined. For everything else behind `./ex1`, it prints a short help text on `stderr` and returns 1. How you word it is up to you.

The number behind `-t` must be from 1 to 1000. So `-t` alone, `-t x` and `-t 0` are wrong. If there are fewer words than this number, it lists all of them.

For `./ex1 -t 3 < cat.txt`, the complete output is:

```
lines 2
words 11
characters 47
    4 the
    2 cat
    2 dog
```

### The plan

The program reads *one character at a time* with `getchar`. So lines can be as long as they like. It only has to remember whether it is *in a word* at the moment, and which letters it has collected:

```flow alt="Read a character. Does it belong to a word? If yes, append it to the current word. If no: was there a word? Then the word is finished and is entered into the table. Then the next character."
Read the next character -> Does it belong to a word? -yes-> Append it to the current word -> Read the next character
Does it belong to a word? -no-> Was there a word just before it? -yes-> The word is finished: enter it into the table -> Read the next character
Was there a word just before it? -no-> Read the next character
```

(The diagram shows only the words. With each character, the program also counts characters and lines. And when `getchar` hands back `EOF`, the loop ends. Then a word may still be waiting that has to be entered.)

The table consists of two arrays that belong together. `MAX_WORDS` is 1000, and `WIDTH` is 32: 31 bytes and the end mark. `words[i]` is a word, and `counts[i]` says how often it occurred.

```c
char words[MAX_WORDS][WIDTH];
int counts[MAX_WORDS];
size_t used;    /* how many rows are filled */
```

For sorting, there is a trick. If you exchanged the words themselves, you would have to keep both arrays in step. It is easier to sort a *third* array that contains only the numbers of the rows, `order[0]`, `order[1]` and so on. At the start, `order` contains 0, 1, 2, 3 and so on. Then you sort it with one of the methods that you know, selection sort or insertion sort. But when you compare two entries, you do not compare the numbers themselves. You look up the *words* or the *counts* in these two rows.

You have met this idea when you sorted [an array of pointers to texts](06-06-pointers-to-pointers.md): the data stay where they are, and only the order changes. For the cat text, sorted by the number:

```layers alt="The rows of the table: row 0 is the, 4 times. Row 1 is cat, 2 times. Row 2 is saw, 2 times. Row 3 is dog, 2 times. Row 4 is too, once. After sorting by number and then by the alphabet, order contains 0, 1, 3, 2, 4."
Row | 0 | 1 | 2 | 3 | 4
`words` | the | cat | saw | dog | too
`counts` | 4 | 2 | 2 | 2 | 1
`order`, sorted | 0 | 1 | 3 | 2 | 4
```

`order` says: print row 0 first, then row 1, then row 3, then row 2, then row 4. So "dog" comes before "saw", although it stands behind it in the table.

::: mental-model The box of index cards
Imagine the text being read aloud to you. In front of you stands a box with cards, one for each word. If you hear "cat", you look for the card and make one more mark on it. If there is none, you write a new one. At the end, you put the cards into the order that somebody asks for.

**Where this breaks down:** a person finds a card in an alphabetical box quickly. Your program goes through all cards from the front, for each single word. With 1000 cards, that is fine. For a whole library, it would take too long. [Part 14](14-07-hash-table.md) shows how to find a card in one step.
:::

### Step by step

1. **Only counting.** Lines, words and characters, without any table. Compare your lines and words with the tool `wc` ("word count"): `wc -lw < cat.txt` prints both numbers. For `cat.txt`, they must be the same. For other texts, there may be small differences, because `wc` has other rules: it counts only the `\n`, and only spaces and line ends separate words.
2. **Collecting a word.** Print each finished word on a line of its own. Is the last word there, if the text ends without a new line?
3. **The table.** Put the two arrays and `used` at the top of the file, with `static`, so that all functions can use them. `size_t find_word(const char *word)` hands back the row of a word, or `used` if it is not there. `void enter_word(const char *word)` uses it. For testing, call `enter_word` a few times at the start of `main`, check the table with `assert`, and delete these lines later.
4. **The list with `-a`.** `print_rows` prints the table, but at most as many rows as its parameter `limit` says. You will need that for `-t`. First without sorting, and then with it.
5. **The order as a function pointer.** `print_rows` gets the rule as a parameter: `by_name` or `by_count`.
6. **The options.** For the number, copy the function `parse_int` from [Safe input](06-13-safe-input.md) into your file. It checks whether a text is a whole number in a certain range.
7. **The limits.** What happens with word number 1001, and with a word of 100 letters? Test it with `MAX_WORDS = 3`.

::: tip stdout for results, stderr for messages
Print the *results* with `printf`, and everything else (warnings, help) with `fprintf(stderr, ...)`. Then `./ex1 -a < text > list.txt` contains only the list, and the messages still appear on the screen. That is what makes a tool combinable. For the same reason, it does not greet, does not ask any question, and does not print a frame.
:::

::: project 1 The word counter
Write the tool. Save it as `my-work/06-99/ex1.c`, and check it with `python3 ../../tools/try.py 06-99 1`. Compile it with all warnings and the sanitizers, and also give it things that are not texts, for example itself: `./ex1 < ex1`. The numbers make no sense then, but it must not crash, and the sanitizers must not report anything.

::: hint
The state of the reading consists of four things: the word so far, its length, whether the word is already full, and which character was the last one. (If the last one of all is no `\n`, one more line counts.) A function `bool belongs_to_word(int c)` hides the rule.
:::

::: hint
`isalnum((unsigned char)c) || c == '\'' || c >= 128`. `getchar` hands back the bytes from 0 to 255 as positive numbers, so the comparison with 128 works. For the small letters, use `tolower`.
:::

::: hint
The type for the rule of sorting could be `typedef bool (*Before)(size_t a, size_t b);` with the numbers of two rows. `by_name` compares the words in these two rows, and `by_count` the counts. Both can do that because the table is `static` at the top of the file. This tool has only one table, so that is acceptable here.
:::

::: hint
If a word is too long, go on counting its characters, but do not store them any more. When the 32nd byte of a word arrives, there is no room for it. Set a `bool full` at this moment, and store nothing more until the next word begins.
:::

::: hint
The last stored character must not be cut in the middle, as in [Unicode and UTF-8](06-14-unicode-and-utf-8.md). So look at the 32nd byte before you throw it away. Is it a continuation? Then the stored part ends with half a character. Remove this half: go back over the stored continuations, and then remove the first byte of the character as well.
:::

::: solution
```c file=ex1.c input="The cat saw the dog.\nThe dog saw the cat, too.\n"
#include <assert.h>
#include <ctype.h>
#include <errno.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { MAX_WORDS = 1000, WIDTH = 32 };

/* The table: words[i] has occurred counts[i] times. */
static char words[MAX_WORDS][WIDTH];
static int counts[MAX_WORDS];
static size_t used = 0;
static bool overflow = false;

typedef bool (*Before)(size_t a, size_t b);

/* ---- decisions ---- */

static bool belongs_to_word(int c)
{
    return isalnum(c) || c == '\'' || c >= 128;
}

static bool is_continuation(int c)
{
    return (c & 0xC0) == 0x80;
}

static bool by_name(size_t a, size_t b)
{
    return strcmp(words[a], words[b]) < 0;
}

static bool by_count(size_t a, size_t b)
{
    return counts[a] != counts[b] ? counts[a] > counts[b] : by_name(a, b);
}

/* Is text a whole number from low to high, and nothing else? */
static bool parse_int(const char *text, int low, int high, int *result)
{
    char *end = NULL;

    errno = 0;
    long n = strtol(text, &end, 10);

    if (end == text || *end != '\0' || errno == ERANGE || n < low || n > high) {
        return false;
    }
    *result = (int)n;
    return true;
}

/* ---- the table ---- */

static void enter_word(const char *word)
{
    size_t i = 0;

    while (i < used && strcmp(words[i], word) != 0) {
        i++;
    }
    if (i == used) {
        if (used == MAX_WORDS) {
            overflow = true;
            return;
        }
        strcpy(words[i], word);    /* fits: word comes from an array of WIDTH */
        used++;
    }
    counts[i]++;
}

/* Fills order with the rows of the table, sorted by the rule. */
static void sort_rows(size_t order[], Before before)
{
    for (size_t i = 0; i < used; i++) {
        size_t place = i;

        while (place > 0 && before(i, order[place - 1])) {
            order[place] = order[place - 1];
            place--;
        }
        order[place] = i;
    }
}

static void print_rows(Before before, size_t limit)
{
    size_t order[MAX_WORDS] = {0};

    sort_rows(order, before);
    for (size_t i = 0; i < used && i < limit; i++) {
        printf("%5d %s\n", counts[order[i]], words[order[i]]);
    }
}

/* ---- reading ---- */

static void read_text(long *lines, long *word_count, long *characters)
{
    char word[WIDTH] = "";
    size_t length = 0;      /* stored bytes of the current word */
    bool full = false;      /* the current word is longer than WIDTH - 1 */
    int last = '\n';
    int c = getchar();

    while (c != EOF) {
        *characters += is_continuation(c) ? 0 : 1;
        *lines += c == '\n' ? 1 : 0;

        if (belongs_to_word(c)) {
            if (!full && length == WIDTH - 1) {
                full = true;
                if (is_continuation(c)) {
                    /* do not keep half a character */
                    while (length > 0 && is_continuation((unsigned char)word[length - 1])) {
                        length--;
                    }
                    length -= length > 0 ? 1 : 0;
                }
            }
            if (!full) {
                word[length] = (char)tolower(c);
                length++;
            }
        } else if (length > 0) {
            word[length] = '\0';
            enter_word(word);
            *word_count += 1;
            length = 0;
            full = false;
        }
        last = c;
        c = getchar();
    }
    if (length > 0) {
        word[length] = '\0';
        enter_word(word);
        *word_count += 1;
    }
    *lines += last != '\n' ? 1 : 0;
}

int main(int argc, char *argv[])
{
    int top = 0;
    bool all = false;
    long lines = 0;
    long word_count = 0;
    long characters = 0;

    if (argc == 3 && strcmp(argv[1], "-t") == 0 && parse_int(argv[2], 1, MAX_WORDS, &top)) {
        /* top has been set */
    } else if (argc == 2 && strcmp(argv[1], "-a") == 0) {
        all = true;
    } else if (argc > 1) {
        fprintf(stderr, "Usage: words [-a | -t NUMBER] < text\n"
                        "  -a         list all words\n"
                        "  -t NUMBER  list the most frequent words (1 to %d)\n", MAX_WORDS);
        return 1;
    }

    read_text(&lines, &word_count, &characters);
    printf("lines %ld\nwords %ld\ncharacters %ld\n", lines, word_count, characters);

    if (all) {
        print_rows(by_name, used);
    } else if (top > 0) {
        print_rows(by_count, (size_t)top);
    }
    if (overflow) {
        fprintf(stderr, "Only the first %d different words were listed.\n", MAX_WORDS);
    }
    return 0;
}
```

```output for=ex1.c
The cat saw the dog.
The dog saw the cat, too.
lines 2
words 11
characters 47
```

```output for=ex1.c args="-t 3" input="The cat saw the dog.\nThe dog saw the cat, too.\n"
The cat saw the dog.
The dog saw the cat, too.
lines 2
words 11
characters 47
    4 the
    2 cat
    2 dog
```

```output for=ex1.c args="-a" input="Don't call Zoë. ZOE, don't!"
Don't call Zoë. ZOE, don't!
lines 1
words 5
characters 28
    1 call
    2 don't
    1 zoe
    1 zoë
```

```output for=ex1.c args="-a" input=""
lines 0
words 0
characters 0
```

```output for=ex1.c args="-t 0" input="" exit=1
Usage: words [-a | -t NUMBER] < text
  -a         list all words
  -t NUMBER  list the most frequent words (1 to 1000)
```

```output for=ex1.c args="-a" input="Donaudampfschifffahrtsgesellschaft aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaëb x\n"
Donaudampfschifffahrtsgesellschaft aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaëb x
lines 1
words 3
characters 70
    1 aaaaaaaaaaaaaaaaaaaaaaaaaaaaaa
    1 donaudampfschifffahrtsgesellsch
    1 x
```
:::
:::

### Look at what you have used

| From the chapter | In the tool |
|---|---|
| out parameters | `read_text(&lines, &word_count, &characters)` in the solution |
| pointers to pointers | `argv` |
| function pointers | `by_name` and `by_count` for `print_rows` |
| string functions | `strcmp`, and `strcpy` with a checked size |
| safe input | `parse_int`, and `getchar` with an `int` |
| UTF-8 | counting characters, and cutting without damage |

And one more thing is visible: functions such as `belongs_to_word` and `by_count` only decide something. They stand at the top, and do not know anything about reading and printing. It is the same division as in the thermostat.

::: in-firmware Is a card box the right thing for a chip?
The table takes 1000 x 32 bytes, plus 4000 for the numbers, plus 8000 for the order: 44 KB. On a PC, that is nothing. Many small chips have less memory than that *altogether*. There, one would ask first: do I need the words, or only their number? For counting alone, a few bytes are enough, no matter whether the text has one page or a million. Such programs, which look at each piece of data only once and then forget it, are called *streaming*. In firmware, it is the normal way to work.
:::

### Make it yours

- **Several files.** Your tool cannot open files itself. For that, you need [Part 9](09-16-reading-and-writing-files.md). But the program `cat` in the terminal prints several files one after the other, and with `|`, your tool gets them all: `cat a.txt b.txt | ./ex1`, with two texts of your own.
- **Leave out boring words.** With an additional option `-s` in front of `-a` or `-t`, words such as "the", "a" and "and" do not appear in the list. A table `static const char *const` is the right place for them.
- **Long words.** With `-l 8` in the same place, list only words with at least 8 characters. Characters, not bytes!

## One more repair [Core]

::: exercise 2 The broken phone book
This program looks up a number by the beginning of a name. It should print:

```
Berta 5552
Bob 5553
nobody with X
```

It has six mistakes from all over Part 6. Save it as `my-work/06-99/ex2.c`, compile it with all warnings, and use the sanitizers. Check it with `python3 ../../tools/try.py 06-99 2`.

```c file=ex2-starter.c starter
#include <stdio.h>
#include <string.h>

typedef void (*Action)(const char *name, const char *number);

void show(const char *name, const char *number)
{
    printf("%s %s\n", name, number);
}

/* An entry looks like this: "Bob:5553" */
void split(const char *entry, char *name, size_t size, char *number)
{
    const char *colon = strchr(entry, ':');

    strncpy(name, entry, sizeof name);
    number = colon + 1;
}

int find_all(const char *book[], size_t count, const char *start, Action action)
{
    int found = 0;

    for (size_t i = 0; i < count; i++) {
        char name[16];
        const char *number = "";

        split(book[i], name, sizeof name, number);
        if (strncmp(name, start, sizeof start)) {
            action(name, number);
            found++;
        }
    }
    return found;
}

int main(void)
{
    const char *book[] = {"Ada:5551", "Berta:5552", "Bob:5553"};

    find_all(book, sizeof book, "B", show);
    if (find_all(book, 3, "X", show) == 0) {
        printf("nobody with X\n");
    }
    return 0;
}
```

::: hint
Begin with `split`. It should hand back the address of the number to the caller. How many stars does this need? And how many letters does the name have, if you know the place of the colon?
:::

::: hint
Three of the mistakes contain the word `sizeof`. And what does `strncmp` hand back if the beginnings are equal?
:::

::: solution
```c file=ex2.c
#include <stdio.h>
#include <string.h>

typedef void (*Action)(const char *name, const char *number);

void show(const char *name, const char *number)
{
    printf("%s %s\n", name, number);
}

/* An entry looks like this: "Bob:5553" */
void split(const char *entry, char *name, size_t size, const char **number)
{
    const char *colon = strchr(entry, ':');

    if (colon == NULL) {
        snprintf(name, size, "%s", entry);
        *number = "";
        return;
    }
    snprintf(name, size, "%.*s", (int)(colon - entry), entry);
    *number = colon + 1;
}

int find_all(const char *book[], size_t count, const char *start, Action action)
{
    int found = 0;

    for (size_t i = 0; i < count; i++) {
        char name[16] = "";
        const char *number = "";

        split(book[i], name, sizeof name, &number);
        if (strncmp(name, start, strlen(start)) == 0) {
            action(name, number);
            found++;
        }
    }
    return found;
}

int main(void)
{
    const char *book[] = {"Ada:5551", "Berta:5552", "Bob:5553"};

    find_all(book, sizeof book / sizeof book[0], "B", show);
    if (find_all(book, 3, "X", show) == 0) {
        printf("nobody with X\n");
    }
    return 0;
}
```

```output for=ex2.c
Berta 5552
Bob 5553
nobody with X
```

The six mistakes: `sizeof name` of a pointer, `strncpy` in place of a copy up to the colon, the result in `number` that never reached the caller, `sizeof start`, the missing `== 0`, and the number of bytes in place of the number of elements. In addition, nobody had thought of an entry without a colon.
:::
:::

::: mistake A tool that talks too much
Many first tools print `Welcome to WordCounter 1.0!`, ask `Do you want to continue (y/n)?`, and end with `Done. Press Enter.`

**Why that is a mistake:** you can use such a program only by hand. In a chain with others, the greeting gets into the data, and the question waits for ever.

**How to avoid it:** a tool that works well with others prints exactly its result, and nothing if there is nothing. For success, there is the exit status 0.
:::

## Mixed quiz [Core]

These questions come from Parts 1 to 6.

```quiz
Q: `int a = 1; int *p = &a; int **q = &p; **q = 5;` What does `a` contain?
- [ ] 1 :: `**q` is `a` itself, and not a copy.
- [x] 5 :: Yes. Two stars, two arrows: from `q` to `p`, and from `p` to `a`.
- [ ] An address :: With `*q = ...`, an address would be stored, but in `p`.
why: Each star follows one arrow.

Q: A function has the parameter `const char *text`. Which line is allowed in it?
- [ ] `text[0] = 'A';` :: The characters are protected.
- [ ] `strcpy(text, "A");` :: This also writes to the characters.
- [x] `text++;` :: Yes. The pointer may walk. Only the characters are protected.
why: In front of the star, `const` protects the target.

Q: What does `sizeof list` give in `void f(int list[50])` on a 64-bit PC?
- [x] 8 :: Yes. A parameter is always a pointer.
- [ ] 200 :: It would be so where the array was declared.
- [ ] 50 :: `sizeof` never counts elements.
why: Hand over the length as well.

Q: `snprintf(s, 6, "%s", "Pointer")` hands back 7. What is in `s`?
- [ ] "Pointe" :: This would be 6 letters without room for the end mark.
- [x] "Point" :: Yes, 5 letters and the end mark. 7 would have been needed.
- [ ] Nothing, because it does not fit :: `snprintf` writes what fits.
why: The result is what would have been needed, and not what was written.

Q: You move part of an array by two places within the same array. Which function?
- [ ] `memcpy` :: The areas overlap, so the behaviour would be undefined.
- [ ] `strcpy` :: It is only for texts, and it does not allow overlapping either.
- [x] `memmove` :: Yes.
why: The same array means `memmove`.

Q: `double x = 0.1 * 3; if (x == 0.3)`. What do you expect?
- [ ] True, since 0.1 * 3 is 0.3 :: In mathematics, yes.
- [x] False :: Yes. Both sides are rounded differently.
- [ ] An error from the compiler :: The comparison is allowed. It is only seldom a good idea.
why: Compare calculated values with a tolerance.

Q: How do you hand over the function `by_name` to `sort`?
- [ ] `sort(list, n, by_name())` :: This would call it, and hand over the result.
- [x] `sort(list, n, by_name)` :: Yes, without round brackets.
- [ ] `sort(list, n, "by_name")` :: This is a text.
why: The name alone is the address of the function.

Q: `strtol("12a", &end, 10)` was called. How do you recognise that the text was not only a number?
- [ ] The result is 0 :: It is 12.
- [ ] `end` is `NULL` :: `end` always gets an address.
- [x] `*end` is not the end mark :: Yes. It is the `a`.
why: `end` points to the first character that was not used.

Q: A loop goes through an array with `for (size_t i = n - 1; i >= 0; i--)`. What is wrong?
- [x] `i >= 0` is always true, because a `size_t` never becomes negative :: Yes. After 0 comes a gigantic number.
- [ ] It leaves out the element 0 :: It reaches it, but it does not stop there.
- [ ] Nothing :: It works for an `int`, but not for an unsigned type.
why: Backwards with an unsigned counter: `for (size_t i = n; i > 0; i--)`, and use `i - 1`.

Q: Why does a good tool print its error messages to `stderr`?
- [ ] Because they appear in red there :: This depends on the terminal, and normally, they do not.
- [ ] Because `stdout` is too slow :: The speed plays no role.
- [x] So that they do not get mixed up with the results if the output goes into a file or another program :: Yes.
why: Two separate channels, one for data and one for people.
```

## Summary [Core]

::: summary
- A command-line tool reads from the standard input, prints its result, and says nothing else.
- Messages for people go to `stderr`. The exit status says whether it worked.
- Reading character by character works for texts of any size. You only remember the state.
- Two arrays with the same index form a table. For sorting, you exchange only the numbers of the rows.
- With a function pointer, one list can be printed in several orders.

| Building block | Where it is in the tool |
|---|---|
| options | `strcmp(argv[1], "-t") == 0`, after checking `argc` |
| reading until the end | `while (c != EOF)` with an `int c` |
| table without duplicates | `enter_word`: search first, then add |
| order as a function | `typedef bool (*Before)(size_t a, size_t b);` |
| limits that are reported | a `bool` that remembers that the table was full, and a message on `stderr` |
:::

1000 words, 31 bytes each: your tool has fixed limits, because you must decide in advance how large the arrays are. A real program should be able to say *while it is running*: "I need more memory now." In Part 7, you get exactly that. And with it, the responsibility to give it back.
