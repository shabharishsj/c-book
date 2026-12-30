# Strings

How does `printf` know where a text ends? In [the last chapters](05-03-arrays-and-functions.md), you learned that a function never sees how long an array is. You always have to hand over the length. But in `printf("%s\n", name)`, there is no length anywhere. And still it prints four letters for "Anna" and eleven for "Christopher", and never one too many.

The answer is a single invisible byte. It is the most important byte in the whole language, and when it is missing, strange things happen:

```c file=no-end.c broken
#include <stdio.h>

int main(void)
{
    char word[3] = {'c', 'a', 't'};

    printf("%s\n", word);
    return 0;
}
```

```output for=no-end.c tool=sanitizer match="stack-buffer-overflow" lines=2-3
[...]
==131616==ERROR: AddressSanitizer: stack-buffer-overflow on address 0x6e2fd48f0023 at pc 0x722fd7a78b32 bp 0x7ffe9e648b40 sp 0x7ffe9e6482f8
READ of size 4 at 0x6e2fd48f0023 thread T0
[...]
```

The sanitizer says `stack-buffer-overflow`: something has read beyond the end of an array. (It wanted to read 4 bytes, but only 3 belong to the array.) And yet, `printf` got a perfectly normal array with three letters.

::: goals
- Explain how a text is stored in memory, and why it needs one byte more
- Go through a string without knowing its length
- Tell apart an array with a text in it and a read-only text
- Recognise a buffer overflow, and say why it is so dangerous
:::

## Characters and a zero at the end [Core]

A **string** in C is an array of `char` in which a character with the value 0 marks the end. This character is written `'\0'` and is called the **null character**. When you write `"cat"`, the compiler adds it by itself:

```memory-diagram title="The word cat in memory"
# Four bytes for three letters
[main]
word[0] | 1000 | 'c'
word[1] | 1001 | 'a'
word[2] | 1002 | 't'
word[3] | 1003 | '\0'
```

So `printf` begins at the address that it gets, prints one character after the other, and stops as soon as it meets a 0. In the program at the top, there was no 0, and so it went on reading beyond the end of the array.

Do not mix up three things:

| Written | What it is | Value |
|---|---|---|
| `'\0'` | the end mark | 0 |
| `'0'` | the digit zero, a visible character | 48 |
| `""` | a string without letters. It consists only of the end mark. | one byte, 0 |

You create a string like this:

```c file=create.c
#include <stdio.h>

int main(void)
{
    char city[] = "Rome";
    char name[20] = "Anna";
    char empty[20] = "";

    printf("%zu bytes for %s\n", sizeof city, city);
    printf("%zu bytes for %s\n", sizeof name, name);
    printf("%zu bytes for [%s]\n", sizeof empty, empty);

    city[0] = 'H';
    printf("%s, first letter %c\n", city, city[0]);
    return 0;
}
```

```output for=create.c
5 bytes for Rome
20 bytes for Anna
20 bytes for []
Home, first letter H
```

"Rome" has 4 letters and needs 5 bytes. `name` has room for 19 letters and the end mark. At the moment, only 5 of the 20 bytes are used. The others are 0, because C fills the rest of an array with zeros if the initialiser is too short. With `%s`, you print the whole string, and with `%c` a single character.

A string is a normal array. You can read and change each character by its index. That is all there is to it. C has no type of its own for texts.

::: mental-model A goods train with a red lamp
A string is like a goods train. Nobody writes on the engine how many wagons it has. But the last one has a red lamp. If you count the wagons as the train passes, you go on until you see the lamp.

**Where this breaks down:** if the lamp is missing, a person notices that the train is over, because there are only rails left. In memory, there is always something behind the last wagon. So you go on counting, right through somebody else's train.
:::

## Going through a string [Core]

Because of the end mark, you do not need a length. The loop runs *until it finds the 0*:

```c file=letters.c
#include <stdio.h>

int count_char(const char text[], char wanted)
{
    int count = 0;

    for (int i = 0; text[i] != '\0'; i++) {
        if (text[i] == wanted) {
            count++;
        }
    }
    return count;
}

int main(void)
{
    printf("%d\n", count_char("banana", 'a'));
    printf("%d\n", count_char("banana", 'x'));
    printf("%d\n", count_char("", 'a'));
    return 0;
}
```

