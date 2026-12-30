# Binary and hex

How far can you count on the fingers of one hand? Five, if every raised finger counts as one. But there is
a way to count to 31 on one hand. Let each finger stand for a different number: the thumb for 1, and the next
fingers for 2, 4, 8 and 16. To show a number, raise the fingers that add up to it:

| You raise | You show |
|---|---|
| the thumb | 1 |
| the thumb and the next finger | 1 + 2 = 3 |
| the thumb and the middle finger | 1 + 4 = 5 |
| all five | 1 + 2 + 4 + 8 + 16 = 31 |

A computer counts in this second way. It has no fingers, but it has billions of tiny parts that are either
on or off. In this chapter you will learn to read its numbers, and to write them in a short form that
programmers use every day.

::: goals
- Read a binary number, and write a small number in binary
- Say what a bit and a byte are, and how many values each can hold
- Translate between binary and hexadecimal without calculating
- Recognise `0x` numbers when you meet them in C, in messages and in documents
:::

You need only simple calculating here, such as 8 + 4 or 13 - 8. Take a pencil and some paper: this chapter is easier to do than to read.

## Bits [Core]

The parts inside a computer have two states. A tiny piece of memory either holds an electrical charge or it
does not. People write these two states as 1 and 0.

One such 0 or 1 is a **bit**, short for "binary digit". It is the smallest piece of information there is: yes or
no, on or off.

One bit is not much. But every extra bit doubles the number of patterns you can make:

| Bits | Patterns | How many |
|---|---|---|
| 1 | `0` `1` | 2 |
| 2 | `00` `01` `10` `11` | 4 |
| 3 | `000` `001` `010` `011` `100` `101` `110` `111` | 8 |
| 4 | | 16 |
| 8 | | 256 |

To store a number, the computer needs a rule that says which pattern stands for which number. The next section shows
the usual rule. It works like our ordinary numbers.

## Reading binary [Core]

Think about what 253 means. It is not 2 + 5 + 3. Each place has its own value: there are 2 hundreds, 5 tens and
3 ones. Going to the left, each place is worth **ten times** as much as the one before. That is the *decimal*
system, and it has ten digits, 0 to 9.

**Binary** works in the same way, with two digits instead of ten. Going to the left, each place is worth
**twice** as much:

| Place value | 8 | 4 | 2 | 1 |
|---|---|---|---|---|
| `1101` | 1 | 1 | 0 | 1 |

To read the number, add up the places that hold a 1. Here that is 8 + 4 + 1 = 13. So the binary number
`1101` and the ordinary number 13 are two ways of writing the same number.

::: mental-model Light switches
Imagine a row of light switches, each with a number painted above it: 8, 4, 2, 1. A switch that is on adds
its number to the total. A switch that is off adds nothing. To read a binary number, walk along the row and
add the numbers of the switches that are on.

**Where this breaks down:** switches stay as you left them, but computer memory loses its bits without power.
And the painted numbers are only an agreement. The same bits can also stand for a letter, or for a part of
a picture. The bits themselves do not say what they mean.
:::

The hand from the beginning of this chapter is a row of five such switches. A raised finger is a 1, and all five
together, `11111`, make 31.

```quiz
Q: The binary number `1010` is which decimal number?
- [x] 10 :: Yes. 8 + 2 = 10.
- [ ] One thousand and ten :: That would be the decimal number 1010. In binary, the places are worth 8, 4, 2 and 1.
- [ ] 5 :: That is `0101`, or 4 + 1. You read the places from the wrong end. The 1 is on the right.
why: Write 8, 4, 2, 1 above the digits, and add the ones that have a 1 below them.
```

## Writing binary [Core]

To go the other way, first write down the places: 1, 2, 4, 8, 16 and so on. Stop before a place becomes larger than your number.
For 13, you need 8, 4, 2 and 1, because 16 is already too large. Then start with the largest of them, and ask the same question for each
place: does it fit into what is left?

```flow alt="Take the largest place. Does it fit into what is left? Yes: write 1 and subtract it. No: write 0. Then take the next smaller place and ask again, until the last place is done."
Take the largest place -> Does it fit into what is left? -yes-> Write `1`, and subtract the place -> Take the next smaller place
Does it fit into what is left? -no-> Write `0` -> Take the next smaller place -> Does it fit into what is left?
```

