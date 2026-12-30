# String functions

For seven years, the players of the game *GTA Online* had to wait for up to six minutes until they were in the game. Everyone complained, and nobody knew why it took so long. In February 2021, a player with the name t0st lost patience. Without the source code, t0st could only examine the running program from outside. What did it do during these minutes?

It read a list of 63,000 things that one can buy in the game. The list was one single text of 10 megabytes, so about ten million characters. The program read it value by value (a name, a price, and so on), with the library function `sscanf`. It works like `scanf`, but it reads from a text. What the programmers of the game probably did not know: before this function reads one value, it first measures how long the *rest* of the text is:

```layers alt="For the first value, about 10 million characters are counted, and only a few are read. For the second one, again nearly 10 million. The same for the third one, and so on, many thousands of times."
Value | characters counted | characters really needed
the first one | about 10 million | a few
the second one | nearly 10 million | a few
the third one | nearly 10 million | a few
... | many thousands of times | 
```

t0st wrote a small additional program that changed the running game in memory. The length was now measured only once and then remembered. A second slow place, which searched a long list again and again, was changed as well. With both changes, the waiting time became about 70 per cent shorter: under two minutes in place of six. The makers of the game confirmed the discovery and paid t0st 10,000 dollars.

The function that counted the characters is called `strlen`. It is the simplest one in this chapter. You have written it yourself, and so you know what is important about it: *it goes through the whole text each time.*

::: goals
- Use the most important string functions of the library
- Say for each of them what it does *not* check
- Avoid the trap in `strncpy`
- Test characters with `ctype.h`, without mistakes
:::

## The header string.h [Core]

All functions of this chapter need `#include <string.h>`. You have already built several of them [by hand](05-06-strings-by-hand.md). So here are your old friends under their official names:

| Your version | Library | Does |
|---|---|---|
| `text_length(s)` | `strlen(s)` | number of characters before the end mark |
| `compare_texts(a, b)` | `strcmp(a, b)` | below 0, 0 or above 0 |
| `starts_with(s, "ab")` | `strncmp(s, "ab", 2) == 0` | compares at most 2 characters |
| `find_char(s, c)` | `strchr(s, c)` | address of the first `c`, or `NULL` |
| | `strrchr(s, c)` | address of the *last* `c`, or `NULL` |
| | `strstr(s, "word")` | address of the first place with this text, or `NULL` |
| copy without a limit | `strcpy(to, from)` | copies, and trusts that there is room |
| append without a limit | `strcat(to, more)` | appends, and trusts that there is room |

```c file=tour.c
#include <stdio.h>
#include <string.h>

int main(void)
{
    const char *path = "/home/ada/notes.txt";

    printf("length: %zu\n", strlen(path));
    printf("equal: %d\n", strcmp("cat", "cat") == 0);
    printf("starts with /home: %d\n", strncmp(path, "/home", 5) == 0);

    const char *slash = strrchr(path, '/');
    const char *dot = strrchr(path, '.');

    if (slash != NULL && dot != NULL) {
        printf("file: %s\n", slash + 1);
        printf("ending: %s\n", dot);
    }
    if (strstr(path, "ada") != NULL) {
        printf("this one belongs to ada\n");
    }
    return 0;
}
```

```output for=tour.c
length: 19
equal: 1
starts with /home: 1
file: notes.txt
ending: .txt
this one belongs to ada
```

`strchr`, `strrchr` and `strstr` copy nothing. They hand back an address *in the same text*. From there on, you can go on reading, as with `slash + 1`. And they hand back `NULL` if nothing was found. So before each use, there is a check.

### Three rules for all of them

1. Every text must have an **end mark**. Without one, all these functions run beyond the end.
2. None of them may get `NULL`. `strlen(NULL)` is undefined behaviour, and not 0.
3. If a function writes, the target must have **enough room**. *You* are responsible for that. The functions of this chapter do not check it, and they cannot, because they get only an address.

::: mental-model Workers who never ask
The string functions are like workers who do exactly what you say, very fast and without asking. "Carry everything from here over there!" They carry. They do not look whether there is room. If the shelf is full, they go on in the neighbour's room.