```output for=letters.c
3
0
0
```

With a normal array, you would write `i < size`. For a string, you write `text[i] != '\0'`. Remember this line. It is the basic form of nearly all functions for strings. It also works for the empty string, because the condition is false immediately.

Watch the first two letters of "banana":

```step-through for=letters.c vars="i, count"
7 | Just before the loop. | i = ? ; count = 0
8 | The first letter is `b`. It is not 0, so the body runs. Is it the wanted one? No. | i = 0 ; count = 0
7 | On to the next letter. | i = 0 ; count = 0
8 | The letter is `a`. That is the wanted one. | i = 1 ; count = 0
9 | So it is counted. | i = 1 ; count = 0
7 | And so on, letter by letter, through `n`, `a`, `n` and `a`. | i = 1 ; count = 1
12 | `text[6]` is the end mark. So the loop has ended, and `i` is gone. | i = - ; count = 3
```

And you see one more thing: a text in quotes can be handed directly to a function. Like every array, it arrives as the address of its first element.

## Read-only texts [Core]

There are two ways to give a name to a text. They look similar, but they are different things:

```c file=two-ways.c
#include <stdio.h>

int main(void)
{
    char box[] = "Hello";
    const char *sign = "Hello";

    box[0] = 'J';
    printf("%s\n", box);

    printf("%s\n", sign);
    sign = "Goodbye";
    printf("%s\n", sign);
    return 0;
}
```

```output for=two-ways.c
Jello
Hello
Goodbye
```

- `char box[] = "Hello";` creates an **array** and copies the text into it. It is yours, and you may change each letter.
- `const char *sign = "Hello";` creates no array. The star is new. It says: "`sign` is a variable for an *address*". Such a variable is called a **pointer**. You will learn everything about it in [Part 6](06-01-addresses-and-pointers.md). For now, read the whole line as "`sign` is a name for a fixed text". The text itself lies somewhere else in the program. The `const` protects the *characters*: they cannot be changed through `sign`. The variable `sign` itself can change. It can later contain the address of another text, as in the example.

The text in quotes itself is called a **string literal**. It belongs to the program, and it must not be changed. If you try it, the behaviour is undefined. On a PC, it normally lies in a part of the memory that is protected against writing, and so the program crashes:

```c file=change-literal.c broken exit=SIGSEGV
#include <stdio.h>

int main(void)
{
    char *text = "Hello";    /* the const is missing */

    printf("one moment\n");
    text[0] = 'J';
    printf("%s\n", text);
    return 0;
}
```

```output for=change-literal.c exit=SIGSEGV
one moment
```

GCC said nothing about it. For historical reasons, `char *text = "Hello";` without `const` is allowed in C. So always write `const` in front. Then `text[0] = 'J'` is an error when compiling, and not a crash at the customer's.

| You want | Write |
|---|---|
| a text that you will change, or a place for input | `char box[20] = "Hello";` |
| a fixed text that is only read | `const char *sign = "Hello";` |
| a parameter for a text that is only read | `const char text[]` |

```quiz
Q: How many bytes does `char s[] = "Hi!";` occupy?
- [x] 4 :: Yes: `H`, `i`, `!` and `'\0'`.
- [ ] 3 :: The end mark needs a place, too.
- [ ] 8 :: That would be the size of an address. But `s` is an array.
why: A string always needs one byte more than it has characters.
```

## Buffer overflow [Core]

An array that waits for input is called a **buffer**. What happens if more comes in than fits?

```c file=overflow.c broken input="Christopher\n" exit=SIGABRT
#include <stdio.h>

int main(void)
{
    char name[5] = "";

    printf("Name: ");
    if (scanf("%s", name) != 1) {
        return 1;
    }
    printf("Hello, %s!\n", name);
    return 0;
}
```

```output for=overflow.c exit=SIGABRT
Name: Christopher
Hello, Christopher!
*** stack smashing detected ***: terminated
```

