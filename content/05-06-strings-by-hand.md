# Strings by hand

In the years after 2006, owners of the game console Wii could only start programs that the maker, Nintendo, allowed. With each program came a *signature*. It contained a long number, a kind of fingerprint of the program. The console worked out the fingerprint of the program itself, and compared the two numbers. If they were not equal, the program did not start.

The idea was good. If somebody changes one byte of a program, its fingerprint changes completely, and only Nintendo could make a signature for a certain fingerprint.

But some people wanted to run programs of their own on their Wii. They looked at *how* the two numbers were compared. The console used a function for strings. And a function for strings stops, as you know, at the first byte with the value 0. A fingerprint is not a text, though. It can contain any bytes, also a 0, and even right at the beginning. So this was the way in:

1. They could not make a real signature. But they gave their program a false one that consisted only of zeros. When the console calculated the number from it, the result was 0 as well. So its first byte was a 0.
2. They changed their own program a little, again and again, until its fingerprint began with a 0 as well. One of 256 fingerprints does, so that does not take long.
3. The console compared the first bytes: 0 and 0. They were equal.
4. A 0 means "the text ends here". So the function compared *nothing more*, and reported: equal.

```layers alt="The two fingerprints, byte by byte. Both begin with 0. All the bytes after it are different, but the function has already stopped."
From the signature | 0 | 0 | 0 | 0 | ...
Of the program | 0 | 18 | 164 | 55 | ...
Compared? | yes | no | no | no | no
```

So the console started their program. A lock that was well planned stood open, because somebody had used a string function without thinking about what it does inside. So in this chapter, you write the most important ones yourself.

::: goals
- Write functions that measure, copy and compare strings
- Copy a text so that it can never overflow the target
- Store a list of words in a grid of characters
- Read a word from the user safely
:::

## Measuring the length [Core]

How many characters are there before the end mark? Count until you see it:

```c file=length.c
#include <assert.h>
#include <stdio.h>

size_t text_length(const char text[])
{
    size_t n = 0;

    while (text[n] != '\0') {
        n++;
    }
    return n;
}

int main(void)
{
    char name[20] = "Anna";

    assert(text_length("") == 0);
    assert(text_length("a") == 1);
    printf("length %zu, array %zu\n", text_length(name), sizeof name);
    return 0;
}
```

```output for=length.c
length 4, array 20
```

There are two different numbers here, and many mistakes come from mixing them up:

- the **length** of the text: 4. It can change while the program is running.
- the **size** of the array: 20. It is fixed. The longest text that fits has 19 letters.

The end mark is not counted in the length. And notice that measuring takes time: for a text with a million characters, the loop runs a million times. So do not write `i < text_length(text)` into the head of a loop. It would measure anew in each iteration. Ask directly for `text[i] != '\0'`.

## Copying, but safely [Core]

`b = a` does not work for arrays. So you copy one character after the other, *including the end mark*:

```c
void copy_text(char to[], const char from[])    /* dangerous */
{
    size_t i = 0;

    while (from[i] != '\0') {
        to[i] = from[i];
        i++;
    }
    to[i] = '\0';
}
```

That is right, and still dangerous. If `to` is too small, the function writes beyond the end. It cannot even know it, because nobody has told it the size. (The library function `strcpy` works in exactly this way.)

A good copy function gets the size of the target, never writes more, and reports whether everything fitted:

```c file=copy.c
#include <assert.h>
#include <stdbool.h>
#include <stdio.h>

/* Copies as much as fits. to always has an end mark afterwards.
   `to` is the target, and size is the size of this array in bytes. It must be above 0.
   Hands back false if something had to be cut off. */
bool copy_text(char to[], size_t size, const char from[])
{
    size_t i = 0;

    assert(size > 0);
    while (from[i] != '\0' && i < size - 1) {
        to[i] = from[i];
        i++;
    }
    to[i] = '\0';
    return from[i] == '\0';
}

int main(void)
{
    char small[6] = "";

    printf("%d ", copy_text(small, sizeof small, "Anna"));
    printf("[%s]\n", small);
    printf("%d ", copy_text(small, sizeof small, "Peter"));
    printf("[%s]\n", small);
    printf("%d ", copy_text(small, sizeof small, "Christopher"));
    printf("[%s]\n", small);
    return 0;
}
```

```output for=copy.c
1 [Anna]
1 [Peter]
0 [Chris]
```

