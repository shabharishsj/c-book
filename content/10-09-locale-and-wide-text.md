# Locale and wide text

One program, compiled once, and started twice. The first time as usual, and the second time with the settings of somebody in Germany:

```c file=report.c quiet
#include <locale.h>
#include <stdio.h>
#include <time.h>

int main(void)
{
    if (setlocale(LC_ALL, "") == NULL) {
        fprintf(stderr, "This language is not installed.\n");
        return 1;
    }

    time_t moment = 1800000000;
    const struct tm *utc = gmtime(&moment);
    char text[60] = "";

    if (utc == NULL || strftime(text, sizeof text, "%A, %d %B %Y", utc) == 0) {
        return 1;
    }
    printf("%s: %.1f degrees\n", text, 21.5);
    return 0;
}
```

```console setup="gcc -std=c17 report.c -o report"
$ ./report
Friday, 15 January 2027: 21.5 degrees
$ localedef -i de_DE -f UTF-8 ./de_DE.UTF-8
$ LOCPATH=$PWD LC_ALL=de_DE.UTF-8 ./report
Freitag, 15 Januar 2027: 21,5 degrees
```

Nobody has translated the program. And still, the second run prints a German date, and 21,5 with a comma, as people in Germany write it. The reason is the line with `setlocale` at the beginning of `main`. It tells the library: "use the habits of the user's country." (What the line with `localedef` and the word `LOCPATH` do, you will see in a moment.)

It looks like a gift. But this program could also write the 21.5 into a file. In Germany, `21,5` would then be in the file. If somebody in England opens the same file with the same program, it expects a point, and reads the number wrongly.

In this chapter, you learn what changes from country to country, how to profit from it, and how to stop it from destroying your data. After that comes the second half of the functions for wide characters, which you know from [Wide characters](06-15-wide-characters.md).

::: goals
- Say which functions change with the locale
- Choose the settings of the user for people, and fixed settings for files
- Sort words as a dictionary does, with `strcoll`
- Classify letters of all languages with `wctype.h`
- Use the most important functions for wide texts
:::

## What the locale changes [Core]

A **locale** is a collection of habits of one language and one country: how numbers are written, what the days are called, which letters there are, and in which order they stand in a dictionary. Such collections are stored as files on your computer. A program can load one of them, and then `printf`, `strtod`, `strftime` and some other functions behave accordingly.

When a C program starts, it always uses the locale `"C"`: a point in numbers, English names, only ASCII letters. Only `setlocale` changes this. It has two parameters:

- the **category**, so *what* is to be changed,
- the **name** of the locale. `""` means "what the user has set", which is in environment variables such as `LANG`. A name looks like `de_DE.UTF-8`: language, country, encoding.

| Category | Changes | Affected functions |
|---|---|---|
| `LC_CTYPE` | what a letter is, encoding | `isalpha`, `toupper`, `mbstowcs`, `%ls` |
| `LC_NUMERIC` | the decimal point | `printf`, `scanf`, `strtod` |
| `LC_TIME` | names of days and months | `strftime` |
| `LC_COLLATE` | the order of words | `strcoll` |
| `LC_MONETARY` | how sums of money look | `localeconv` |
| `LC_ALL` | all of them | |

`setlocale` hands back the name of the locale, or `NULL` if the wish cannot be fulfilled. In this case, nothing changes.

Not every locale is installed on every computer. `locale -a` prints a list. On a fresh Ubuntu, you often see only `C`, `C.utf8` and `POSIX`. For this chapter, you can build others in your own folder, without `sudo`:

1. `localedef -i de_DE -f UTF-8 ./de_DE.UTF-8` creates the German one. The option `-i` names the language and the country, and `-f` the encoding. The last word is the name of a new folder, which is created in the current folder, with the finished locale in it.
2. `LOCPATH=$PWD` in front of a command tells this one program to look for locales in the current folder. (Do not `export` it: the other locales of your computer might then no longer be found.)
3. `LC_ALL=de_DE.UTF-8` in front of a command chooses the locale for it. This is an environment variable. It has the same name as the category in C, because it also means "all categories". If both `LANG` and `LC_ALL` are set, `LC_ALL` wins.

Where no locale is named in front of a command, the book uses `C.UTF-8`, as on a fresh Ubuntu. If your computer is set to another language, you will see that one there.

(If `localedef` says that it cannot find the definition, the package `locales` is missing. `sudo apt install locales` installs it.)

::: mental-model Dressed for the guest
A locale is like the table manners of a country. The meal is the same, but the plates, the greeting and the order of the courses are different. `setlocale` says: "from now on, serve as is usual at the home of our guest."

This is right for everything that a *guest* sees. In the kitchen, it would be a disaster if the scales suddenly used other units, only because a guest from abroad is sitting in the dining room. Files, networks and other programs are the kitchen.

**Where this breaks down:** in a restaurant, each table can be served differently. `setlocale` changes the manners of the *whole program* at once, for all threads.
:::

## The trap: numbers in files [Core]

This small program can do two things. With the argument `write`, it writes the number 21.5 into the file `target.txt`. With `read`, it reads the number from this file again:

```c file=trap.c quiet args="write"
#include <locale.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int write_target(void)
{
    FILE *file = fopen("target.txt", "w");

    if (file == NULL) {
        return 1;
    }
    fprintf(file, "%.1f\n", 21.5);
    return fclose(file) == 0 ? 0 : 1;
}

static int read_target(void)
{
    FILE *file = fopen("target.txt", "r");
    char line[40] = "";
    char *end = NULL;

    if (file == NULL || fgets(line, sizeof line, file) == NULL) {
        return 1;
    }
    fclose(file);
    line[strcspn(line, "\n")] = '\0';

    double x = strtod(line, &end);

    printf("read: %g, left over [%s]\n", x, end);
    return 0;
}

int main(int argc, char *argv[])
{
    if (argc != 2 || setlocale(LC_ALL, "") == NULL) {
        return 1;
    }
    return strcmp(argv[1], "write") == 0 ? write_target() : read_target();
}
```