`scanf` with `%s` reads a word: it takes the letters up to the next space or new line. (From "Anna Maria", it takes only "Anna".) (There is no `&` here, because `name` is an array, and so it is already an address.) It gets only the address, so it cannot know that there are only 5 places. It writes 11 letters and an end mark, 7 bytes too many:

```layers alt="The twelve bytes that scanf writes: C, h, r, i, s, t, o, p, h, e, r and the end mark. The first five places, 0 to 4, belong to name. The places 5 to 11 do not."
Index | 0 | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 | 9 | 10 | 11
Written | C | h | r | i | s | t | o | p | h | e | r | \0
In `name`? | yes | yes | yes | yes | yes | no | no | no | no | no | no | no
```

That is a **buffer overflow**.

But why was the whole name printed correctly, although it does not fit? Because `printf` only looks for the end mark. The letters lie one after the other in the memory, also beyond the end of the array, and nobody has overwritten them yet. So everything *looks* right. That is what makes this mistake so dangerous.

"stack smashing detected" comes from a protection that Ubuntu builds into programs. It places a secret number behind the arrays, and before the function ends, it checks whether the number is still there. But this happens only at the very end, and it does not notice everything. The sanitizer reports it at once, at the `scanf`, with the line.

Why is this mistake the most famous one of all? Because what lies behind the array can be *important*. A function has to remember where it must return to. If this place is overwritten with bytes from the input, the author of the input decides where the program goes on. A mistake in counting then becomes a door for attackers.

The remedy is a number between `%` and `s`, which is always one less than the size of the array:

```c
char name[5];
scanf("%4s", name);    /* at most 4 letters, plus the end mark */
```

The remaining letters are not lost. They wait for the next `scanf`. In [the next chapter](05-06-strings-by-hand.md), you will do this for real.

```flow alt="A text wants to go into a buffer. Is its length plus one at most the size of the buffer? If yes, copy. If no, cut it or refuse it."
A text comes in, for example "Christopher". With the end mark, it needs 11 + 1 = 12 bytes -> Has the buffer room for them? -yes-> Store it [good]
Has the buffer room for them? -no-> Cut it off, or refuse it. Never store all of it [bad]
```

::: bug-story The worm of 1988
On the evening of 2 November 1988, computers all over the USA became slower and slower. A student, Robert Morris, had released a small program that copied itself from one computer to the next. Such a program is called a *worm*. It was not supposed to do any damage, he said later. But it copied itself far too often. On many computers, more and more copies ran at the same time, until there was no time left for anything else. It is often said that a tenth of the internet of that time was
hit, about 6000 computers. That number was only a rough guess, though.

How did it get into a computer that belonged to somebody else? One of its ways was this:

1. On many computers, a small program ran that answered the question "who is using this computer at the moment?" It waited for a line of text from the network.
2. It read this line into a buffer of 512 bytes, with the library function `gets`. This function *cannot be told* how large the buffer is.
3. The worm sent a longer line. So the end of it was written behind the buffer.
4. Behind the buffer, the computer had noted where to go on when the function is finished. The end of the line overwrote this note with a new address: that of the buffer itself.
5. And what was in the buffer? The beginning of the line. It was not a normal text, but machine code, instructions for the processor.
6. So when the function was finished, the computer went on with the instructions of the worm. Now the worm could give orders to this computer, and it copied itself there.

`gets` was removed from the language in 2011. Hardly any other function was ever removed from C. If you find it in an old book, close the book.
:::

::: in-firmware Texts are expensive
A chip has a larger memory for the program, for example 32 KB, and a much smaller one for variables, for example 4 KB. Every message costs space: `"Error: temperature sensor not found\n"` takes 37 bytes. A text that never changes can stay in the large memory. But if you write `char message[] = "..."` without `const`, you say that you want to change it. Then it must be copied into the small one. So devices often send only a number such as `E07`, and the long text for it stands in the manual.
:::

## Mistakes everyone makes [Core]

::: mistake Comparing with ==
```c file=compare.c broken
#include <stdio.h>

int main(void)
{
    char password[] = "secret";

    if (password == "secret") {
        printf("Welcome\n");
    } else {
        printf("Wrong password\n");
    }
    return 0;
}
```

```output for=compare.c
Wrong password
```