**Where this breaks down:** real workers would come back at some time and say that something is wrong. `strcpy` does not say anything, and it does not even have a way to do so.
:::

```quiz
Q: What does `strstr("bookkeeper", "keep")` hand back?
- [x] The address of the k at place 4, so from there one reads "keeper" :: Yes. If you subtract the start, you get the 4.
- [ ] 4, because the word begins there :: It hands back an address, and not a number.
- [ ] `true` :: As a condition, it works like this, but the result is an address.
why: From the address, you get everything else: the place, the rest of the text, and "not found" as `NULL`.
```

## Copying: strcpy, and the trap in strncpy [Core]

`strcpy(to, from)` is right if you *know* that there is room, for example because you have just checked it:

```c file=checked.c
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

bool copy_text(char *to, size_t size, const char *from)
{
    if (strlen(from) >= size) {
        return false;
    }
    strcpy(to, from);
    return true;
}

int main(void)
{
    char name[8] = "";

    printf("%d [%s]\n", copy_text(name, sizeof name, "Ada"), name);
    printf("%d [%s]\n", copy_text(name, sizeof name, "Christopher"), name);
    return 0;
}
```

```output for=checked.c
1 [Ada]
0 [Ada]
```

(This `copy_text` refuses a text that is too long. The one from Part 5 cut it off. Both are good, as long as a comment above the function says what it does. In the `printf`, `name` is only an address. The letters are read when `printf` runs, and by then, `copy_text` has finished.)

And if you do not check:

```c file=overflow.c broken exit=any
#include <stdio.h>
#include <string.h>

int main(void)
{
    char name[8] = "";

    strcpy(name, "Christopher");
    printf("%s\n", name);
    return 0;
}
```

```output for=overflow.c tool=sanitizer match="stack-buffer-overflow" lines=2-3
[...]
==141665==ERROR: AddressSanitizer: stack-buffer-overflow on address 0x7364eb0f0028 at pc 0x7764ee328d2d bp 0x7ffcce12aac0 sp 0x7ffcce12a268
WRITE of size 12 at 0x7364eb0f0028 thread T0
[...]
```

```output for=overflow.c tool=compiler
overflow.c: In function ‘main’:
overflow.c:8:5: warning: ‘__builtin_memcpy’ writing 12 bytes into a region of size 8 overflows the destination [-Wstringop-overflow=]
    8 |     strcpy(name, "Christopher");
      |     ^~~~~~~~~~~~~~~~~~~~~~~~~~~
overflow.c:6:10: note: destination object ‘name’ of size 8
    6 |     char name[8] = "";
      |          ^~~~
```

GCC sees it here, because it knows both lengths. (It speaks of `memcpy`, a function of the next chapter, because it has replaced `strcpy` by it. For a text of known length, that is faster. `__builtin_` only means that GCC knows this function itself.) If the text came from a user, GCC could not know its length, and there would be no warning. Only the sanitizer would notice it, when the program runs.

There is a function `strncpy(to, from, n)`. It writes exactly `n` characters into `to`: first those of `from`, and if they are fewer than `n`, zeros up to the end. So if the text has fewer than `n` characters, everything is fine. Its name sounds like "strcpy, but safe". **It is not.** Look at what it does with a text that has `n` characters or more:

```c file=strncpy.c broken
#include <stdio.h>
#include <string.h>

int main(void)
{
    char name[8] = "";

    strncpy(name, "Christopher", sizeof name);
    printf("last byte: %d\n", name[sizeof name - 1]);
    return 0;
}
```

```output for=strncpy.c
last byte: 112
```

```output for=strncpy.c tool=compiler
strncpy.c: In function ‘main’:
strncpy.c:8:5: warning: ‘strncpy’ output truncated copying 8 bytes from a string of length 11 [-Wstringop-truncation]
    8 |     strncpy(name, "Christopher", sizeof name);
      |     ^~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
```

("Output truncated" means that the result has been cut off.) The last byte is not 0 but 112, the letter `p`. **There is no end mark.** Compare it with a short text such as "Ada":