First, somebody with the usual settings writes the file. Then they send it to somebody in Germany, who reads it:

```console setup="gcc -std=c17 trap.c -o trap; localedef -i de_DE -f UTF-8 ./de_DE.UTF-8"
$ ./trap write
$ cat target.txt
21.5
$ LOCPATH=$PWD LC_ALL=de_DE.UTF-8 ./trap read
read: 21, left over [.5]
```

The file contains `21.5`. But with the German settings, `strtod` expects a comma. It reads the 21, and stops at the point. The other half of the degree is lost. In the opposite direction, it is the same:

```console continue
$ LOCPATH=$PWD LC_ALL=de_DE.UTF-8 ./trap write
$ cat target.txt
21,5
$ ./trap read
read: 21, left over [,5]
```

Now there is a comma in the file, and the reader without German settings gets only the 21.

This mistake is nasty, because the author of the program never sees it. On their own computer, writing and reading use the same settings, and everything works. The complaints come from users in other countries, or from users who have changed the language of their computer. They sound unbelievable: "your program always forgets the half degrees."

The solution: take over the user's settings, but **leave the numbers as they are**:

```c file=half.c quiet
#include <locale.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

int main(void)
{
    if (setlocale(LC_ALL, "") == NULL) {    /* the manners of the user */
        return 1;
    }
    setlocale(LC_NUMERIC, "C");             /* but numbers with a point */

    time_t moment = 1800000000;
    const struct tm *utc = gmtime(&moment);
    char day[40] = "";

    if (utc != NULL && strftime(day, sizeof day, "%A", utc) > 0) {
        printf("%s\n", day);
    }
    printf("target = %.1f, read: %g\n", 21.5, strtod("21.5", NULL));

    setlocale(LC_NUMERIC, "");              /* one line for the screen */
    printf("%.1f\n", 21.5);
    setlocale(LC_NUMERIC, "C");
    return 0;
}
```

```console setup="gcc -std=c17 half.c -o half; localedef -i de_DE -f UTF-8 ./de_DE.UTF-8"
$ LOCPATH=$PWD LC_ALL=de_DE.UTF-8 ./half
Freitag
target = 21.5, read: 21.5
21,5
```

The day is German, and the numbers have a point. So files are safe.

But now people also see a point, although they are used to a comma. For many programs, this does no harm. If you do want the comma on the screen, do as the last three lines of the program: switch `LC_NUMERIC` to the user's settings, print this one text, and switch back to `"C"` at once.

```flow alt="Who reads this text? If it is a person: the settings of the user, printf with a comma, strftime, strcoll. If it is a program: the locale C, numbers with a point, strcmp."
Who will read this text? -a person-> Follow the settings of the user: names of days, `strcoll`
Who will read this text? -a program-> Always write it in the same way: numbers with a point, `strcmp`
```

::: tip Which start is right for my program?
A tool that is read by other programs, a server, or a device: no `setlocale` at all. Then everything is the same everywhere. A program for people, with text in all languages: `setlocale(LC_ALL, "")`, and directly afterwards `setlocale(LC_NUMERIC, "C")`. Both belong in the first lines of `main`. Never call `setlocale` in a library that you write for others. It would change the numbers in the whole program, and the author of the program would not know why.
:::

::: bug-story The missing dot on the i
PHP is a language in which many websites are written. In PHP, as in C, you give names to things in your program, for example to functions. But for many of these names, capital and small letters make no difference: `InfoOracle` and `infooracle` mean the same thing. PHP does this with a simple trick. It turns every name into small letters, both when it stores the name and when it looks for it. So the stored name and the wanted name are always written in the same way. PHP is a C program itself, and for the small letters, it used `tolower`, which follows `setlocale`.

In July 2002, somebody reported a strange fault. Their website could be shown in several languages. In English, Spanish, French and Greek, everything worked. As soon as they switched it to Turkish, it stopped with an error: there was nothing with the name `InfoOracle`. But there was.

This is what had happened:

1. When the website started, PHP read the source code of the website. In it, the name `InfoOracle` was defined. PHP stored it in small letters: `infooracle`. At this time, the normal settings were still valid.
2. The website switched to Turkish, with `setlocale`.
3. Now PHP looked for `InfoOracle`, and turned it into small letters again. But in Turkish, the small letter of `I` is not `i`. Turkish has two different letters: `I` and `ı` without a dot belong together, and so do `İ` and `i` with a dot.
4. So this time, the `I` did not become an `i`. PHP looked for a name that began with a different character, and there was no such name in its list.

The makers of PHP repaired this. The solution was a function of their own for small letters, which knows only the 26 letters from `A` to `Z`, and pays no attention to any language.

The lesson: names in a program, commands and keys in files are not language. Never treat them with the rules of a country.
:::

```quiz
Q: A program begins with `setlocale(LC_ALL, "")`. Which of these can change because of it?
- [x] what `strtod("2.5", &end)` hands back :: Yes. In some countries, it then stops at the point.
- [ ] what `strtol("25", &end, 10)` hands back :: Whole numbers without separators stay the same.
- [ ] what `strcmp("a", "b")` hands back :: `strcmp` compares bytes, always.
why: `LC_NUMERIC` changes the decimal point, also when reading.
```

## Sorting like a dictionary [Core]

`strcmp` compares the numbers of the characters. For people, this order is strange:

```c file=sorting.c quiet
#include <locale.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { COUNT = 5 };

static int by_bytes(const void *a, const void *b)
{
    return strcmp(*(const char *const *)a, *(const char *const *)b);
}

static int by_language(const void *a, const void *b)
{
    return strcoll(*(const char *const *)a, *(const char *const *)b);
}

static void show(const char *label, const char **words)
{
    printf("%-9s", label);
    for (int i = 0; i < COUNT; i++) {
        printf(" %s", words[i]);
    }
    printf("\n");
}

int main(void)
{
    const char *words[COUNT] = {"Zebra", "apfel", "Äpfel", "Birne", "zoo"};

    if (setlocale(LC_ALL, "") == NULL) {
        return 1;
    }
    qsort(words, COUNT, sizeof words[0], by_bytes);
    show("strcmp:", words);
    qsort(words, COUNT, sizeof words[0], by_language);
    show("strcoll:", words);
    return 0;
}
```

```console setup="gcc -std=c17 sorting.c -o sorting; localedef -i de_DE -f UTF-8 ./de_DE.UTF-8"
$ ./sorting
strcmp:   Birne Zebra apfel zoo Äpfel
strcoll:  Birne Zebra apfel zoo Äpfel
$ LOCPATH=$PWD LC_ALL=de_DE.UTF-8 ./sorting
strcmp:   Birne Zebra apfel zoo Äpfel
strcoll:  apfel Äpfel Birne Zebra zoo
```

With `strcmp`, all capital letters come before all small ones, and `Ä` comes at the very end, because its first byte is 195. `strcoll` ("collate" means to put in order) puts the words as they stand in a German dictionary. In the locale `C.UTF-8`, `strcoll` gives the same order as `strcmp`.

The order really depends on the country. In Swedish, `Ä` is a letter of its own after `Z`. So there is no order that is right everywhere, and you should let the user's settings decide.

Two rules for this:

- **For a list that people read, use `strcoll`.** For a table that your program searches with `bsearch`, use `strcmp`. You have written such a table into the source code in a certain order. With `strcmp`, this order is right on every computer. With `strcoll`, it would be right in one country and wrong in another, and `bsearch` would miss some entries.
- **`strcoll` is slow**, because it has to look up the rules for each letter. If you sort a very long list, there is a trick. `strxfrm(out, word, size)` calculates a kind of code for a word. If you compare two of these codes with `strcmp`, you get the same answer as from `strcoll` for the words. So calculate the code once for each word, and then sort by the codes.

## Letters of all languages: wctype.h [Core]

`ctype.h` looks at single bytes. In UTF-8, an `é` has two, so `isalpha` cannot recognise it. For wide characters, there is the header `wctype.h`. It has the same questions, with a `w`:

| Bytes | Wide characters |
|---|---|
| `isalpha`, `isdigit`, `isalnum` | `iswalpha`, `iswdigit`, `iswalnum` |
| `isspace`, `isblank`, `ispunct` | `iswspace`, `iswblank`, `iswpunct` |
| `isupper`, `islower` | `iswupper`, `iswlower` |
| `isprint`, `isgraph`, `iscntrl`, `isxdigit` | `iswprint`, `iswgraph`, `iswcntrl`, `iswxdigit` |
| `toupper`, `tolower` | `towupper`, `towlower` |

They take a `wint_t`. This is a type that has room for each wide character, and in addition for `WEOF`. This value plays the same role for wide characters as `EOF` for bytes: "there is nothing more". The trap with `unsigned char` does not exist here.

```c file=classify.c
#include <locale.h>
#include <stdio.h>
#include <wchar.h>
#include <wctype.h>

int main(void)
{
    const wchar_t *text = L"Grüße, Ωmega 7!";
    int letters = 0;
    int capitals = 0;
    int others = 0;

    if (setlocale(LC_ALL, "") == NULL) {
        return 1;
    }
    for (size_t i = 0; text[i] != L'\0'; i++) {
        wint_t c = (wint_t)text[i];

        letters += iswalpha(c) != 0;
        capitals += iswupper(c) != 0;
        others += iswalpha(c) == 0;
    }
    printf("%ls\n", text);
    printf("%d letters, %d of them capitals, %d others\n",
           letters, capitals, others);
    return 0;
}
```

```output for=classify.c
Grüße, Ωmega 7!
10 letters, 2 of them capitals, 5 others
```

German, Greek, everything is recognised. Note the `!= 0`: as with `ctype.h`, "yes" is any number.

And what about the Turkish `i`? It depends on the locale, even with wide characters. (`%lc` prints one single wide character, as `%ls` prints a whole wide text.)

```c file=turkish.c quiet
#include <locale.h>
#include <stdio.h>
#include <wctype.h>

int main(void)
{
    if (setlocale(LC_ALL, "") == NULL) {
        return 1;
    }
    printf("i -> %lc, I -> %lc\n", towupper(L'i'), towlower(L'I'));
    return 0;
}
```

```console setup="gcc -std=c17 turkish.c -o turkish; localedef -i tr_TR -f UTF-8 ./tr_TR.UTF-8"
$ ./turkish
i -> I, I -> i
$ LOCPATH=$PWD LC_ALL=tr_TR.UTF-8 ./turkish
i -> İ, I -> ı
```

## The wide text functions [Core]

For nearly every function from `string.h`, there is a wide sister in `wchar.h`. The name begins with `wcs`, for *wide character string*, in place of `str`:

| Narrow | Wide | Differences |
|---|---|---|
| `strlen`, `strcmp`, `strcoll` | `wcslen`, `wcscmp`, `wcscoll` | none |
| `strcpy`, `strncpy`, `strcat` | `wcscpy`, `wcsncpy`, `wcscat` | the limit counts elements, not bytes |
| `strchr`, `strrchr`, `strstr` | `wcschr`, `wcsrchr`, `wcsstr` | none |
| `strspn`, `strcspn`, `strpbrk` | `wcsspn`, `wcscspn`, `wcspbrk` | none |
| `strtok` | `wcstok` | has a third parameter, in which it remembers its place |
| `memcpy`, `memset` | `wmemcpy`, `wmemset` | count elements |
| `strtol`, `strtod` | `wcstol`, `wcstod` | `end` is a `wchar_t *` |
| `strftime` | `wcsftime` | the size counts elements |
| `snprintf` | `swprintf` | **a different result, see below** |
| `fgets`, `fputs`, `getchar` | `fgetws`, `fputws`, `getwchar` | the stream is then only for wide text |

```c file=wide.c
#include <locale.h>
#include <stdio.h>
#include <wchar.h>

int main(void)
{
    const wchar_t *line = L"größe=42;farbe=grün";
    wchar_t copy[40] = L"";
    wchar_t *place = NULL;

    if (setlocale(LC_ALL, "") == NULL || wcslen(line) >= 40) {
        return 1;
    }
    wcscpy(copy, line);
    for (wchar_t *part = wcstok(copy, L";", &place); part != NULL;
         part = wcstok(NULL, L";", &place)) {
        wchar_t *equals = wcschr(part, L'=');

        if (equals != NULL) {
            *equals = L'\0';
            printf("%ls (%zu letters): %ls\n", part, wcslen(part), equals + 1);
        }
    }
    printf("as a number: %ld\n", wcstol(L"42;", NULL, 10));
    return 0;
}
```

```output for=wide.c
größe (5 letters): 42
farbe (5 letters): grün
as a number: 42
```

`wcslen` counts `größe` as 5 letters. `strlen` would count 7 bytes for the same word in UTF-8.

You print wide text most simply with `printf` and `%ls`. There is also `wprintf`. But do not use `printf` and `wprintf` in the same program: as you know from [Buffering](09-17-buffering.md), a stream decides at its first use whether it is narrow or wide, and stays that way. The same is true for `fgets` and `fgetws` on `stdin`.

### Columns that do not line up

A frequent reason to deal with wide text is a table. `printf("%-10s|", name)` fills the name up with spaces to 10 *bytes*. A `ü` or an `ë` has two bytes, but takes up only one place on the screen. As soon as a name contains such a letter, the columns are no longer straight:

```c file=columns.c
#include <locale.h>
#include <stdio.h>
#include <wchar.h>

int main(void)
{
    const char *const narrow[] = {"Anna", "Jürgen", "Zoë"};
    const wchar_t *const wide[] = {L"Anna", L"Jürgen", L"Zoë"};

    if (setlocale(LC_ALL, "") == NULL) {
        return 1;
    }
    for (int i = 0; i < 3; i++) {
        int gap = 10 - (int)wcslen(wide[i]);

        printf("%-10s|      %ls%*s|\n", narrow[i], wide[i], gap, "");
    }
    return 0;
}
```

```output for=columns.c
Anna      |      Anna      |
Jürgen   |      Jürgen    |
Zoë      |      Zoë       |
```

On the left, the `|` stands where 10 *bytes* are full. On the right, the program counts letters, and calculates how many spaces are missing. It prints them with `%*s`: the `*` takes the width from the next argument, here `gap`, and the text is empty. So only the spaces are printed. (Here, no name is longer than 10 letters. A negative `gap` would also print spaces, so check for it.)

For some languages, even this is not enough. A Chinese character is twice as wide on a terminal as a Latin letter. POSIX has a function for this: `wcswidth(text, count)` hands back how many columns the first `count` characters of a wide text take up.

::: in-firmware One country is enough
Libraries for small chips usually know only the locale `"C"`. `setlocale` exists there, but hands back `NULL` for every other country. This is an advantage: a protocol over a cable can never depend on where the device stands.

Texts for a display are handled in another way. The program contains a table with one row for each language and one column for each text. `texts[GERMAN][TOO_HOT]` is then the German text for "too hot". The decimal sign can be a column of this table as well. The program prints the 21, then the sign from the table, and then the 5.
:::

## Mistakes everyone makes [Core]

::: mistake Not asking whether it worked
```c file=not-installed.c broken
#include <locale.h>
#include <stdio.h>

int main(void)
{
    setlocale(LC_ALL, "xx_XX.UTF-8");   /* there is no such country */
    printf("%.1f\n", 21.5);
    printf("%ls\n", L"grün");
    printf("end\n");
    return 0;
}
```

```output for=not-installed.c
21.5
end
```

**What you see:** no message, and the line with the wide text is missing: `printf` could not convert the `ü`, and gave up on the whole call.

**Why:** the wish could not be fulfilled. `setlocale` handed back `NULL`, and nobody looked. So the program still has the locale `"C"`, and this one has no `ü`.

**Fixed:** `if (setlocale(LC_ALL, "") == NULL) { ... }`

**How to avoid it:** never write the name of a certain locale into a program. On another computer, it may not exist, or have a different name. Take `""`, and handle `NULL`.
:::

::: mistake Treating swprintf like snprintf
```c file=too-short.c broken
#include <stdio.h>
#include <wchar.h>

int main(void)
{
    char narrow[8] = "";
    wchar_t wide[8] = L"";
    int a = snprintf(narrow, 8, "%d degrees", 21);
    int b = swprintf(wide, 8, L"%d degrees", 21);

    printf("%d %d\n", a, b);
    return 0;
}
```

```output for=too-short.c
10 -1
```