```output for=compare.c tool=compiler
compare.c: In function ‘main’:
compare.c:7:18: warning: comparison with string literal results in unspecified behavior [-Waddress]
    7 |     if (password == "secret") {
      |                  ^~
```

**What you see:** "Wrong password", although the texts are the same. And a warning: "unspecified" means that the standard does not say what the result is.

**Why:** two addresses are compared, and not the letters. The array lies in another place than the literal.

**Fixed:** a loop that compares letter by letter. You will write it in the next chapter. The library has one, too: [`strcmp`](06-10-string-functions.md).

**How to avoid it:** `==` never compares texts.
:::

::: mistake 'a' and "a"
```c file=quotes.c should-fail
#include <stdio.h>

int main(void)
{
    char letter = "a";

    printf("%c\n", letter);
    return 0;
}
```

```output for=quotes.c tool=compiler
quotes.c: In function ‘main’:
quotes.c:5:19: error: initialization of ‘char’ from ‘char *’ makes integer from pointer without a cast [-Wint-conversion]
    5 |     char letter = "a";
      |                   ^~~
```

**What you see:** a message about making an integer from a pointer. (A "pointer" is a variable for an address.)

**Why:** `'a'` is *one* character, so a number. `"a"` is an array of two bytes, the `a` and the end mark, and here it stands for an address.

**Fixed:** `char letter = 'a';`

**How to avoid it:** single quotes for a single character.
:::

Some shorter ones:

- **`char name[4] = "Anna";`.** There is no room for the end mark. C allows it, but the array is then not a string. Newer versions of GCC warn. Let the compiler count, with `[]`.
- **`name = "Berta";`.** An array cannot be assigned. You have to copy the letters, one by one.
- **Overwriting the end mark.** After `s[3] = 'x'` in `"cat"`, the string has no end any more. (The other way round, it is useful: `s[2] = '\0'` cuts `"cat"` off after two letters.)
- **`'0'` in place of `'\0'` in the loop.** Then it stops at the first zero *digit*. If there is none, it runs beyond the end of the array.

::: wondering
**Why a mark at the end, and not a length at the beginning?** Both existed. A length in one byte would have limited texts to 255 characters, and the makers of C thought that a mark was more practical. Today, many think that it was the more expensive choice: to find out the length, you have to go through the whole text each time.

**Can a string contain a `'\0'` in the middle?** The array can. But for all functions, the text ends at the first one.

**What about letters such as é or ü?** They are not in ASCII. In UTF-8, the usual way to store them today, they need two bytes or more. So `"é"` has 3 bytes with its end mark. This has [a chapter of its own](06-14-unicode-and-utf-8.md).
:::

::: tip Print strings between brackets
If a text looks right but behaves strangely, print it as `[%s]`. Then you see spaces and new lines at the end, which are otherwise invisible: `[Anna ]` is not `[Anna]`.
:::

## Joining long texts [Deeper]

If two string literals stand directly next to each other, the compiler joins them into one. So you can spread a long text over several lines:

```c file=join.c
#include <stdio.h>

int main(void)
{
    printf("Usage: heat [options]\n"
           "  -t N   target temperature\n"
           "  -h     this help\n");
    return 0;
}
```

```output for=join.c
Usage: heat [options]
  -t N   target temperature
  -h     this help
```

There is only one `printf` with one text. No comma stands between the parts. That can also become a trap. Suppose that you call `printf("%s %s\n", "red" "green");` and have forgotten a comma. Then the two texts become one, `"redgreen"`, and an argument is missing.

## All escape sequences [Deeper]

You know `\n`, `\t`, `\\`, `\"` and `\'`. These are all of them:

| Written | Meaning |
|---|---|
| `\n` `\t` | new line, tab |
| `\\` `\"` `\'` `\?` | the character itself |
| `\0` | the end mark |
| `\a` | alarm: many terminals beep |
| `\b` | one place back |
| `\r` | back to the start of the line |
| `\f` `\v` | new page, and vertical tab: for printers of former times |
| `\101` | the character with this number, written in base 8 (octal), with up to 3 digits: 65, so `A` |
| `\x41` | the character with this number, in hex: also `A` |

With `\r`, you can write a line again and again, for example for a progress display. The output stays in the same place on the screen.