```layers alt="The eight places of name, for two different texts. With Ada: A, d, a and five zeros. With Christopher: C, h, r, i, s, t, o, p, and no zero."
Place | 0 | 1 | 2 | 3 | 4 | 5 | 6 | 7
from "Ada" | A | d | a | \0 | \0 | \0 | \0 | \0
from "Christopher" | C | h | r | i | s | t | o | p
```

In the second case, `name` is not a string any more, and the next `printf("%s", name)` would run beyond the end.

`strncpy` was made for something else: for files in which, for example, each name gets exactly 14 bytes. Whoever reads such a file knows the 14, so a name with 14 letters needs no end mark. For copying strings, use your `copy_text`, or later `snprintf`, which always sets an end mark. It comes in [the next but one chapter](06-12-building-and-splitting-strings.md).

```flow alt="A text should be copied. Do I know its length and have I checked that it fits? If yes, strcpy is fine. If not, use copy_text or snprintf, which know the size."
You want to copy a text -> Have you checked that it fits, with its end mark? -yes-> `strcpy(to, from)` is fine [good]
Have you checked that it fits, with its end mark? -no-> Use a function that knows the size: your `copy_text`, or `snprintf`
```

## Appending: strcat, and why it gets slow [Core]

`strcat(to, more)` looks for the end of the text in `to` and copies `more` there. The array must be large enough for both together, plus the end mark.

```c file=append.c
#include <stdio.h>
#include <string.h>

int main(void)
{
    char line[32] = "";
    const char *parts[] = {"red", "green", "blue"};

    for (size_t i = 0; i < 3; i++) {
        /* + 2: one for the ; and one for the end mark */
        if (strlen(line) + strlen(parts[i]) + 2 <= sizeof line) {
            strcat(line, parts[i]);
            strcat(line, ";");
        }
    }
    printf("%s\n", line);
    return 0;
}
```

```output for=append.c
red;green;blue;
```

Now think of the story at the beginning. *In order to find the end, `strcat` must go through the whole text, each time.* With three words, nobody notices. If you build a text out of 100,000 parts, it goes through 1 part, then 2, then 3, and so on, up to 100,000. Together, that is about 5,000,000,000 parts. If you did not have to search for the end, it would be only 100,000.

The remedy: remember yourself where the end is. In this program, `used` is the number of characters that are already in `line`. So `line + used` is the address of the end mark, and there, `strcpy` puts the next part, with a new end mark behind it. (The `;` is left out here, to keep it short.)

```c file=remember-end.c
#include <stdio.h>
#include <string.h>

int main(void)
{
    char line[32] = "";
    size_t used = 0;
    const char *parts[] = {"red", "green", "blue"};

    for (size_t i = 0; i < 3; i++) {
        size_t length = strlen(parts[i]);

        if (used + length < sizeof line) {
            strcpy(line + used, parts[i]);
            used += length;
        }
    }
    printf("%s (%zu)\n", line, used);
    return 0;
}
```

```output for=remember-end.c
redgreenblue (12)
```

The same goes for `strlen` in the head of a loop: `for (i = 0; i < strlen(s); i++)` measures in each iteration. Measure once *before* the loop, or do without the length: `for (i = 0; s[i] != '\0'; i++)`.

## Testing characters: ctype.h [Core]

Is this a digit? A letter? A space? For such questions, there is the header `ctype.h`:

| Function | True for |
|---|---|
| `isdigit(c)` | `0` to `9` |
| `isalpha(c)` | letters |
| `isalnum(c)` | letters and digits |
| `isspace(c)` | space, tab, new line and a few more |
| `isupper(c)`, `islower(c)` | capital letters, small letters |
| `ispunct(c)` | punctuation and signs |
| `toupper(c)`, `tolower(c)` | *change* a letter, and leave everything else as it is |