```output for=too-short.c tool=compiler
too-short.c: In function ‘main’:
too-short.c:8:42: warning: ‘ degrees’ directive output truncated writing 8 bytes into a region of size 6 [-Wformat-truncation=]
    8 |     int a = snprintf(narrow, 8, "%d degrees", 21);
      |                                    ~~~~~~^~
too-short.c:8:13: note: ‘snprintf’ output 11 bytes into a destination of size 8
    8 |     int a = snprintf(narrow, 8, "%d degrees", 21);
      |             ^~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
```

**What you see:** `snprintf` says how long the text would have been. `swprintf` says only -1. GCC even warns about the first call, but not about the second.

**Why:** the two have been designed at different times. For `swprintf`, "does not fit" is an error. The standard does not say what is in the array then. So do not print it.

**Fixed:** check `b < 0`. If you do not know how much room you need, take an array twice as large and try again, until it fits.

**How to avoid it:** build the text with `snprintf`, as an ordinary text in UTF-8. Convert it with `mbstowcs` only if you need the single letters.
:::

Some shorter ones:

- **`setlocale` in a library.** It changes the numbers everywhere in the program, also in parts that do not know about it.
- **Keeping the address that `setlocale` hands back.** The next call can overwrite the text. Copy it if you want to go back to it later.
- **`strcoll` for keys and commands.** Take `strcmp`.
- **`sizeof wide` as the limit** for `swprintf` or `fgetws`. That is the number of bytes, so four times too many. Right: `sizeof wide / sizeof wide[0]`.
- **Turning a text into capital letters to compare it.** In German, the capital form of the one letter `ß` is usually written as two letters, `SS`. `towupper` can only make one character out of one character, so it cannot do this right.

::: wondering
**Does the locale translate my own texts, too?** No. For this, there are other tools. On Linux, `gettext` is usual: you write `_("Too hot")`, and the program looks up the translation in a file.

**What is `C.UTF-8`?** It is nearly the same as `"C"`, so numbers have a point, and names are English. The only difference: it knows all letters of Unicode, and not only ASCII. For servers, it is the usual choice.

**When do I need a large library?** As soon as you really have to handle text in all languages: right order, right capital letters, right line breaks. The library ICU is widely used for this.
:::

## localeconv: the details [Deeper]

`localeconv()` hands back the address of a structure with everything that the locale knows about numbers and money. The members are strings:

```c file=conventions.c quiet
#include <locale.h>
#include <stdio.h>

int main(void)
{
    if (setlocale(LC_ALL, "") == NULL) {
        return 1;
    }

    const struct lconv *l = localeconv();

    printf("point [%s], thousands [%s], money [%s] [%s]\n", l->decimal_point,
           l->thousands_sep, l->currency_symbol, l->int_curr_symbol);
    return 0;
}
```

```console setup="gcc -std=c17 conventions.c -o conventions; localedef -i de_DE -f UTF-8 ./de_DE.UTF-8; localedef -i en_IN -f UTF-8 ./en_IN.UTF-8"
$ ./conventions
point [.], thousands [], money [] []
$ LOCPATH=$PWD LC_ALL=de_DE.UTF-8 ./conventions
point [,], thousands [.], money [€] [EUR ]
$ LOCPATH=$PWD LC_ALL=en_IN.UTF-8 ./conventions
point [.], thousands [,], money [₹] [INR ]
```

`currency_symbol` is the sign that people use in their own country, and `int_curr_symbol` is the international short form.

In German, point and comma have exactly the opposite roles from English. So `1.500` means one and a half in England, and one thousand five hundred in Germany.

Not all countries form groups of three digits. In India, one million is written `10,00,000`. That is why there is a member `grouping`. It is a string, but does not contain letters. Each `char` in it is a small number: how many digits are in the last group, in the one before it, and so on.

### Several languages at the same time

A web server answers a person in Berlin and one in Delhi in the same second. `setlocale` cannot do this, because it changes the whole program. POSIX has a solution. `newlocale` loads a locale, and hands back a kind of handle for it. `uselocale` switches to this locale, but only for the part of the program (the thread) that calls it. At the end, `freelocale` frees it:

```c file=two-locales.c quiet std=gnu17
#include <locale.h>
#include <stdio.h>

int main(void)
{
    locale_t german = newlocale(LC_ALL_MASK, "de_DE.UTF-8", (locale_t)0);

    if (german == (locale_t)0) {
        printf("German is not installed.\n");
        return 0;
    }
    printf("%.1f\n", 21.5);

    locale_t old = uselocale(german);

    printf("%.1f\n", 21.5);
    uselocale(old);
    printf("%.1f\n", 21.5);
    freelocale(german);
    return 0;
}
```

```console setup="gcc -std=gnu17 two-locales.c -o two-locales; localedef -i de_DE -f UTF-8 ./de_DE.UTF-8"
$ LOCPATH=$PWD ./two-locales
21.5
21,5
21.5
```

In standard C, there is nothing of the kind.

### Asking for a kind of letter by its name

`wctype.h` has two more pairs of functions. With them, the name of the question is a *string*. `wctype("alpha")` looks up the question with the name `alpha`, and `iswctype(c, ...)` asks it for the character `c`:

```c file=by-name.c
#include <locale.h>
#include <stdio.h>
#include <wctype.h>

int main(void)
{
    const char *const names[] = {"alpha", "upper", "digit"};

    if (setlocale(LC_ALL, "") == NULL) {
        return 1;
    }
    for (int i = 0; i < 3; i++) {
        printf("%s: %s\n", names[i],
               iswctype(L'Ä', wctype(names[i])) ? "yes" : "no");
    }
    printf("%lc\n", towctrans(L'Ä', wctrans("tolower")));
    return 0;
}
```

```output for=by-name.c
alpha: yes
upper: yes
digit: no
ä
```