The last line of the function asks: is `from` at its end? Then everything has been copied, and the answer is `true`. Now go through the three cases. "Peter" has 5 letters and fits exactly. "Christopher" is cut off after 5, and the end mark is in its place. The array is *always* a valid string afterwards. And with `false`, the caller finds out that something is missing. Whether that is bad, only the caller can decide: a name in a list may be cut off, but a file name may not.

`size - 1` leaves one place free for the end mark. This `- 1` is the most frequently forgotten one in the whole world of C.

```flow alt="Copy: is the source at its end? Then set the end mark, everything fitted. If not: is there still room for this character and the end mark? If yes, copy it and go on. If no, set the end mark and report that something was cut off."
Is this the end of `from`? -no-> Is there room in `to` for this character and the end mark? -yes-> Copy one character -> Is this the end of `from`?
Is this the end of `from`? -yes-> Set the end mark. Everything fitted: hand back `true` [good]
Is there room in `to` for this character and the end mark? -no-> Set the end mark. Something was cut off: hand back `false` [bad]
```

::: mental-model Writing on a label
You want to write a name on a label for a jar. If you do not look at the label, you write on past its edge, onto the shelf and onto the neighbouring jar. A careful person looks at the width *first* and stops in time, even if the name is not finished.

**Where this breaks down:** a person sees that the name has been cut off. A program that does not look at the result goes on working with "Chris", as if this were the whole name.
:::

## Comparing [Core]

Two texts are equal if they have the same characters in all places, *and* if they end at the same place:

```c file=equal.c
#include <assert.h>
#include <stdbool.h>
#include <stdio.h>

bool same_text(const char a[], const char b[])
{
    size_t i = 0;

    while (a[i] != '\0' && a[i] == b[i]) {
        i++;
    }
    return a[i] == b[i];
}

int main(void)
{
    assert(same_text("cat", "cat"));
    assert(!same_text("cat", "car"));
    assert(!same_text("cat", "cats"));
    assert(!same_text("cats", "cat"));
    assert(same_text("", ""));
    assert(!same_text("", "x"));
    printf("All tests passed.\n");
    return 0;
}
```

```output for=equal.c
All tests passed.
```

The loop goes on as long as `a` is not at its end and both have the same letter. When it stops, there are only two possibilities. Either it stopped at a difference, or both have arrived at the end mark together. The `return` covers both: are the two characters equal *here*?

Look at "cat" and "cats":

```layers alt="cat and cats, letter by letter. The places 0 to 2 are equal. At place 3, cat has the end mark and cats has an s."
Place | 0 | 1 | 2 | 3 | 4
`a` | c | a | t | \0 |
`b` | c | a | t | s | \0
Equal? | yes | yes | yes | no | -
```

At place 3, one has `'\0'` and the other one has `'s'`. These are different, so the texts are different. You need no special case for different lengths.

Can the loop run beyond the end of `b`? No. If `b` ends, `b[i]` is 0, and `a[i]` is not 0 at this point, so they are different, and the loop stops.

Often you want to know not only *whether* they are different, but *which one comes first* in the alphabet. For that, look at the first place where they differ:

```c file=order.c
#include <stdio.h>

/* below 0: a comes first. 0: equal. above 0: b comes first. */
int compare_texts(const char a[], const char b[])
{
    size_t i = 0;

    while (a[i] != '\0' && a[i] == b[i]) {
        i++;
    }
    return (unsigned char)a[i] - (unsigned char)b[i];
}

int main(void)
{
    printf("%d\n", compare_texts("apple", "banana") < 0);
    printf("%d\n", compare_texts("cat", "cat") == 0);
    printf("%d\n", compare_texts("cats", "cat") > 0);
    printf("%d\n", compare_texts("Zebra", "ant") < 0);
    return 0;
}
```

```output for=order.c
1
1
1
1
```

How does it work? `'a'` has the number 97 and `'b'` 98. For "apple" and "banana", the first letters are already different, and 97 - 98 is -1. That is below 0, so "apple" comes first. And if one word is the beginning of the other one? For "cats" and "cat", the first difference is the `s` and the end mark: 115 - 0 is above 0, so "cat" comes first. (Two `unsigned char`s become `int`s before the subtraction. So the result can be negative.)