A trap lies in the hex form: it takes *all* the hex digits that follow. In `"\x41BC"`, it is not `A` and then `BC`, but a single number that is much too large. Write two texts next to each other, `"\x41" "BC"`. The compiler joins them, and you get `ABC`.

## The exact rules [Expert]

- A string literal has the type `char []`, not `const char []`. In C++, it is `const`. With `-Wwrite-strings`, GCC treats it as `const` in C, too, and warns about `char *text = "Hello";`.
- Changing a literal is undefined behaviour. Two equal literals may lie in the same place, and `"Hello"` and `"llo"` may even share their last bytes. So whether `"a" == "a"` is true is unspecified.
- String literals live for the whole program (static storage duration). So a function with the return type `const char *` may hand back such a text: `return "yes";`. With a local array, that would be forbidden.
- A compiler must accept literals of at least 4095 characters after joining. In practice, there is no limit worth mentioning.
- `char s[3] = "cat";` is allowed in C, and leaves out the end mark. In C++, it is an error. GCC 15 warns with `-Wextra`.
- Joining happens after the escape sequences have been replaced. That is why `"\x41" "BC"` works.
- What is `\?` for? In old C, certain combinations of three characters were replaced by one, for keyboards on which some signs were missing: `??=` became `#`. With `\?`, one could prevent that in a text. C23 has removed these *trigraphs*.

## Exercises [Core]

Save your answers in `my-work/05-05/`, and check them from there with
`python3 ../../tools/try.py 05-05 1`.

::: exercise 1 Predict, then change
What does this program print?

```c file=ex1-start.c
#include <stdio.h>

int main(void)
{
    char word[] = "sunflower";

    printf("%zu\n", sizeof word);
    word[3] = '\0';
    printf("%s\n", word);
    printf("%c\n", word[4]);
    printf("%zu\n", sizeof word);
    return 0;
}
```

```output for=ex1-start.c predict
10
sun
l
10
```

Save it as `ex1.c`, and change only the line with `'\0'`, so that the second output is `sunflowe`.

::: hint
Does `sizeof` look at the content, or at the size of the array?
:::

::: hint
At which index is the `r`? Count from 0.
:::

::: solution
```c file=ex1.c
#include <stdio.h>

int main(void)
{
    char word[] = "sunflower";

    printf("%zu\n", sizeof word);
    word[8] = '\0';
    printf("%s\n", word);
    printf("%c\n", word[4]);
    printf("%zu\n", sizeof word);
    return 0;
}
```

```output for=ex1.c
10
sunflowe
l
10
```
:::
:::

::: exercise 2 Complete the replacement
`replace` should replace each `old` character in a text by `new_one`, and hand back how many there were. Save the program as `ex2.c` and complete the function.

```c file=ex2-starter.c starter
#include <assert.h>
#include <stdio.h>

int replace(char text[], char old, char new_one)
{
    return 0;
}

int main(void)
{
    char path[] = "C:/users/ada";
    char empty[] = "";

    assert(replace(path, '/', '\\') == 2);
    assert(replace(path, '/', '\\') == 0);
    assert(replace(empty, 'a', 'b') == 0);
    printf("%s\n", path);
    return 0;
}
```

::: hint
Which condition takes the place of a length?
:::

::: hint
The parameter has no `const`, because this function is supposed to change the text.
:::

::: solution
```c file=ex2.c
#include <assert.h>
#include <stdio.h>

int replace(char text[], char old, char new_one)
{
    int count = 0;

    for (int i = 0; text[i] != '\0'; i++) {
        if (text[i] == old) {
            text[i] = new_one;
            count++;
        }
    }
    return count;
}

int main(void)
{
    char path[] = "C:/users/ada";
    char empty[] = "";

    assert(replace(path, '/', '\\') == 2);
    assert(replace(path, '/', '\\') == 0);
    assert(replace(empty, 'a', 'b') == 0);
    printf("%s\n", path);
    return 0;
}
```

```output for=ex2.c
C:\users\ada
```
:::
:::

::: exercise 3 Repair the initials
This program should print the first letters of a name with points, `A. L.`, and then the name itself, `Ada Lovelace`. It crashes, or it prints nonsense. There are three mistakes. Save it as `ex3.c`.