`iswctype(c, wctype("alpha"))` is the same as `iswalpha(c)`. The other pair, `towctrans` and `wctrans`, does the same for changes. This is useful only if the name comes from outside, for example in a search program in which the user can write `alpha` for "any letter".

## The exact rules [Expert]

- At the start, the program behaves as if `setlocale(LC_ALL, "C")` had been called.
- `setlocale(LC_ALL, NULL)` changes nothing, and only hands back the current name. The text must not be changed by you, and later calls may overwrite it.
- Of the functions in `ctype.h` and `wctype.h`, only four do not depend on the locale: `isdigit`, `isxdigit`, `iswdigit` and `iswxdigit`.
- It is implementation-defined which locales exist, and what they are called. Only `"C"` and `""` are certain.
- `wctype` hands back 0 for a name that it does not know. It always knows the names of the twelve questions `iswalpha`, `iswdigit` and so on, written without the `isw`.
- The standard does not demand that the values of `wchar_t` are the numbers of Unicode. If they are, the macro `__STDC_ISO_10646__` is defined. On Linux, this is so.
- `setlocale` is not required to be safe if other threads are running at the same time.
- `printf("%'d", 1234567)` separates the thousands according to the locale. The `'` belongs to POSIX, not to standard C. In the locale `"C"`, it does nothing.

## Exercises [Core]

These exercises need no other locale than the one of your computer. (It must use UTF-8, as nearly every Linux does today. `echo $LANG` shows it.) Save your answers in `my-work/10-09/`, and check them from there with
`python3 ../../tools/try.py 10-09 1`.

::: exercise 1 Predict, then change
What does this program print?

```c file=ex1-start.c
#include <locale.h>
#include <stdio.h>
#include <wchar.h>
#include <wctype.h>

int main(void)
{
    const wchar_t *text = L"Übung 1: Öl";
    int count = 0;

    if (setlocale(LC_ALL, "") == NULL) {
        return 1;
    }
    for (size_t i = 0; text[i] != L'\0'; i++) {
        count += iswupper((wint_t)text[i]) != 0;
    }
    printf("%zu %d\n", wcslen(text), count);
    return 0;
}
```

```output for=ex1-start.c predict
11 2
```

Save it as `ex1.c`. Change it so that it prints the text in small letters, and behind it how many letters it has: `übung 1: öl 7`.

::: hint
`towlower` for each character, printed with `%lc`. And for the counting, `iswalpha`.
:::

::: solution
```c file=ex1.c
#include <locale.h>
#include <stdio.h>
#include <wchar.h>
#include <wctype.h>

int main(void)
{
    const wchar_t *text = L"Übung 1: Öl";
    int count = 0;

    if (setlocale(LC_ALL, "") == NULL) {
        return 1;
    }
    for (size_t i = 0; text[i] != L'\0'; i++) {
        wint_t c = (wint_t)text[i];

        count += iswalpha(c) != 0;
        printf("%lc", towlower(c));
    }
    printf(" %d\n", count);
    return 0;
}
```

```output for=ex1.c
übung 1: öl 7
```
:::
:::

::: exercise 2 Complete the number for people
Files get numbers with a point, and people get them in the form of their country. Without a locale, you can build this yourself. Complete `format_number`: it writes a whole number with a separator after every three digits, for example `1.234.567` with `.` or `1,234,567` with `,`. Save the program as `ex2.c`.

```c file=ex2-starter.c starter
#include <assert.h>
#include <stdio.h>
#include <string.h>

/* 1234567 with '.' becomes "1.234.567". out has room for at least 16. */
static void format_number(char *out, unsigned n, char separator)
{
    char digits[12] = "";
    int length = snprintf(digits, sizeof digits, "%u", n);

    /* your code here */
    (void)separator;
    memcpy(out, digits, (size_t)length + 1);
}

int main(void)
{
    char text[16] = "";

    format_number(text, 0, ',');
    assert(strcmp(text, "0") == 0);
    format_number(text, 999, ',');
    assert(strcmp(text, "999") == 0);
    format_number(text, 1000, '.');
    assert(strcmp(text, "1.000") == 0);
    format_number(text, 1234567, '.');
    assert(strcmp(text, "1.234.567") == 0);
    format_number(text, 4294967295u, ',');
    assert(strcmp(text, "4,294,967,295") == 0);
    printf("All tests passed.\n");
    return 0;
}
```

::: hint
Copy digit by digit. Before which digits does a separator come? Look at how many digits are still *left*, including this one.
:::

::: hint
If `left = length - i`, then a separator comes in front of the digit `i` if `i > 0` and `left % 3 == 0`.
:::

::: solution
```c file=ex2.c
#include <assert.h>
#include <stdio.h>
#include <string.h>

/* 1234567 with '.' becomes "1.234.567". out has room for at least 16. */
static void format_number(char *out, unsigned n, char separator)
{
    char digits[12] = "";
    int length = snprintf(digits, sizeof digits, "%u", n);

    for (int i = 0; i < length; i++) {
        if (i > 0 && (length - i) % 3 == 0) {
            *out++ = separator;
        }
        *out++ = digits[i];
    }
    *out = '\0';
}

int main(void)
{
    char text[16] = "";

    format_number(text, 0, ',');
    assert(strcmp(text, "0") == 0);
    format_number(text, 999, ',');
    assert(strcmp(text, "999") == 0);
    format_number(text, 1000, '.');
    assert(strcmp(text, "1.000") == 0);
    format_number(text, 1234567, '.');
    assert(strcmp(text, "1.234.567") == 0);
    format_number(text, 4294967295u, ',');
    assert(strcmp(text, "4,294,967,295") == 0);
    printf("All tests passed.\n");
    return 0;
}
```