```c file=ctype.c
#include <ctype.h>
#include <stdio.h>

int main(void)
{
    const char *text = "Room 42, 3rd floor!";
    int digits = 0;
    int letters = 0;

    for (const char *p = text; *p != '\0'; p++) {
        unsigned char c = (unsigned char)*p;

        if (isdigit(c)) {
            digits++;
        } else if (isalpha(c)) {
            letters++;
        }
        printf("%c", toupper(c));
    }
    printf("\n%d digits, %d letters\n", digits, letters);
    return 0;
}
```

```output for=ctype.c
ROOM 42, 3RD FLOOR!
3 digits, 11 letters
```

Why the detour through `unsigned char`? These functions expect a number from 0 to 255. (Or `EOF`, a special negative number that means "the input has ended". It comes in [Safe input](06-13-safe-input.md).) A `char` can be negative. The first byte of an `é`, for example, is stored as -61. Then the behaviour is undefined: many libraries use the number as an index into a table, and with -61, they look in front of its beginning. So make it a habit: **before each function from `ctype.h`, convert to `unsigned char`.**

The functions that begin with `is` hand back 0 for "no" and *any other number* for "yes". So never write `== 1` or `== true`.

::: in-firmware Without the library
On a very small chip, one looks twice at what one uses. `strlen` and `strcmp` need only a few bytes. `isalpha` may bring along a table of 256 bytes. And commands that come in over a wire are sometimes not strings at all: they may contain zeros in the middle. Where they end is said by a length at the beginning, or by a special byte. Then `strlen` gives a wrong answer, and one needs the functions of [the next chapter](06-11-memory-functions.md).
:::

## Mistakes everyone makes [Core]

::: mistake strcmp as a truth value
```c file=strcmp-if.c broken
#include <stdio.h>
#include <string.h>

int main(void)
{
    const char *answer = "yes";

    if (strcmp(answer, "yes")) {
        printf("Agreed.\n");
    } else {
        printf("Not agreed.\n");
    }
    return 0;
}
```

```output for=strcmp-if.c
Not agreed.
```

**What you see:** the opposite of what is right.

**Why:** 0 means "no difference". As a condition, 0 is false.

**Fixed:** `if (strcmp(answer, "yes") == 0)`

**How to avoid it:** always write the comparison with 0. Read `strcmp(a, b) == 0` as "a equals b", and `strcmp(a, b) < 0` as "a comes before b".
:::

::: mistake Using the result without a check
```c file=no-check.c broken exit=SIGSEGV
#include <stdio.h>
#include <string.h>

int main(void)
{
    const char *mail = "ada at example.org";
    const char *at = strchr(mail, '@');

    printf("looking...\n");
    printf("%c\n", *(at + 1));
    return 0;
}
```

```output for=no-check.c exit=SIGSEGV
looking...
```

**What you see:** a crash, because this address contains no `@`. In a real program, it would come from a user, and it would crash only sometimes.

**Why:** `strchr` has handed back `NULL`.

**Fixed:** directly below the call, `if (at == NULL) { printf("No @ found.\n"); return 1; }`. The `return` is important, so that the program does not go on with the `NULL`.

**How to avoid it:** call and check belong together, like opening and closing a door.
:::

Some shorter ones:

- **Forgetting the place for the end mark.** `strlen("Rome")` is 4, but the array needs 5.
- **`sizeof` in place of `strlen`, or the other way round.** For the room in an array, `sizeof`. For the text in it, `strlen`.
- **`strcpy(s + 1, s)`.** Source and target overlap, and this is undefined. For that, there is `memmove`, in the next chapter.
- **`strlen(s) - 1` with an empty text.** The result is unsigned, so it becomes a gigantic number.
- **`strcat` into an array without a first value.** There is no end mark in it that could be found. Begin with `char line[32] = "";`.

::: wondering
**Why are there functions in the library that are so dangerous?** They come from the 1970s. Programs were small, input came from colleagues, and memory was expensive. Later, one could not remove them any more, because too many programs were using them.

**Are they faster than mine?** Very much so. `strlen` and `strcmp` look at 16 or 32 characters at once in modern libraries. So use them, once you know what they do.