```c file=ex3-starter.c starter
#include <stdio.h>

int main(void)
{
    char first[3] = {'A', 'd', 'a'};
    char last[] = "Lovelace";

    printf("%s. ", first[0]);
    printf("%c.\n", last[1]);
    printf("%s %s\n", first, last);
    return 0;
}
```

::: hint
Which letter in the format fits a single character?
:::

::: hint
The first letter of a string has the index 0. And what is missing at the end of `first`?
:::

::: solution
```c file=ex3.c
#include <stdio.h>

int main(void)
{
    char first[] = "Ada";
    char last[] = "Lovelace";

    printf("%c. ", first[0]);
    printf("%c.\n", last[0]);
    printf("%s %s\n", first, last);
    return 0;
}
```

```output for=ex3.c
A. L.
Ada Lovelace
```
:::
:::

::: exercise 4 From an empty file
Write a program `ex4.c` that turns a text into capital letters, without the ready-made functions of the library for characters. (`printf` is allowed, of course.) Write a function `void to_upper(char text[])`. It changes only the letters from `a` to `z`, and everything else stays. Then the program prints two texts: `"Hello, World 42!"`, and the empty string between brackets.

```
HELLO, WORLD 42!
[]
```

::: hint
Remember that a text in quotes must not be changed. So first store it in an array: `char text[] = "...";`. And how far apart are `'a'` and `'A'` in the ASCII table? Do not write the number. Let the compiler calculate it.
:::

::: hint
`text[i] - 'a' + 'A'` turns `'c'` into `'C'`. The result is an `int`. Put all of it into round brackets, and a cast in front: `(char)(...)`.
:::

::: solution
```c file=ex4.c
#include <stdio.h>

void to_upper(char text[])
{
    for (int i = 0; text[i] != '\0'; i++) {
        if (text[i] >= 'a' && text[i] <= 'z') {
            text[i] = (char)(text[i] - 'a' + 'A');
        }
    }
}

int main(void)
{
    char greeting[] = "Hello, World 42!";
    char empty[] = "";

    to_upper(greeting);
    to_upper(empty);
    printf("%s\n[%s]\n", greeting, empty);
    return 0;
}
```

```output for=ex4.c
HELLO, WORLD 42!
[]
```
:::
:::

::: challenge 5 The secret of Julius Caesar
Caesar is said to have written secret messages by moving each letter three places further in the alphabet: A became D, B became E, and at the end, X became A again.

Write a function `void shift(char text[], int places)`. It moves capital and small letters, and leaves everything else as it is. `places` can also be negative, for reading the message again, and it can be larger than 26. Test it with short texts, by looking at the result: a shift by 3 and then by -3 must give back the original. Then decode this message with your function by trying out all 25 possibilities, and printing each one with its number:

```
Wkh nhb lv xqghu wkh pdw.
```

Which shift makes sense of it? The program only has to print the 25 lines, in the form ` 1: Xli oic mw yrhiv xli qex.` with `%2d`.

::: hint
First turn a letter into a number from 0 to 25. Then add, then take the remainder by 26, and then turn it back. Which remainder does C give for negative numbers?
:::

::: hint
`((n % 26) + 26) % 26` is always from 0 to 25. And for each attempt, begin with a fresh copy of the message. Either copy it with a loop, or simply move the *same* text by one more place each time.
:::

::: solution
```c file=ex5.c
#include <assert.h>
#include <stdio.h>

enum { LETTERS = 26 };

char shift_letter(char c, char first, int places)
{
    int n = (c - first + places % LETTERS + LETTERS) % LETTERS;

    return (char)(first + n);
}

void shift(char text[], int places)
{
    for (int i = 0; text[i] != '\0'; i++) {
        if (text[i] >= 'a' && text[i] <= 'z') {
            text[i] = shift_letter(text[i], 'a', places);
        } else if (text[i] >= 'A' && text[i] <= 'Z') {
            text[i] = shift_letter(text[i], 'A', places);
        }
    }
}

int main(void)
{
    char message[] = "Wkh nhb lv xqghu wkh pdw.";

    assert(shift_letter('X', 'A', 3) == 'A');
    assert(shift_letter('A', 'A', -3) == 'X');
    assert(shift_letter('b', 'a', 53) == 'c');

    for (int i = 1; i < LETTERS; i++) {
        shift(message, 1);
        printf("%2d: %s\n", i, message);
    }
    return 0;
}
```