This is the way for 13:

| Place | Does it fit? | Write | What is left |
|---|---|---|---|
| 8 | 8 fits into 13 | `1` | 13 - 8 = 5 |
| 4 | 4 fits into 5 | `1` | 5 - 4 = 1 |
| 2 | 2 does not fit into 1 | `0` | 1 |
| 1 | 1 fits into 1 | `1` | 0 |

Read the column "Write" from top to bottom: `1101`. When you reach the last place, nothing should be left.
If something is, you made a mistake or you need more places.

You can check yourself in the terminal. The shell can calculate inside `$(( ))`, and `2#` in front of a number
tells it that the number is binary:

```console
$ echo $((2#1101))
13
```

This is a feature of the shell, not of C.

Now try it with eight places. Click on the bits until the number is right:

```bits
prompt: Make the number 77. The places are worth 128, 64, 32, 16, 8, 4, 2 and 1.
width: 8
value: 0x00
goal: 0x4D
```

128 does not fit, so its bit stays 0. 64 fits, and then 13 is left. You know the bits for 13 already: `1101`. They belong in
the four places on the right. The places 32 and 16 between them stay 0. So the answer is `01001101`.

Look only at the ordinary number behind the `=`. It changes with each click, and it should become 77. The rest is for later chapters:

- `0x4D` is the same number in another form. You will meet it further down on this page.
- The small numbers above the bits, 7 to 0, are only names for the places, counted from the right. They are not the values.
- You may see a line about "signed" numbers. Those are numbers that can be negative. [Part 4](04-07-how-integers-are-stored.md)
  explains them.

## Bytes [Core]

Computers rarely handle single bits. They work with groups of eight. Such a group is called a **byte**.

Eight bits make 256 patterns. As numbers, they go from `00000000`, which is 0, to `11111111`, which is
128 + 64 + 32 + 16 + 8 + 4 + 2 + 1 = 255. The largest number is 255 and not 256, because zero is one of the
patterns.

You have met this limit before. The exit status of a program goes from 0 to 255 on Linux, because Linux keeps only one
byte of it.

For larger numbers, the computer puts several bytes together:

| Bytes | Bits | Patterns |
|---|---|---|
| 1 | 8 | 256 |
| 2 | 16 | 65,536 |
| 4 | 32 | more than 4 billion |
| 8 | 64 | about 18 billion billion |

What happens if a number does not fit into its bytes? The result is wrong, or worse, and this has caused many real bugs.
[Part 4](04-06-integer-types-and-limits.md) is about it.

Sizes of files and memory are given in bytes. When you typed `wc -c hello.c` in the last chapters, the answer
was the number of bytes in the file. A *kilobyte* is about a thousand bytes, a *megabyte* about a million, and a
*gigabyte* about a billion.

## Hexadecimal [Core]

Binary is good for computers, but hard to read for people. Compare `10110101` with `10110001`. Did you see the
difference at once? In a row of 32 bits, nobody would.

Decimal numbers are easy to read, but they hide the bits. The first of these two numbers is 181 in decimal. If you see only "181",
you cannot tell which of its bits are on. Programmers want something short that still shows the bits. The answer is **hexadecimal**, or *hex* for
short.

Hex has sixteen digits. The first ten are the ones you know. For the rest, people took letters:

| Decimal | Hex | Binary | | Decimal | Hex | Binary |
|---|---|---|---|---|---|---|
| 0 | `0` | `0000` | | 8 | `8` | `1000` |
| 1 | `1` | `0001` | | 9 | `9` | `1001` |
| 2 | `2` | `0010` | | 10 | `a` | `1010` |
| 3 | `3` | `0011` | | 11 | `b` | `1011` |
| 4 | `4` | `0100` | | 12 | `c` | `1100` |
| 5 | `5` | `0101` | | 13 | `d` | `1101` |
| 6 | `6` | `0110` | | 14 | `e` | `1110` |
| 7 | `7` | `0111` | | 15 | `f` | `1111` |

Why sixteen? Because four bits make exactly sixteen patterns. So **one hex digit stands for exactly four
bits**, and one byte is always two hex digits. So you can translate with the table alone, without
calculating.