**Does `strcmp` sort words correctly?** Only for English, and only if you do not mix capital and small letters. In German, `ä` belongs next to `a`, and in Swedish at the end. For that, there is `strcoll`, which follows the settings of the country. ([Part 10](10-09-locale-and-wide-text.md))
:::

::: tip Read the manual page
In the terminal, `man strchr` shows you the official description. Look for three things: what is the *return value*, also in case of failure? What does it say under *BUGS* or *CAVEATS*? And which `#include` do you need? For the functions of this chapter, these pages are short and really worth reading. (With `q`, you leave them.)
:::

## A few more helpers [Deeper]

| Function | Does |
|---|---|
| `strspn(s, "0123456789")` | how many characters at the start come only from this set? |
| `strcspn(s, ";,\n")` | how many characters until the first one from this set? |
| `strpbrk(s, ";,")` | address of the first character from this set, or `NULL` |
| `strncat(to, more, n)` | appends at most `n` characters, and then *always* sets an end mark |

`strcspn` is especially useful. It never hands back an error: if no character from the set occurs, it gives the length of the text. So this line removes a new line at the end of a text, if there is one, and otherwise writes a 0 where there already is one:

```c file=cut-newline.c
#include <stdio.h>
#include <string.h>

int main(void)
{
    char with[] = "hello\n";
    char without[] = "hello";

    with[strcspn(with, "\n")] = '\0';
    without[strcspn(without, "\n")] = '\0';
    printf("[%s] [%s]\n", with, without);
    return 0;
}
```

```output for=cut-newline.c
[hello] [hello]
```

You will need exactly this line in [Safe input](06-13-safe-input.md).

Watch out with `strncat`: `n` is the number of characters that may be *added*, and not the size of the array. If `to` is an array, the right call is `strncat(to, more, sizeof to - strlen(to) - 1)`. Because of that, hardly anybody uses it.

## The exact rules [Expert]

- For all functions with a target (`strcpy`, `strcat`, `strncpy`), the behaviour is undefined if source and target overlap. In the prototypes, you see the word `restrict` for this. The next chapter explains it.
- `strcmp` compares as `unsigned char`. Only the sign of the result is fixed.
- `strchr(s, '\0')` is allowed, and hands back the address of the end mark.
- `strstr(s, "")` hands back `s`.
- In C17, `strchr`, `strrchr`, `strstr` and `strpbrk` get a `const char *` and hand back a `char *`. In C23, the result has a `const` if the argument has one.
- `strlcpy` and `strlcat`, which know the size of the target and always set an end mark, have been in the C library of Linux (glibc) since version 2.38, and in the rules for Unix systems (POSIX) since 2024. They are not part of standard C.
- The functions in `ctype.h` depend on the *locale*, the settings for language and country. If a program does not change anything, only the ASCII letters are letters. `isdigit` is true for `0` to `9` everywhere.
- Compilers know these functions. `strlen("Rome")` is already calculated when compiling. That is why your own function must not be called `strlen`: all names that begin with `str` and a small letter are reserved.

## Exercises [Core]

Save your answers in `my-work/06-10/`, and check them from there with
`python3 ../../tools/try.py 06-10 1`.

::: exercise 1 Predict, then change
What does this program print?

```c file=ex1-start.c
#include <stdio.h>
#include <string.h>

int main(void)
{
    char word[20] = "photo";

    strcat(word, "graph");
    printf("%zu %zu\n", strlen(word), sizeof word);
    printf("%s\n", strchr(word, 'o'));
    printf("%s\n", strrchr(word, 'o') + 1);
    printf("%d\n", strcmp(word, "photos") < 0);
    printf("%d\n", strstr(word, "tog") == word + 3);
    return 0;
}
```

```output for=ex1-start.c predict
10 20
otograph
graph
1
1
```

Save it as `ex1.c`, and change only the text in `strcat`, so that the second line is `otosynthesis` and the third one `synthesis`.

::: hint
Where does "g" come in the alphabet, compared with "s"?
:::

::: hint
`strrchr` looks for the *last* `o`. In the new word, there must be no further `o` behind it.
:::