The last line of the output may surprise you: "Zebra" comes *before* "ant". The numbers of the characters are compared, and in ASCII, all capital letters come before all small ones. (What are the casts for? Letters such as é are not in ASCII. They are stored in two bytes, and on a PC, these are negative numbers in a `char`. With the casts, they count as numbers above 127.)

The library function `strcmp` works in the same way and gives the same three kinds of answers. Many people fall into this trap: 0 does not mean "no". It means *equal*.

```quiz
Q: `compare_texts(a, b)` gives back 0. What does that mean?
- [ ] They are different, since 0 means false :: 0 is not an answer to "are they equal?" here. It says "no difference".
- [ ] `a` is empty :: An empty text gives 0 only if `b` is empty, too.
- [x] The texts are equal :: Yes. The difference is 0.
why: Think of a subtraction: equal things have the difference 0.
```

## Lists of words [Core]

A word is an array of characters. So a list of words is a grid of characters: one row for each word.

```c file=planets.c
#include <stdio.h>

enum { COUNT = 4, WIDTH = 8 };

int main(void)
{
    char planets[COUNT][WIDTH] = {"Mercury", "Venus", "Earth", "Mars"};

    for (int i = 0; i < COUNT; i++) {
        printf("%d. %s, first letter %c\n", i + 1, planets[i], planets[i][0]);
    }
    return 0;
}
```

```output for=planets.c
1. Mercury, first letter M
2. Venus, first letter V
3. Earth, first letter E
4. Mars, first letter M
```

`planets[i]` is a whole row, so a string. `planets[i][0]` is one letter. All rows are equally wide, and the longest word decides: "Mercury" has 7 letters and needs 8 places. For "Mars", 3 places remain unused.

Here you see it in the memory. A point stands for a byte with the value 0:

```layers alt="Four rows of eight characters: Mercury fills its row with one end mark. Venus, Earth and Mars leave places empty."
row 0 | M | e | r | c | u | r | y | .
row 1 | V | e | n | u | s | . | . | .
row 2 | E | a | r | t | h | . | . | .
row 3 | M | a | r | s | . | . | . | .
```

A grid is a good choice if the words come from the user or if they change. For fixed lists, there is another form that saves space: a list that contains only the *addresses* of the texts. You will meet it in [Part 6](06-06-pointers-to-pointers.md).

## Reading a word safely [Core]

With `%s`, `scanf` skips spaces, then reads characters up to the next space, and adds the end mark. You already know the danger. The number in front of the `s` tells it how many letters it may store:

```c file=read-word.c input="Christopher\n"
#include <stdio.h>

int main(void)
{
    char name[8] = "";

    printf("Name: ");
    if (scanf("%7s", name) != 1) {
        return 1;
    }
    printf("Hello, %s!\n", name);

    int c = getchar();
    if (c != '\n' && c != EOF) {
        printf("(There was more, starting with '%c'.)\n", c);
    }
    return 0;
}
```

```output for=read-word.c
Name: Christopher
Hello, Christo!
(There was more, starting with 'p'.)
```

The number between `%` and `s` is always the size of the array minus 1. Unfortunately, you cannot use a variable or the name of a constant for it. It must be a plain number in the text, as in `"%7s"`. If you change the size of the array, you have to change it by hand as well.

What did not fit stays in the queue, as you know from [Part 3](03-05-repeating-with-while.md). The next `scanf` would take "pher" as the next word. If your program asks for one word per line, throw away the rest of the line, with the loop from Part 3: `while (c != '\n' && c != EOF) { c = getchar(); }`. If you *want* to read several words from one line, do not do that.

A whole line with spaces in it, such as "Ada Lovelace", cannot be read with `%s`. For that, there is `fgets`, in [the chapter on safe input](06-13-safe-input.md).

::: in-firmware Commands over a wire
Many devices have a serial connection for service. A technician types `led on` or `temp?`, and the device answers. The firmware collects the characters in a buffer until the end of the line comes, and then compares it with the commands that it knows. For that, it needs a copy with a limit and a comparison. And whatever arrives, even a thousand random characters, the device must not crash.
:::

## Mistakes everyone makes [Core]

::: mistake Forgetting the end mark
```c file=no-mark.c broken
#include <stdio.h>

int main(void)
{
    char from[] = "cat";
    char to[4] = {'x', 'x', 'x', 'x'};

    for (int i = 0; from[i] != '\0'; i++) {
        to[i] = from[i];
    }
    printf("%c%c%c%c\n", to[0], to[1], to[2], to[3]);
    return 0;
}
```