```output for=ex2.c
All tests passed.
```

For India, the rule would have to be different: a group of three at the end, and in front of it groups of two. That is what the member `grouping` of `localeconv` is for.
:::
:::

::: exercise 3 Repair the greeting
The program should greet people with their names in capital letters, and say how many letters the name has. For the argument `Zoë`, it should print `HELLO, ZOË! (3 letters)`. If the name is not valid UTF-8 or too long, it should print `not usable` on `stderr`, and return 1. There are four mistakes. Save it as `ex3.c`.

```c file=ex3-starter.c starter args="Zoë"
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <wchar.h>
#include <wctype.h>

int main(int argc, char *argv[])
{
    wchar_t name[40] = L"";

    if (argc != 2) {
        fprintf(stderr, "Usage: ex3 NAME\n");
        return 2;
    }

    size_t length = mbstowcs(name, argv[1], sizeof name);

    for (size_t i = 0; name[i] != L'\0'; i++) {
        name[i] = (wchar_t)toupper((unsigned char)name[i]);
    }
    printf("HELLO, %ls! (%zu letters)\n", name, length);
    return 0;
}
```

::: hint
Which call must stand at the beginning of every program that converts text? And in which unit does `mbstowcs` count?
:::

::: hint
`mbstowcs` has two results that you must check. `(size_t)-1` means: not valid. And if the result is as large as the array, the text did not fit completely, and the end mark is missing. And `toupper` is for bytes.
:::

::: solution
```c file=ex3.c args="Zoë"
#include <locale.h>
#include <stdio.h>
#include <stdlib.h>
#include <wchar.h>
#include <wctype.h>

enum { NAME_SIZE = 40 };

int main(int argc, char *argv[])
{
    wchar_t name[NAME_SIZE] = L"";

    if (argc != 2) {
        fprintf(stderr, "Usage: ex3 NAME\n");
        return 2;
    }
    if (setlocale(LC_ALL, "") == NULL) {
        fprintf(stderr, "language not installed\n");
        return 1;
    }

    size_t length = mbstowcs(name, argv[1], NAME_SIZE);

    if (length == (size_t)-1 || length >= NAME_SIZE) {
        fprintf(stderr, "not usable\n");
        return 1;
    }
    for (size_t i = 0; i < length; i++) {
        name[i] = (wchar_t)towupper((wint_t)name[i]);
    }
    printf("HELLO, %ls! (%zu letters)\n", name, length);
    return 0;
}
```

```output for=ex3.c
HELLO, ZOË! (3 letters)
```

```output for=ex3.c args="abcdefghijabcdefghijabcdefghijabcdefghijabc" exit=1
not usable
```

The four: no `setlocale`; `sizeof name` counts bytes, so four times too many; the result of `mbstowcs` was not checked; and `toupper` in place of `towupper`.
:::
:::

::: exercise 4 From an empty file
Write `ex4.c`. It reads names from `stdin`, one per line, and prints them as a table with straight edges:

```
Anna       |  4
Jürgen     |  6
Zoë        |  3
```

- The names stand on the left, in a column that is 10 *letters* wide. Then come a space, the character `|`, and the number of letters with a width of 3.
- If a name has more than 10 letters, print the first 9 and then a `…` (one character, `L'…'`). The number is that of the whole name.
- You may rely on the lines having at most 78 bytes. Pass over empty lines. If a line is not valid UTF-8, print `line N: not valid` on `stderr`, and go on.

::: hint
For each line: `fgets`, cut off the end with `strcspn`, `mbstowcs`. Then you have the letters and their number.
:::

::: hint
To cut off: `name[9] = L'…'; name[10] = L'\0';`. Remember the number before that. The gap is then 10 minus the *new* length, printed with `%*s`.
:::

::: solution
```c file=ex4.c input="Anna\nJürgen\nZoë\n\nMaximiliane-Sophie\n"
#include <locale.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>

enum { LINE_SIZE = 80, WIDTH = 10 };

static void print_row(wchar_t *name, size_t letters)
{
    int shown = (int)letters;

    if (shown > WIDTH) {
        name[WIDTH - 1] = L'…';
        name[WIDTH] = L'\0';
        shown = WIDTH;
    }
    printf("%ls%*s |%3zu\n", name, WIDTH - shown, "", letters);
}

int main(void)
{
    char line[LINE_SIZE] = "";
    wchar_t name[LINE_SIZE] = L"";

    if (setlocale(LC_ALL, "") == NULL) {
        fprintf(stderr, "language not installed\n");
        return 1;
    }
    for (int number = 1; fgets(line, sizeof line, stdin) != NULL; number++) {
        line[strcspn(line, "\r\n")] = '\0';
        if (line[0] == '\0') {
            continue;
        }

        size_t letters = mbstowcs(name, line, LINE_SIZE);

        if (letters == (size_t)-1) {
            fprintf(stderr, "line %d: not valid\n", number);
            continue;
        }
        print_row(name, letters);
    }
    return 0;
}
```

```output for=ex4.c
Anna
Anna       |  4
Jürgen
Jürgen     |  6
Zoë
Zoë        |  3

Maximiliane-Sophie
Maximilia… | 18
```

`name` always has enough room: a line of 80 bytes contains at most 79 characters, and the end mark. (On your terminal, each name also appears where you type it. To see only the table, put the names into a file, and start `./ex4 < names.txt`.)
:::
:::

::: challenge 5 The same from the front and from the back
A palindrome reads the same in both directions, if you ignore capital letters, spaces and punctuation. `Level` is one, and `Was it a car or a cat I saw?` is one, too.

Write `ex5.c`, which checks its only argument. It must also work for letters outside of ASCII: `Äpä` is a palindrome, and `Straße` is not.