::: solution
```c file=ex1.c
#include <stdio.h>
#include <string.h>

int main(void)
{
    char word[20] = "photo";

    strcat(word, "synthesis");
    printf("%zu %zu\n", strlen(word), sizeof word);
    printf("%s\n", strchr(word, 'o'));
    printf("%s\n", strrchr(word, 'o') + 1);
    printf("%d\n", strcmp(word, "photos") < 0);
    printf("%d\n", strstr(word, "tog") == word + 3);
    return 0;
}
```

```output for=ex1.c
14 20
otosynthesis
synthesis
0
0
```
:::
:::

::: exercise 2 Complete the file ending
`has_ending` should say whether a file name has a certain ending. Save the program as `ex2.c`, and complete the function with functions of the library.

```c file=ex2-starter.c starter
#include <assert.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

bool has_ending(const char *name, const char *ending)
{
    return false;
}

int main(void)
{
    assert(has_ending("hello.c", ".c"));
    assert(!has_ending("hello.cpp", ".c"));
    assert(!has_ending("c", ".c"));
    assert(has_ending("a.tar.gz", ".gz"));
    assert(has_ending(".c.c", ".c"));
    assert(has_ending("anything", ""));
    printf("All tests passed.\n");
    return 0;
}
```

::: hint
You need the two lengths. When is the answer certainly no?
:::

::: hint
Compare the ending with the *rest* of the name, beginning at `name + length_of_name - length_of_ending`. Before that, make sure that this does not become negative.
:::

::: solution
```c file=ex2.c
#include <assert.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

bool has_ending(const char *name, const char *ending)
{
    size_t n = strlen(name);
    size_t e = strlen(ending);

    return n >= e && strcmp(name + n - e, ending) == 0;
}

int main(void)
{
    assert(has_ending("hello.c", ".c"));
    assert(!has_ending("hello.cpp", ".c"));
    assert(!has_ending("c", ".c"));
    assert(has_ending("a.tar.gz", ".gz"));
    assert(has_ending(".c.c", ".c"));
    assert(has_ending("anything", ""));
    printf("All tests passed.\n");
    return 0;
}
```

```output for=ex2.c
All tests passed.
```

`strstr(name, ending)` would be wrong: in "hello.cpp", it finds the `.c` in the middle.
:::
:::

::: exercise 3 Repair the password check
This program reads a password and says whether it is good: at least 8 characters, at least one digit, and it must not contain the word "password". It has three mistakes, and one place that works but should be better. Save it as `ex3.c`. For the input `abc12345`, it prints `good`, and for `password1` it prints `bad`.

```c file=ex3-starter.c starter input="abc12345\n"
#include <ctype.h>
#include <stdio.h>
#include <string.h>

int main(void)
{
    char word[32] = "";
    int digits = 0;

    if (scanf("%32s", word) != 1) {
        return 1;
    }
    for (size_t i = 0; i < sizeof word; i++) {
        if (isdigit((unsigned char)word[i]) == 1) {
            digits++;
        }
    }
    if (strlen(word) >= 8 && digits >= 1 && strstr(word, "password")) {
        printf("good\n");
    } else {
        printf("bad\n");
    }
    return 0;
}
```

::: hint
One mistake is in the reading, one in how a "yes" of `isdigit` is tested, and one in the last condition.
:::

::: hint
`strstr` hands back an address if the word *was* found. And the place that should be better: the loop goes through the whole array and not only through the text. That does no harm here, because the rest is zero, but it is not what is meant.
:::

::: solution
```c file=ex3.c input="abc12345\n"
#include <ctype.h>
#include <stdio.h>
#include <string.h>

int main(void)
{
    char word[32] = "";
    int digits = 0;

    if (scanf("%31s", word) != 1) {
        return 1;
    }
    for (size_t i = 0; word[i] != '\0'; i++) {
        if (isdigit((unsigned char)word[i])) {
            digits++;
        }
    }
    if (strlen(word) >= 8 && digits >= 1 && strstr(word, "password") == NULL) {
        printf("good\n");
    } else {
        printf("bad\n");
    }
    return 0;
}
```