```output for=no-mark.c
catx
```

**What you see:** `catx`. The last place still has its old value. With `%s`, the output would go on beyond the end of the array.

**Why:** the loop stops *at* the end mark, and so it does not copy it.

**Fixed:** after the loop, set `to[i] = '\0';`. For that, `i` must be declared before the loop.

**How to avoid it:** each function that writes a string ends with a line that sets the mark. If you do not see one, something is wrong.
:::

::: mistake sizeof in place of the length
```c file=sizeof-text.c broken
#include <stdio.h>

int main(void)
{
    char word[20] = "cat";

    for (size_t i = sizeof word; i > 0; i--) {
        printf("%c", word[i - 1] == '\0' ? '.' : word[i - 1]);
    }
    printf("\n");
    return 0;
}
```

```output for=sizeof-text.c
.................tac
```

**What you see:** the word should be printed backwards, but 17 invisible characters come first. (Here they are shown as points.)

**Why:** `sizeof` gives the size of the array, and not the length of the text in it.

**Fixed:** begin with `text_length(word)`.

**How to avoid it:** *size* is about the array, and *length* is about the text. Use these two words in your names, too.
:::

Some shorter ones:

- **`if (compare_texts(a, b))` for "if they are equal".** It is true if they are *different*. Write `== 0`.
- **`scanf("%8s", name)` with `char name[8]`.** One too many, because the end mark is not counted.
- **Going backwards through an empty text.** With `size_t`, `length - 1` is then a gigantic number.
- **Source and target in the same array.** `copy_text(name + 1, ...)` is a form that you will learn in Part 6: it moves a text by one place. But the function writes a letter to a place that it still has to read, and the whole text becomes one single letter. So source and target must be two different arrays.

::: wondering
**Should I use these functions in my programs?** `copy_text`, yes! The library has nothing that does it so clearly. (For now, copy the function into each program that needs it. In [Part 9](09-07-header-files.md), you will put such functions into a file of their own.) For measuring and comparing, take the ones from the library, `strlen` and `strcmp`. They need the line `#include <string.h>`, and [Part 6](06-10-string-functions.md) presents them. The library's functions do the same as yours, but they are much faster, because they look at many bytes at once. In the exercises here, use your own all the same, for practice.

**Why does `copy_text` not simply refuse if the text is too long?** That would also be a good design. It is only important that you decide, and write the decision into the comment.

**And if I want to join two texts?** That is copying, too, only that you begin at the end mark of the first one. It is exercise 4.
:::

::: tip Test with 0, 1, exactly full, and one more
For each function with a text, there are four tests that find nearly all mistakes: the empty text, a text with a single letter, one that fits exactly, and one that is one letter too long. Write them before you write the function.
:::

## Copying in one line [Deeper]

In older programs, you will meet copying in this form:

```c
while ((to[i] = from[i]) != '\0') {
    i++;
}
```

The assignment has a value, namely the character that was copied. This value is compared with the end mark. So the end mark is copied as well, *before* the loop stops, and no line is needed after it. The inner brackets are necessary, because `!=` binds more tightly than `=`.

It is elegant, and it saves one line. But it takes longer to read, and there is no limit in it. Understand it when you see it, and write the longer form.

## Comparing secrets [Deeper]

`same_text` stops at the first difference. For normal texts, that is good. For passwords, it is a leak: if the first letter is right, the function takes a tiny bit longer than if it is wrong. Somebody who can measure this time often enough finds out the password letter by letter. This is called a *timing attack*.

So for secrets, one compares *all* bytes in any case and collects the differences. For that, two bit operators from [Part 4](04-12-bitwise-basics.md) are useful: `a ^ b` is 0 only if both bytes are equal, and `|=` can only add ones and never removes them. So if a single byte is different, `difference` is no longer 0 at the end:

```c file=constant-time.c
#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

bool same_secret(const uint8_t a[], const uint8_t b[], size_t count)
{
    unsigned int difference = 0;

    for (size_t i = 0; i < count; i++) {
        difference |= (unsigned int)(a[i] ^ b[i]);
    }
    return difference == 0;
}

int main(void)
{
    const uint8_t x[4] = {0, 17, 5, 99};
    const uint8_t y[4] = {0, 17, 5, 98};

    assert(same_secret(x, x, 4));
    assert(!same_secret(x, y, 4));
    printf("All tests passed.\n");
    return 0;
}
```