From binary to hex, split the bits into groups of four, starting at the right. Then treat each group as a small number of its own, with
the places 8, 4, 2 and 1, or look it up in the table:

```layers alt="The byte 10110101 in two groups of four bits. The left group 1011 is 8 + 2 + 1 = 11, which is the hex digit b. The right group 0101 is 4 + 1 = 5, which is the hex digit 5. Together: b5."
The bits, in two groups | `1011` | `0101`
Each group as a number | 8 + 2 + 1 = 11 | 4 + 1 = 5
Each number as a hex digit | `b` | `5`
```

So `10110101` is `b5` in hex.

From hex to binary, go back: write four bits for each digit. `3c` is `0011` and `1100`, so `00111100`.

### The 0x in front

Is `10` ten or sixteen? You cannot tell by looking at it. So C, and many other languages and documents, write `0x` in
front of a hex number. `10` is ten, and `0x10` is sixteen. The `0x` itself has no value. It only says that the digits after it are
hex digits.
Capital letters mean the same as small ones: `0xB5` is `0xb5`.

How do you get the decimal value? In decimal, each place is worth ten times as much as the one to its right. In binary, it is
twice as much. In hex, with its sixteen digits, it is sixteen times as much:

| Place value | 256 | 16 | 1 | Value |
|---|---|---|---|---|
| `0x10` | | 1 | 0 | 1 x 16 + 0 = 16 |
| `0xb5` | | b, which is 11 | 5 | 11 x 16 + 5 = 181 |
| `0x105` | 1 | 0 | 5 | 1 x 256 + 0 x 16 + 5 = 261 |

The shell can check that, too:

```console
$ echo $((0xb5))
181
$ printf '%x\n' 181
b5
```

The second command goes the other way, from decimal to hex. Type it exactly like this, and change only the number at the end.
This `printf` is a command of the shell. It is related to the one in C, but it is not the same. You will learn what
`%x` means [when you print numbers in C](02-03-printing-with-printf.md).

```quiz
Q: What is `0x2f` in binary?
- [ ] `11110010` :: The digits are swapped. `2` comes first, so its four bits come first.
- [x] `00101111` :: Yes. `2` is `0010`, and `f` is `1111`.
- [ ] `10111` :: Each hex digit needs four bits, also when they begin with zeros. `2` is `0010`, and `f` is `1111`.
why: Translate digit by digit, four bits each, in the same order.

Q: How many bytes is `0xdeadbeef`?
- [ ] 8 :: It has eight hex digits, but two digits make one byte.
- [ ] 32 :: That is the number of bits.
- [x] 4 :: Right. Two hex digits for each byte: `de`, `ad`, `be`, `ef`.
why: One hex digit is four bits, and two hex digits are one byte.
```

## See real bytes [Core]

Everything in a file is bytes, also text. Here is a tiny file with three characters. (If you make it
yourself, press Enter after the `!`.)

```text file=hi.txt
Hi!
```

The command `od` shows the bytes of a file. `-tx1` asks for hex, one byte at a time. Normally, `od` also prints at the start of
each line how many bytes came before it. `-An` leaves that out:

```console
$ cat hi.txt
Hi!
$ od -An -tx1 hi.txt
 48 69 21 0a
```

Four bytes. By a common agreement, called ASCII, `48` stands for `H`, `69` for `i` and `21` for `!`. And what is the
last one, `0a`? It is the new line at the end. The `\n` that you type in C becomes this one byte. Now you see that
a new line is not an empty space on the screen. It is a real character in the file.

So a file of text and a file of machine code are made of the same stuff. The difference is only in how somebody reads
them. The chapter on [characters](02-06-characters.md) comes back to this.

::: tip Learn four numbers
You do not need the whole table by heart. Remember `8` = `1000`, `a` = `1010`, `c` = `1100` and `f` = `1111`. You find the
others by counting up or down from there: `b` comes after `a`, so it is `1011`. After a few weeks you will know them all.
:::

::: fun-fact Older than computers
Gottfried Wilhelm Leibniz, a German scholar, worked on binary numbers in 1679. In 1703, the academy of sciences in Paris
received his paper about them. There were no computers yet, so he could not use these numbers for anything practical. He
liked them because all numbers can be made from only 0 and 1.