- Print `palindrome` and return 0, or print `no palindrome` and return 1.
- A text without any letters or digits is no palindrome.
- For a wrong number of arguments, more than 200 characters or invalid UTF-8, print `Usage: ex5 TEXT` on `stderr`, and return 2.

::: hint
Two indexes, one from the front and one from the back. Each one jumps over everything that is not a letter or a digit (`iswalnum`). Compare with `towlower`.
:::

::: solution
```c file=ex5.c args="'Was it a car or a cat I saw?'"
#include <locale.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <wchar.h>
#include <wctype.h>

enum { MAX_LETTERS = 200 };

static bool is_palindrome(const wchar_t *text, size_t length)
{
    size_t front = 0;
    size_t back = length;               /* one behind the last one */
    bool any = false;

    while (front < back) {
        wint_t a = (wint_t)text[front];
        wint_t b = (wint_t)text[back - 1];

        if (!iswalnum(a)) {
            front++;
        } else if (!iswalnum(b)) {
            back--;
        } else if (towlower(a) != towlower(b)) {
            return false;
        } else {
            any = true;
            front++;
            if (front < back) {
                back--;
            }
        }
    }
    return any;
}

int main(int argc, char *argv[])
{
    wchar_t text[MAX_LETTERS + 1] = L"";
    size_t length = (size_t)-1;

    if (setlocale(LC_ALL, "") != NULL && argc == 2) {
        length = mbstowcs(text, argv[1], MAX_LETTERS + 1);
    }
    if (length == (size_t)-1 || length > MAX_LETTERS) {
        fprintf(stderr, "Usage: ex5 TEXT\n");
        return 2;
    }
    if (!is_palindrome(text, length)) {
        printf("no palindrome\n");
        return 1;
    }
    printf("palindrome\n");
    return 0;
}
```

```output for=ex5.c
palindrome
```

```output for=ex5.c args="Äpä"
palindrome
```

```output for=ex5.c args="Straße" exit=1
no palindrome
```

```output for=ex5.c args="'?!'" exit=1
no palindrome
```

```output for=ex5.c args="" exit=2
Usage: ex5 TEXT
```

`back` points one behind the last character. With an index of the type `size_t`, this avoids the trap that 0 minus 1 becomes gigantic.
:::
:::

## Quiz [Core]

```quiz
Q: Which locale does a program use if it never calls `setlocale`?
- [ ] that of the user :: For this, `setlocale(LC_ALL, "")` is necessary.
- [x] `"C"` :: Yes. A point, English names, only ASCII letters.
- [ ] that of the programmer's computer :: Nothing of this is stored in the program.
why: Every C program starts in this way, everywhere in the world.

Q: A program for people calls `setlocale(LC_ALL, "")`. What should come directly after it if it also reads files with numbers?
- [x] `setlocale(LC_NUMERIC, "C")` :: Yes. Then `strtod` and `printf` use the point again.
- [ ] `setlocale(LC_CTYPE, "C")` :: Then the letters outside of ASCII would no longer work.
- [ ] nothing, because files are not affected :: `strtod` and `fprintf` follow the locale, also for files.
why: What is meant for programs must not depend on the country.

Q: Which function do you use to sort a list of names that people will read?
- [ ] `strcmp` :: Then `Ä` comes after `z`, and `Zoe` before `adam`.
- [x] `strcoll` :: Yes. It follows the order of the user's language.
- [ ] `wcscmp` :: This compares numbers of characters, like `strcmp`.
why: "Alphabetical" is different from country to country.

Q: `printf("%-8s|", "Zoë")` is printed in a table. In this row, the `|` stands one place too far to the left. Why?
- [ ] `printf` does not know the `ë` :: It prints the bytes as they are.
- [ ] The terminal is set wrongly :: The terminal is right.
- [x] `printf` counts bytes, and `ë` has two of them :: Yes. So it fills up with one space too few.
why: With narrow text, the width means bytes.

Q: What does `swprintf` hand back if the text does not fit?
- [ ] the length that would have been necessary :: That is what `snprintf` does.
- [ ] 0 :: This is the answer of `strftime`.
- [x] a negative number :: Yes. How much room is missing, it does not say.
why: Three similar functions, three different answers. Look it up each time.
```

## Summary [Core]

::: summary
- Without `setlocale`, every program uses the locale `"C"`.
- `setlocale(LC_ALL, "")` takes over the user's settings: letters, numbers, dates, order. Check for `NULL`.
- For everything that programs read, the numbers must stay as they are: `setlocale(LC_NUMERIC, "C")`.
- `strcoll` for people, `strcmp` for programs.
- `wctype.h` knows the letters of all languages: `iswalpha`, `towupper`.
- For `str...`, there is nearly always a `wcs...`. Limits then count elements, not bytes.
- `printf` with a width counts bytes. For straight columns, count the wide characters.

| To do this | Write this |
|---|---|
| the user's settings | `if (setlocale(LC_ALL, "") == NULL) { ... }` |
| numbers with a point | `setlocale(LC_NUMERIC, "C");` |
| compare as in a dictionary | `strcoll(a, b)` |
| is it a letter? | `iswalpha((wint_t)c)` |
| length in letters | `wcslen(wide)` |
| print it | `printf("%ls\n", wide);` |
| fill up with spaces | `printf("%*s", gap, "");` |
| build it | `swprintf(wide, count, L"...", ...)`, error if `< 0` |
:::

In this chapter, `printf` appeared again and again, with one, two or four arguments. No function that you have written yourself can do this: yours always have a fixed number of parameters. How does `printf` find out how many there are, and of what type? It does not find out. It believes you. In the next chapter, you write such functions yourself, and see what this belief can cost.