```output for=constant-time.c
All tests passed.
```

It gets the number of bytes and does not stop at a 0. So it would also have closed the hole in the game console.

## What the library promises [Expert]

- `strcmp` compares the characters as `unsigned char`, as in our function. The standard promises only the *sign* of the result and not the value. So never write `== -1`.
- `strcpy` and similar functions require that source and target do not overlap. Otherwise, the behaviour is undefined.
- `strncpy` does not do what its name suggests. It fills the rest of the target with zeros, and if the source is too long, it sets *no* end mark. It was made for fields of a fixed width in the files of old Unix systems. For normal copying, it is the wrong tool.
- `strlcpy`, a function similar to our `copy_text`, comes from OpenBSD, a relative of Linux. Since version 2.38, *glibc* has it as well, the C library of Linux, but it is not part of the C standard.
- In real libraries, `strlen` reads 16 or 32 bytes at once, also beyond the end mark. It may do that, because it is written for one particular processor, and it makes sure that it never touches memory that does not belong to the program. In your own C code, this would be undefined behaviour.

## Exercises [Core]

Save your answers in `my-work/05-06/`, and check them from there with
`python3 ../../tools/try.py 05-06 1`.

::: exercise 1 Predict, then change
What does this program print?

```c file=ex1-start.c
#include <stdio.h>

int main(void)
{
    char words[3][6] = {"one", "two", "three"};

    words[1][0] = 'T';
    words[2][2] = '\0';
    printf("%s %s %s\n", words[0], words[1], words[2]);
    printf("%c%c%c\n", words[0][2], words[1][2], words[2][4]);
    return 0;
}
```

```output for=ex1-start.c predict
one Two th
eoe
```

Save it as `ex1.c`, and replace the second assignment by one or more others, so that the first line ends with `there`.

::: hint
For the prediction: `words[2][2] = '\0'` cuts the text off after "th". But the letters behind it are still in the array. So `words[2][4]` still contains its letter.
:::

::: hint
For the change: "three" and "there" differ in two places, but both have 5 letters. So one assignment is not enough: add a second one.
:::

::: solution
```c file=ex1.c
#include <stdio.h>

int main(void)
{
    char words[3][6] = {"one", "two", "three"};

    words[1][0] = 'T';
    words[2][2] = 'e';
    words[2][3] = 'r';
    printf("%s %s %s\n", words[0], words[1], words[2]);
    printf("%c%c%c\n", words[0][2], words[1][2], words[2][4]);
    return 0;
}
```

```output for=ex1.c
one Two there
eoe
```
:::
:::

::: exercise 2 Complete starts_with
`starts_with` should say whether a text begins with another one. Every text begins with the empty text. Save the program as `ex2.c` and complete the function.

```c file=ex2-starter.c starter
#include <assert.h>
#include <stdbool.h>
#include <stdio.h>

bool starts_with(const char text[], const char start[])
{
    return false;
}

int main(void)
{
    assert(starts_with("temperature", "temp"));
    assert(starts_with("temp", "temp"));
    assert(!starts_with("tea", "temp"));
    assert(!starts_with("tem", "temp"));
    assert(starts_with("anything", ""));
    assert(!starts_with("", "a"));
    printf("All tests passed.\n");
    return 0;
}
```

::: hint
Which of the two texts decides when you are finished?
:::

::: hint
Go through `start` up to its end mark. As soon as one character is different, the answer is no. What happens if `text` is shorter? Then its end mark is different from the letter.
:::

::: solution
```c file=ex2.c
#include <assert.h>
#include <stdbool.h>
#include <stdio.h>

bool starts_with(const char text[], const char start[])
{
    for (size_t i = 0; start[i] != '\0'; i++) {
        if (text[i] != start[i]) {
            return false;
        }
    }
    return true;
}

int main(void)
{
    assert(starts_with("temperature", "temp"));
    assert(starts_with("temp", "temp"));
    assert(!starts_with("tea", "temp"));
    assert(!starts_with("tem", "temp"));
    assert(starts_with("anything", ""));
    assert(!starts_with("", "a"));
    printf("All tests passed.\n");
    return 0;
}
```

```output for=ex2.c
All tests passed.
```
:::
:::