The words *bit* and *byte* are much younger. *Bit* was suggested by John Tukey, and it appeared in a famous paper by
Claude Shannon in 1948. *Byte* came from Werner Buchholz at IBM in 1956. It sounds like the English word *bite*. He wrote it with a
`y` on purpose. If somebody forgets the `e` in *bite*, it becomes *bit*, and that would be a different thing.
:::

## Mistakes everyone makes [Core]

::: mistake Reading a hex number as a decimal one
**What you see:** somebody writes a program for a lamp that hangs on a small computer. The document of the lamp says: "To switch it
on, send the number 0x20." The programmer sends 20. The lamp stays dark, and there is no error message.

**Why:** `0x20` is 2 x 16 = 32. The number 20 has completely different bits:

| Number | Bits |
|---|---|
| `0x20`, or 32 | `00100000` |
| 20, or `0x14` | `00010100` |

**Fixed:** copy the `0x` as well. C understands it.

**How to avoid it:** always write the `0x`. When you read it aloud, say "hex two zero", not "twenty".
:::

::: mistake Forgetting the zeros at the front of a group
You want to translate `0x105` into binary. You translate each digit: `1` is `1`, `0` is `0`, and `5` is `101`. Then you write
the three results next to each other: `10101`.

**What you see:** a number that is far too small. `10101` is 21, but `0x105` is 261.

**Why:** each hex digit needs exactly four bits, also when it is small.

**Fixed:** `0001 0000 0101`.

**How to avoid it:** count. Three hex digits must give twelve bits. When you have finished, you may drop the zeros at the left
end of the whole number, because they add nothing: `1 0000 0101`. All other zeros must stay.
:::

Some shorter ones:

- **Grouping from the left.** If you split `101101` from the left, you get `1011` and `01`, and so `0xb1`, which is wrong. Begin at the
  right: `10` and `1101`. The group on the left gets extra zeros: `0010 1101`, so `0x2d`.
- **Thinking that a byte goes up to 256.** There are 256 values, but they start at 0. The largest is 255.
- **The letter O instead of a zero.** `Ox10` begins with a letter, so GCC does not see a number. It reports an error.

::: wondering
**Does the computer store hex?** No. It stores bits. Hex and decimal are ways to show them to people. `0xb5` and 181 are
the same byte.

**Why eight bits in a byte?** It turned out to be practical: with 256 patterns, there is enough room for all letters, digits and
signs of English. On some early computers, a byte had six or nine bits. Today practically every computer uses eight.

**Will I have to calculate like this all the time?** No. The shell and GCC do it for you. But you will read hex often, and
when you write firmware, single bits switch real things on and off.
:::

## A thousand or 1024? [Deeper]

If you multiply ten twos together, you get 1024. That is close to a thousand, so people began to call 1024 bytes a
kilobyte. Others used the word for exactly 1000 bytes, as in *kilometre*. Both uses are still alive.

To be exact, there are separate names for the powers of two:

| Name | Bytes | Name | Bytes |
|---|---|---|---|
| kilobyte, kB | 1,000 | kibibyte, KiB | 1,024 |
| megabyte, MB | 1,000,000 | mebibyte, MiB | 1,048,576 |
| gigabyte, GB | 1,000,000,000 | gibibyte, GiB | 1,073,741,824 |

This explains a common surprise. A disk sold as 500 GB appears in Windows as about 465 GB. Nothing is missing:

- The maker means 500 x 1,000,000,000 bytes.
- Windows divides these 500,000,000,000 bytes by 1,073,741,824, the number for GiB in the table, and gets about 465. But it writes
  "GB" behind the number.

This book writes KiB and MiB when it means 1024 and 1024 x 1024. The documents that describe chips often write KB for 1024.

## Octal, the third system [Expert]

There is also **octal**, with the eight digits 0 to 7. Three bits make eight patterns, so each octal digit stands for three bits.
The places are worth 1, 8, 64 and so on. You will meet octal in two places.

Linux uses it for the *permissions* of files, which say who may read (`r`), write (`w`) and run (`x`) a file. Each of the
three is one bit, 1 for yes and 0 for no. So `rwx` is `111`, or 7, and `r-x` is `101`, or 5. The permissions `rwxr-xr-x` are three
groups of three: `rwx` for the owner, `r-x` for a group of users, and `r-x` for everybody else. So the octal number is 755.