```output for=ex3.c
abc12345
good
```

```output for=ex3.c input="password1\n"
password1
bad
```

```output for=ex3.c input="a1\n"
a1
bad
```
:::
:::

::: exercise 4 From an empty file
Write a program `ex4.c` that takes an e-mail address apart. It reads one word and prints the part in front of the `@` and the part behind it. An address is valid here if it contains exactly one `@`, if there is something in front of it, and if there is a point somewhere behind the `@`, but not directly behind it. (Points in front of the `@` do not matter.)

```
Mail: ada@example.org
user: ada
host: example.org
```

If it is not valid, print `Not valid.` and return 1.

::: hint
Is there exactly one `@`? Then the first and the last one are at the same place.
:::

::: hint
To print the part in front, you need no copy. `%.*s` prints a certain number of characters of a text. It takes two arguments, first the number as an `int`, and then the address: `printf("%.*s", (int)(at - mail), mail)`. For the point, use `strchr` on `at + 1`.
:::

::: solution
```c file=ex4.c input="ada@example.org\n"
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

bool is_valid(const char *mail)
{
    const char *at = strchr(mail, '@');

    if (at == NULL || at == mail || strrchr(mail, '@') != at) {
        return false;
    }

    const char *dot = strchr(at, '.');

    return dot != NULL && dot != at + 1;
}

int main(void)
{
    char mail[64] = "";

    printf("Mail: ");
    if (scanf("%63s", mail) != 1 || !is_valid(mail)) {
        printf("Not valid.\n");
        return 1;
    }

    const char *at = strchr(mail, '@');

    printf("user: %.*s\n", (int)(at - mail), mail);
    printf("host: %s\n", at + 1);
    return 0;
}
```

```output for=ex4.c
Mail: ada@example.org
user: ada
host: example.org
```

```output for=ex4.c input="a@b@c.org\n" exit=1
Mail: a@b@c.org
Not valid.
```

```output for=ex4.c input="@example.org\n" exit=1
Mail: @example.org
Not valid.
```

```output for=ex4.c input="ada@org\n" exit=1
Mail: ada@org
Not valid.
```

The real rules for e-mail addresses are far more complicated. In practice, one checks only roughly, and then sends a message there.
:::
:::

::: challenge 5 Search and replace
Write a function

`bool replace_all(char *to, size_t size, const char *from, const char *old, const char *new_text)`

It copies `from` to `to` and replaces each occurrence of `old` by `new_text`. The new text may be longer or shorter. If the result does not fit, it hands back `false`, and `to` contains an empty text. `old` must not be empty.

Test it with `assert`: with no occurrence, with several, at the start and at the end, with an empty new text, and with an array that is exactly large enough, and one that is one place too small. Then print the result of replacing `cat` by `tiger` in `the cat sat with a cat`:

```
the tiger sat with a tiger
```

::: hint
Repeat: look with `strstr` for the next occurrence. Copy everything before it, then the new text, and go on behind the old one. If there is none left, copy the rest.
:::

::: hint
Remember with `used` how much has already been written, and check before *each* copying whether `used + length < size`. For copying a certain number of characters, write a small helper `append(to, size, &used, text, length)` with a loop of its own that copies `length` characters and then sets an end mark.
:::