::: exercise 3 Repair the reversed word
This program should turn a word round in its own array and print `stressed` as `desserts`. There are three mistakes. Save it as `ex3.c`.

```c file=ex3-starter.c starter
#include <stdio.h>

void reverse(char text[])
{
    size_t length = sizeof text;

    for (size_t i = 0; i < length; i++) {
        char kept = text[i];

        text[i] = text[length - i];
        text[length - i] = kept;
    }
}

int main(void)
{
    char word[20] = "stressed";

    reverse(word);
    printf("%s\n", word);
    return 0;
}
```

::: hint
GCC warns about the first mistake. For the second one, work out which index the last letter has.
:::

::: hint
If you go through the whole word, everything is turned round twice. How far do you have to go?
:::

::: solution
```c file=ex3.c
#include <stdio.h>

size_t text_length(const char text[])
{
    size_t n = 0;

    while (text[n] != '\0') {
        n++;
    }
    return n;
}

void reverse(char text[])
{
    size_t length = text_length(text);

    for (size_t i = 0; i < length / 2; i++) {
        char kept = text[i];

        text[i] = text[length - 1 - i];
        text[length - 1 - i] = kept;
    }
}

int main(void)
{
    char word[20] = "stressed";

    reverse(word);
    printf("%s\n", word);
    return 0;
}
```

```output for=ex3.c
desserts
```
:::
:::

::: exercise 4 From an empty file
Write a function `bool append_text(char to[], size_t size, const char more[])`. It adds `more` at the end of the text that is already in `to`. `size` is the size of the array `to`. If not everything fits, it adds as much as possible, and hands back `false`. There must always be an end mark at the end.

Test it with `assert` for a text that fits exactly and for one that is a letter too long. Then build the text `Ada Lovelace` in an array with 13 places from `Ada`, a space and `Lovelace`, and print it. Save the program as `ex4.c`.

::: hint
First find the end of the text in `to`. There is a function in this chapter that tells you.
:::

::: hint
Then copy as in `copy_text`, but with two indexes: one for reading, which begins at 0, and one for writing, which begins at the old end.
:::

::: solution
```c file=ex4.c
#include <assert.h>
#include <stdbool.h>
#include <stdio.h>

bool append_text(char to[], size_t size, const char more[])
{
    size_t end = 0;
    size_t i = 0;

    while (to[end] != '\0') {
        end++;
    }
    assert(end < size);

    while (more[i] != '\0' && end < size - 1) {
        to[end] = more[i];
        end++;
        i++;
    }
    to[end] = '\0';
    return more[i] == '\0';
}

int main(void)
{
    char full[5] = "ab";
    char short_one[4] = "ab";
    char name[13] = "Ada";

    assert(append_text(full, sizeof full, "cd"));
    assert(full[3] == 'd' && full[4] == '\0');
    assert(!append_text(short_one, sizeof short_one, "cd"));
    assert(short_one[2] == 'c' && short_one[3] == '\0');

    bool ok = append_text(name, sizeof name, " ") && append_text(name, sizeof name, "Lovelace");
    assert(ok);
    printf("%s\n", name);
    return 0;
}
```

```output for=ex4.c
Ada Lovelace
```
:::
:::

::: challenge 5 The class list
Write a program that reads up to 10 names, one word each with at most 15 letters. The word `end` or the end of the input finishes the list. Then it prints the names in alphabetical order, one on each line.

```
Names (end to finish): Mia Tom Ada Ben end
Ada
Ben
Mia
Tom
```

Here, all names may stand on one line, so do not throw away the rest of a line. Use a grid with 10 rows and `WIDTH` columns for the names (`enum { MAX = 10, WIDTH = 16 };`), `compare_texts` for the order, and [the sorting method from the chapter on arrays and functions](05-03-arrays-and-functions.md). If somebody types a name that is too long, it does not matter if the rest is taken as the next name.

::: hint
To exchange two names, you need a third array and three calls of `copy_text`. (A row such as `list[a]` is a normal string.) Write a function for it: `void swap_rows(char list[][WIDTH], size_t a, size_t b)`.
:::

::: hint
Do not count `end` as a name. Read into a separate array first, check it, and only then copy it into the grid.
:::