In C, a number is octal if it starts with `0` and the next character is a digit, not an `x`. So `010` in C is not ten but eight:
1 x 8 + 0. GCC does not warn you. The shell follows the same rule:

```console
$ echo $((010))
8
```

So never put zeros in front of a decimal number in C. People like to do it to make numbers equally long, such as 008, 009, 010.

## Exercises [Core]

Save your answers in `my-work/01-06/`, and check them from there with
`python3 ../../tools/try.py 01-06 1`. In these exercises, you calculate on paper, and your program only prints the results. The
script then tells you whether they are right.

::: exercise 1 Predict, then change
What does this program print? (It is as easy as it looks.) Save it as `ex1.c`. Then work out on paper what each binary number means.

```c file=ex1-start.c
#include <stdio.h>

int main(void)
{
    printf("0011 is ?\n");
    printf("0110 is ?\n");
    printf("1001 is ?\n");
    return 0;
}
```

```output for=ex1-start.c predict
0011 is ?
0110 is ?
1001 is ?
```

Replace each question mark with the decimal number. You will notice a pattern. Continue it with two more lines in the
same form, for the next two numbers.

::: hint
The numbers are 3, 6 and 9, so the next two are 12 and 15. 12 is 8 + 4. Which switches are on?
:::

::: hint
15 is the largest number that fits into four bits.
:::

::: solution
```c file=ex1.c
#include <stdio.h>

int main(void)
{
    printf("0011 is 3\n");
    printf("0110 is 6\n");
    printf("1001 is 9\n");
    printf("1100 is 12\n");
    printf("1111 is 15\n");
    return 0;
}
```

```output for=ex1.c
0011 is 3
0110 is 6
1001 is 9
1100 is 12
1111 is 15
```
:::
:::

::: exercise 2 Complete the table
This program should print a small table of bytes in decimal, hex and binary. The first line is done. Save it as `ex2.c`
and replace each question mark.

```c file=ex2-starter.c starter
#include <stdio.h>

int main(void)
{
    printf("10 = 0x0a = 00001010\n");
    printf("16 = 0x?? = ????????\n");
    printf("60 = 0x?? = ????????\n");
    printf("255 = 0x?? = ????????\n");
    return 0;
}
```

::: hint
Begin with the binary number, and use the places 128, 64, 32, 16, 8, 4, 2 and 1.
:::

::: hint
60 is 32 + 16 + 8 + 4. Split the eight bits into two groups of four, and look up each group.
:::

::: solution
```c file=ex2.c
#include <stdio.h>

int main(void)
{
    printf("10 = 0x0a = 00001010\n");
    printf("16 = 0x10 = 00010000\n");
    printf("60 = 0x3c = 00111100\n");
    printf("255 = 0xff = 11111111\n");
    return 0;
}
```

```output for=ex2.c
10 = 0x0a = 00001010
16 = 0x10 = 00010000
60 = 0x3c = 00111100
255 = 0xff = 11111111
```
:::
:::

::: exercise 3 Correct the facts
This program compiles and runs, but all four statements are wrong. Save it as `ex3.c`. Change only the last number in each
line.

```c file=ex3-starter.c starter
#include <stdio.h>

int main(void)
{
    printf("Binary 1010 is 12\n");
    printf("Hex 0x10 is 10\n");
    printf("The largest byte is 256\n");
    printf("Hex 0x1f is 25\n");
    return 0;
}
```

::: hint
In hex, the second place from the right is worth 16.
:::

::: hint
`0x1f` is 1 x 16 + 15.
:::

::: solution
```c file=ex3.c
#include <stdio.h>

int main(void)
{
    printf("Binary 1010 is 10\n");
    printf("Hex 0x10 is 16\n");
    printf("The largest byte is 255\n");
    printf("Hex 0x1f is 31\n");
    return 0;
}
```

```output for=ex3.c
Binary 1010 is 10
Hex 0x10 is 16
The largest byte is 255
Hex 0x1f is 31
```

The compiler could not help you here. It checks the C code, not what the text says.
:::
:::