```output for=ex5.c
 1: Xli oic mw yrhiv xli qex.
 2: Ymj pjd nx zsijw ymj rfy.
 3: Znk qke oy atjkx znk sgz.
 4: Aol rlf pz bukly aol tha.
 5: Bpm smg qa cvlmz bpm uib.
 6: Cqn tnh rb dwmna cqn vjc.
 7: Dro uoi sc exnob dro wkd.
 8: Esp vpj td fyopc esp xle.
 9: Ftq wqk ue gzpqd ftq ymf.
10: Gur xrl vf haqre gur zng.
11: Hvs ysm wg ibrsf hvs aoh.
12: Iwt ztn xh jcstg iwt bpi.
13: Jxu auo yi kdtuh jxu cqj.
14: Kyv bvp zj leuvi kyv drk.
15: Lzw cwq ak mfvwj lzw esl.
16: Max dxr bl ngwxk max ftm.
17: Nby eys cm ohxyl nby gun.
18: Ocz fzt dn piyzm ocz hvo.
19: Pda gau eo qjzan pda iwp.
20: Qeb hbv fp rkabo qeb jxq.
21: Rfc icw gq slbcp rfc kyr.
22: Sgd jdx hr tmcdq sgd lzs.
23: The key is under the mat.
24: Uif lfz jt voefs uif nbu.
25: Vjg mga ku wpfgt vjg ocv.
```

Line 23 is readable, and 23 forwards is the same as 3 backwards. With only 25 possibilities, that is not a secret for long.
:::
:::

## Quiz [Core]

```quiz
Q: How does `printf("%s", s)` know where the text ends?
- [ ] It asks for the size of the array :: It gets only the address, and there is no size in it.
- [ ] It stops at the end of the line :: A string can contain many new lines.
- [x] It prints until it meets a character with the value 0 :: Yes. That is why this mark must never be missing.
why: The end mark takes the place of a length.

Q: A name can have up to 30 letters. How large must the array be?
- [x] 31 :: Yes. 30 letters and the end mark.
- [ ] 30 :: Then there is no room for the end mark.
- [ ] 60, because each character has two bytes :: A `char` has one byte.
why: Always one more than the longest text.

Q: `const char *s = "Hi";` What is `s`?
- [ ] An array of three characters :: That would be `char s[] = "Hi";`.
- [ ] A copy of the text :: Nothing is copied.
- [x] The address of a text that you may only read :: Yes. `s` can later contain the address of another text.
why: The array contains the text itself, and `s` only says where one is.

Q: Why can a buffer overflow be used for an attack?
- [ ] The program becomes slower :: That would be annoying, but not an attack.
- [ ] The attacker can see the source code :: Nobody needs it for that.
- [x] The input can overwrite data that decide where the program goes on :: Yes. Then the attacker decides what is carried out.
why: The bytes that are too many have to go somewhere, and there is something important there.
```

## Summary [Core]

::: summary
- A string is an array of `char` with `'\0'` at the end. It needs one byte more than it has letters.
- Go through it with `for (int i = 0; text[i] != '\0'; i++)`.
- `char s[] = "..."` is an array of your own. `const char *s = "..."` leads to a text that is only read.
- `==` compares addresses and not texts.
- Without a limit, `%s` in `scanf` writes beyond the end of the array. Always write the largest number of letters in front of the `s`.

| To do this | Write this |
|---|---|
| text that can be changed | `char s[20] = "Hello";` |
| fixed text | `const char *s = "Hello";` |
| print it | `printf("%s\n", s);` |
| cut it off after 3 letters | `s[3] = '\0';` |
| read a word safely into `char s[20]` | `scanf("%19s", s)` |
:::

Copying, comparing, measuring: until now, you had to read "there is a function for this" several times. Of course there is. But if you have written each of them yourself once, you will never again forget what they do *not* check. That is what comes next.