::: solution
```c file=ex5.c input="Mia Tom Ada Ben end\n"
#include <assert.h>
#include <stdbool.h>
#include <stdio.h>

enum { MAX = 10, WIDTH = 16 };

int compare_texts(const char a[], const char b[])
{
    size_t i = 0;

    while (a[i] != '\0' && a[i] == b[i]) {
        i++;
    }
    return (unsigned char)a[i] - (unsigned char)b[i];
}

void copy_text(char to[], size_t size, const char from[])
{
    size_t i = 0;

    assert(size > 0);
    while (from[i] != '\0' && i < size - 1) {
        to[i] = from[i];
        i++;
    }
    to[i] = '\0';
}

void swap_rows(char list[][WIDTH], size_t a, size_t b)
{
    char kept[WIDTH] = "";

    copy_text(kept, WIDTH, list[a]);
    copy_text(list[a], WIDTH, list[b]);
    copy_text(list[b], WIDTH, kept);
}

void sort_names(char list[][WIDTH], size_t count)
{
    for (size_t i = 0; i < count; i++) {
        size_t first = i;

        for (size_t k = i + 1; k < count; k++) {
            if (compare_texts(list[k], list[first]) < 0) {
                first = k;
            }
        }
        if (first != i) {
            swap_rows(list, i, first);
        }
    }
}

int main(void)
{
    char names[MAX][WIDTH] = {""};
    char word[WIDTH] = "";
    size_t count = 0;

    printf("Names (end to finish): ");
    while (count < MAX && scanf("%15s", word) == 1 && compare_texts(word, "end") != 0) {
        copy_text(names[count], WIDTH, word);
        count++;
    }

    sort_names(names, count);
    for (size_t i = 0; i < count; i++) {
        printf("%s\n", names[i]);
    }
    return 0;
}
```

```output for=ex5.c
Names (end to finish): Mia Tom Ada Ben end
Ada
Ben
Mia
Tom
```

```output for=ex5.c input="Tom Tim Tom Ann Ti end\n"
Names (end to finish): Tom Tim Tom Ann Ti end
Ann
Ti
Tim
Tom
Tom
```
:::
:::

## Quiz [Core]

```quiz
Q: `char s[10] = "sun";` Which numbers do `text_length(s)` and `sizeof s` give?
- [x] 3 and 10 :: Yes. The length belongs to the text, and the size belongs to the array.
- [ ] 3 and 3 :: `sizeof` looks at the array, and that has 10 places.
- [ ] 4 and 10 :: The end mark is not counted in the length.
why: Length and size are two different things.

Q: You copy into an array with 8 places. How many letters can you copy at most?
- [x] 7 :: Yes. The last place belongs to the end mark.
- [ ] 8 :: Then there is no end mark, and it is not a string.
- [ ] 9 :: This is even beyond the end.
why: `size - 1`.

Q: `char list[5][12];` is a list of words. What is `list[2]`?
- [ ] A single character :: That would be `list[2][0]`, for example.
- [ ] The first two words :: An index chooses exactly one row.
- [x] The third word :: Yes, a whole row, and so a string.
why: The first index chooses the row, and each row is a string.

Q: Two fingerprints of 20 bytes each are to be compared. Why is a string function wrong for that?
- [x] It stops at the first byte with the value 0, and a fingerprint can contain one :: Yes. Then it would not look at the rest.
- [ ] It is too slow :: Speed is not the point.
- [ ] It can only compare letters and digits :: It compares any bytes, but only up to a certain one.
why: String functions are for texts. For other bytes, hand over the number of bytes.
```

## Summary [Core]

::: summary
- The length is counted up to the end mark. The size belongs to the array, and it is at least 1 larger.
- Copy with a limit, always set the end mark, and report if something was cut off.
- Two texts are equal if all characters *and* the end are the same. For the order, look at the first difference.
- A list of words is a grid of `char`. Each row is a string.
- Read words with a limit: `%7s` for an array with 8 places.

| To do this | Write this |
|---|---|
| length | `while (s[n] != '\0') { n++; }` |
| copy safely (`to` is an array of this function, not a parameter) | `copy_text(to, sizeof to, from)` |
| are they equal? | `same_text(a, b)`, or `strcmp(a, b) == 0` |
| list of 10 words, all empty at first | `char list[10][16] = {""};` |
| read a word | `char w[16] = ""; if (scanf("%15s", w) != 1) { ... }` |
:::

That completes Part 5. You can store many values, search through them, sort them and turn them into texts. In the wrap-up, the thermostat gets a memory: it will show you how the temperature has changed over the last hours.