::: solution
```c file=ex5.c
#include <assert.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

static bool append(char *to, size_t size, size_t *used, const char *text, size_t length)
{
    if (length >= size - *used) {
        return false;
    }
    for (size_t i = 0; i < length; i++) {
        to[*used + i] = text[i];
    }
    *used += length;
    to[*used] = '\0';
    return true;
}

bool replace_all(char *to, size_t size, const char *from, const char *old, const char *new_text)
{
    size_t used = 0;
    size_t old_length = strlen(old);
    size_t new_length = strlen(new_text);
    bool ok = true;

    assert(size > 0 && old_length > 0);
    to[0] = '\0';

    const char *found = strstr(from, old);

    while (found != NULL && ok) {
        ok = append(to, size, &used, from, (size_t)(found - from))
             && append(to, size, &used, new_text, new_length);
        from = found + old_length;
        found = strstr(from, old);
    }
    ok = ok && append(to, size, &used, from, strlen(from));
    if (!ok) {
        to[0] = '\0';
    }
    return ok;
}

static bool gives(size_t size, const char *from, const char *old, const char *new_text,
                  const char *expected)
{
    char result[64] = "";

    assert(size <= sizeof result);
    return replace_all(result, size, from, old, new_text) && strcmp(result, expected) == 0;
}

int main(void)
{
    char line[64] = "";

    assert(gives(64, "hello", "x", "y", "hello"));
    assert(gives(64, "aXbXc", "X", "--", "a--b--c"));
    assert(gives(64, "XaX", "X", "", "a"));
    assert(gives(64, "aaa", "aa", "b", "ba"));
    assert(gives(4, "abc", "b", "B", "aBc"));
    assert(!gives(3, "abc", "b", "B", "aBc"));
    assert(gives(64, "", "x", "y", ""));

    if (replace_all(line, sizeof line, "the cat sat with a cat", "cat", "tiger")) {
        printf("%s\n", line);
    }
    return 0;
}
```

```output for=ex5.c
the tiger sat with a tiger
```

`append` is a function that you should keep. In [Building and splitting strings](06-12-building-and-splitting-strings.md), you will meet its relative from the library.
:::
:::

## Quiz [Core]

```quiz
Q: How do you ask whether two texts `a` and `b` are equal?
- [ ] `if (a == b)` :: This compares two addresses.
- [ ] `if (strcmp(a, b))` :: This is true if they are *different*.
- [x] `if (strcmp(a, b) == 0)` :: Yes. The difference is 0.
why: Put the comparison with 0 there each time, and you will never confuse it.

Q: `char s[5]; strncpy(s, "Monday", 5);` What is wrong with `s` afterwards?
- [x] It has no end mark :: Yes. All 5 places are filled with letters.
- [ ] It contains only "Mond" and an end mark :: That would be nice, but `strncpy` does not do this.
- [ ] Nothing. The `n` makes it safe :: The `n` only prevents that it writes too far.
why: If the source is too long, `strncpy` sets no end mark.

Q: Why is `for (size_t i = 0; i < strlen(s); i++)` a bad idea for long texts?
- [x] In each iteration, the whole text is counted again :: Yes. With a million characters, that is a million times a million steps, if the compiler does not notice it.
- [ ] `strlen` changes the text :: It only reads.
- [ ] `strlen` gives an `int` :: It gives a `size_t`, and that fits.
why: Measure once, or ask for the end mark.

Q: Why should one write `isalpha((unsigned char)c)`?
- [x] Because a `char` can be negative, and then the behaviour is undefined :: Yes, for example for characters outside of ASCII.
- [ ] So that capital letters are recognised as well :: They are recognised in any case.
- [ ] Because otherwise the compiler reports an error :: Mostly, it says nothing at all.
why: The functions expect 0 to 255 or `EOF`.
```

## Summary [Core]

::: summary
- `string.h` measures, compares, searches and copies. All of its functions need an end mark, and none of them checks whether there is room.
- `strcmp(a, b) == 0` means "equal". Searching gives an address or `NULL`.
- `strncpy` can leave out the end mark. Do not use it for copying strings.
- `strlen` and `strcat` go through the whole text each time. Remember lengths.
- For `ctype.h`, convert to `unsigned char` first.

| To do this | Write this |
|---|---|
| equal? | `strcmp(a, b) == 0` |
| does it begin with ...? | `strncmp(s, start, strlen(start)) == 0` |
| find a character | `const char *p = strchr(s, ';');` and check for `NULL` |
| find a text | `strstr(s, "word")` |
| remove a new line at the end | `s[strcspn(s, "\n")] = '\0';` |
| is it a digit? | `isdigit((unsigned char)c)` |
:::

All of these functions stop at the first 0. But pictures, sounds and measurements are full of zeros. For them, there is a second family in the same header, whose names begin with `mem`. It is simpler, and one of its members is a trap that has kept even experienced people busy for months.