::: exercise 4 From an empty file
Write a program `ex4.c` that prints the numbers from 5 down to 0 in binary. Work them out yourself, and use one `printf` for each. Use three digits on each line, so that the first line is `101`.
After the last number, print `Lift-off!`.

::: hint
Write the six numbers on paper first, with the places 4, 2 and 1.
:::

::: hint
The second line is `100`, and the last number is `000`.
:::

::: solution
```c file=ex4.c
#include <stdio.h>

int main(void)
{
    printf("101\n");
    printf("100\n");
    printf("011\n");
    printf("010\n");
    printf("001\n");
    printf("000\n");
    printf("Lift-off!\n");
    return 0;
}
```

```output for=ex4.c
101
100
011
010
001
000
Lift-off!
```
:::
:::

::: challenge 5 A secret message
These are the bytes of a short text, in hex:

`22 43 20 69 73 20 66 75 6e 22 0a`

Work out the text with this part of the ASCII table, and write a program that prints exactly these bytes.

| Byte | Character | Byte | Character |
|---|---|---|---|
| `0a` | new line | `66` | f |
| `20` | space | `69` | i |
| `22` | " | `6e` | n |
| `43` | C | `73` | s |
| | | `75` | u |

::: hint
The first and the last character that you can see are the same. In C you write `\"` for each of them.
:::

::: hint
Write the text on paper first. It has three words.
:::

::: hint
To check the bytes of your program's output, type `./ex5 | od -An -tx1`. The sign `|` sends the output of one command to another.
:::

::: solution
```c file=ex5.c
#include <stdio.h>

int main(void)
{
    printf("\"C is fun\"\n");
    return 0;
}
```

```output for=ex5.c
"C is fun"
```

These are the bytes of its output:

```console setup="gcc ex5.c -o ex5"
$ ./ex5 | od -An -tx1
 22 43 20 69 73 20 66 75 6e 22 0a
```
:::
:::

## Quiz [Core]

```quiz
Q: How many different values can a byte hold?
- [x] 256 :: Yes: 0 to 255.
- [ ] 255 :: That is the largest value. Zero is a value, too.
- [ ] 8 :: That is the number of bits.
why: Each extra bit doubles the number of patterns, and eight doublings give 256.

Q: Which number is the largest?
- [ ] `0x20` :: That is 32.
- [ ] 30 :: Thirty is less than `0x20`, which is 32.
- [x] `0x2a` :: Yes. 2 x 16 + 10 = 42.
why: Bring them to the same form first: 32, 30 and 42.

Q: You add a 0 at the right end of a binary number, so `101` becomes `1010`. What happens to its value?
- [ ] It stays the same :: Zeros at the *left* change nothing. A zero at the right moves every digit to a higher place.
- [x] It doubles :: Yes. Every 1 is now in a place worth twice as much: 5 becomes 10.
- [ ] It becomes ten times as large :: That happens in decimal, where each place is worth ten times the one before.
why: In binary, each place to the left is worth twice as much.

Q: Why do programmers like hex?
- [ ] The computer stores numbers in hex :: The computer stores bits.
- [ ] Hex numbers use less memory :: The number in memory is the same. Only the way it is written differs.
- [x] It is short, and each digit shows exactly four bits :: Yes. You can see the bits without calculating.
why: Sixteen is the number of patterns of four bits, so hex and binary fit together perfectly.
```

## Summary [Core]

::: summary
- A bit is 0 or 1. A byte is eight bits and holds 256 values, 0 to 255.
- In binary, the places are worth 1, 2, 4, 8, 16 and so on, from right to left. Add those with a 1.
- One hex digit is four bits. Two hex digits are one byte.
- `0x` in front of a number says that it is hex.
- Everything in a computer is bytes. What they mean depends on who reads them.

| To do this | Do this |
|---|---|
| read binary | write 8, 4, 2, 1 above the digits and add |
| write binary | take the largest place that fits, subtract, go on |
| binary to hex | groups of four from the right |
| hex to binary | four bits for each digit |
| check in the shell | `echo $((2#1101))` and `echo $((0xb5))` |
| see the bytes of a file | `od -An -tx1 hi.txt` |
:::

You can now read the computer's own numbers. In the next chapter you will leave the computer aside for a while, and learn how to get from
a problem to a program.
