# Comments, names and layout

When you open the website of your bank, your phone checks whether it is really the bank, and not somebody who only pretends to be. In February 2014,
Apple had to repair this check. On iPhones, it had not worked for more than a year.

The check consists of several tests, one after the other. If a test fails, the program jumps to the end and reports: "this is not the bank". If all tests succeed, it reaches the end
and reports: "everything is fine". One line of this C program stood in the file twice, by accident. In plain words, the place looked like this:

```text
if the last test failed:
    jump to the end
    jump to the end
now do the most important test
```

In C, an "if" like this one belongs only to the *one* line below it. (You will write such lines yourself in Part 3.) So the first "jump to the end" was right: it ran only if a test had
failed. But the second one did not belong to the "if" at all. It ran every time:

```flow alt="Did the last test fail? Yes: jump to the end and report, this is not the bank. That is right. No: the second copy jumps to the end as well. The most important test is left out. No test has failed so far, so the program reports, everything is fine."
Did the last test fail? -yes-> Jump to the end. Report: "not the bank" [good]
Did the last test fail? -no-> The second copy: jump to the end, too -> The most important test is left out -> No test has failed so far. Report: "everything is fine" [bad]
```

So an attacker who only pretended to be the bank could pass the check.

Why did nobody see it? The second copy stood neatly below the first one, moved to the right by the same distance. So for a person, it looked as if both lines
belonged to the "if". The compiler does not look at the distance from the left edge. It follows the rules of C.

You read your code with your eyes, and the compiler reads it by its own rules. This chapter is about keeping the two together.

::: goals
- Write comments that help, and leave out those that do not
- Lay out a program so that its form shows its meaning
- Choose names that explain themselves, and know which names C does not allow
:::

## The same program twice [Core]

Both of these programs are correct C, and they do exactly the same thing. What do they do?

```c file=ugly.c
#include <stdio.h>
int main(void){int a=90;int b=15;int c=a-b;printf(
"%d\n",c);return 0;}
```

```output for=ugly.c
75
```

```c file=clear.c
#include <stdio.h>

/* Prints how many minutes of a film are left. */
int main(void)
{
    int film_minutes = 90;
    int watched_minutes = 15;
    int minutes_left = film_minutes - watched_minutes;

    printf("%d\n", minutes_left);
    return 0;
}
```

```output for=clear.c
75
```

For the compiler there is no difference. For you there is a big one. The second program tells you what it is about, although it
calculates nothing more than the first.

Three things make the difference: a comment, the layout and the names. The rest of the chapter takes them one at a time.

You may think that only other people need this. But the most frequent reader of your code is you, three months from now. By then you will
have forgotten what `c` was.

## Comments [Core]

A **comment** is a note for people. The compiler ignores it. There are two forms:

```c file=comments.c
#include <stdio.h>

/* This form begins with a slash and a star.
   It can go over several lines,
   and it ends with a star and a slash. */
int main(void)
{
    int seats = 48;    // This form goes to the end of the line.

    // printf("This line does not run.\n");
    printf("%d seats\n", seats);    /* Short notes can use this form, too. */
    return 0;
}
```

```output for=comments.c
48 seats
```

Look at line 10. There is a `//` in front of a `printf`, so the compiler sees no `printf` there. People use this to switch a line off
for a while, without deleting it. It is called *commenting out*.

```flow alt="Your file contains code and comments. GCC first removes the comments. Then it translates the rest into the program. So the program contains nothing of the comments."
Your file: code and comments -> GCC removes the comments -> GCC translates the rest -> The program: nothing of the comments is in it
```

Because the comments are gone before the translation starts, they cost nothing. A program with a hundred comments is not one byte larger or
slower.

Between quotes, `//` and `/*` are ordinary text. `printf("https://example.org\n");` prints the whole address.

### What is worth a comment?

Compare these two:

```c
int seats = 48;    // set seats to 48
```

```c
int seats = 48;    // the small bus; the large one has 72
```

The first comment repeats what the code says. Anybody who knows C can see it. The second one tells you something that is *not* in the code: where
the number comes from.

**The code says what happens. A comment should say why.** Good reasons for a comment are:

- where a number comes from, and its unit: `/* metres */`
- why you did it in an unusual way
- what the whole program is for, in one sentence at the top
- a warning: `/* must stay below 100, or the display is too narrow */`

::: mental-model Notes in the margin of a cookbook
The recipe says "200 g of sugar". Next to it, somebody wrote in pencil: "150 g is enough. Aunt Rosa, 1998." The recipe works without the note, but the note
tells you something that the recipe does not know.

**Where this breaks down:** a note in a cookbook stays true. Code changes, and nobody forces you to change the comment with it. The compiler
cannot tell that a comment is wrong. A wrong comment is worse than none, so when you change a line, read the comment beside it as well.
:::

```quiz
Q: What does this print? `printf("A\n"); // printf("B\n"); printf("C\n");` (all in one line)
- [x] Only `A` :: Yes. Everything after `//` is a comment, up to the end of the line. That includes both of the other statements.
- [ ] `A` and `C` :: The comment does not end at the semicolon. It ends at the end of the line.
- [ ] `A`, `B` and `C` :: The compiler does not see anything after `//`.
why: A `//` comment always takes the whole rest of the line.
```

## Layout [Core]

C does not care about spaces, empty lines and line breaks between the parts of a program. That is why `ugly.c` works. There are three
exceptions:

- A line that begins with `#`, such as `#include <stdio.h>`, must stand on a line of its own.
- Text in quotes must end on the line where it began, and every space in it counts.
- Two words need something between them: `int seats`, not `intseats`.

Because C leaves you free, people agree on rules. This book uses these:

| Rule | Example |
|---|---|
| each brace of `main` on a line of its own | `{` |
| everything between braces moves four spaces to the right | `    return 0;` |
| one statement on each line | |
| a space on both sides of `=`, `+` and `-` | `a = b + 1;` |
| a space after a comma, none before a `;` | `printf("%d\n", a);` |
| an empty line between groups of statements | like a new paragraph |

Moving code to the right is called **indentation**. It shows what belongs together. For now, everything belongs to `main`, so there is only one level. From Part 3 on, there
will be several, and then indentation becomes really important.

Other programmers put the opening brace at the end of the line, or use tabs in place of spaces. Those styles are just as good. What matters is that one program uses *one* style.
If you work on somebody else's program, use theirs.

::: tip Let the editor do it
In VS Code with the C/C++ extension, press Shift+Alt+F to format the whole file (on a Mac Shift+Option+F, on Linux Ctrl+Shift+I). To give a variable a better name everywhere
at once, put the cursor on the name and press F2.
:::

But remember the story from the beginning. **Indentation is a message to people. The compiler does not read it.** If your layout says one thing and the rules of C say another, the program follows the rules of C.

## Names [Core]

You choose the names of your variables. C calls a name an **identifier**, and it has a few rules:

- A name consists of letters, digits and the underscore `_`.
- It does not begin with a digit.
- Capital and small letters are different: `Total` and `total` are two variables.
- It must not be one of the words that C uses itself.

Those special words are called **keywords**. You know `int`, `void` and `return`. C17 has 44 of them. These 34 consist only of small letters, so you could choose one by
accident:

`auto`, `break`, `case`, `char`, `const`, `continue`, `default`, `do`, `double`, `else`, `enum`, `extern`, `float`, `for`, `goto`, `if`, `inline`, `int`, `long`,
`register`, `restrict`, `return`, `short`, `signed`, `sizeof`, `static`, `struct`, `switch`, `typedef`, `union`, `unsigned`, `void`, `volatile`, `while`

You do not have to learn the list. The editor shows keywords in another colour, so you notice at once when you hit one. The remaining ten begin with an underscore and a capital
letter, such as `_Bool`, and nobody picks those by accident. (C23 has a few more keywords, such as `bool` and `true`.)

Here is what happens if you do it anyway:

```c file=keyword.c should-fail
#include <stdio.h>

int main(void)
{
    int default = 5;

    printf("%d\n", default);
    return 0;
}
```

```output for=keyword.c tool=compiler lines=1-4
keyword.c: In function ‘main’:
keyword.c:5:9: error: expected identifier or ‘(’ before ‘default’
    5 |     int default = 5;
      |         ^~~~~~~
[...]
```

"Expected identifier" means: "a name should come here, and `default` is not one".

`main` and `printf` are not keywords. They are names of functions. C allows a variable in `main` with such a name, but do not do it. After `int printf = 5;`, the name `printf` means your variable, and you can no longer use
the function for printing.

### Good names

A good name says what the value *means*:

| Weak | Better | Why |
|---|---|---|
| `x` | `temperature` | nobody has to guess |
| `t` | `minutes_left` | you know what it counts, and in which unit |
| `number` | `passenger_count` | everything is a number |
| `price2` | `new_price` | what is the difference between `price` and `price2`? |

Remember the spacecraft that was lost because one program wrote pounds and the other one read newtons. If
the number had had the name `push_newtons` in both programs, the person who calculated in pounds would have had a chance to notice it.

A longer name does not make a program slower or larger, because the finished program normally contains no names of variables, only their places in memory. But it should not become a sentence either. In a program of five lines, `a` and `b` for two numbers to
add are fine. In a long program, you may read a name a hundred lines below its declaration. Then it has to explain itself.

For names of several words, there are two common styles: `minutes_left` and `minutesLeft`. This book uses the first one, with small letters and underscores. It is the usual style in much C code.

```quiz
Q: Which of these is a correct name for a variable?
- [ ] `2nd_try` :: A name must not begin with a digit.
- [x] `try_2` :: Yes. Letters, an underscore, and a digit that is not at the beginning.
- [ ] `second try` :: A name contains no space. C would see two names.
- [ ] `second-try` :: The `-` means "minus". C would read "`second` minus `try`".
why: Only letters, digits and `_`, and no digit at the beginning.
```

::: in-firmware Numbers that come from a document
Firmware is full of numbers that come from the *data sheet* of a chip, the document in which its maker describes it. For example, a program has to wait for a thousandth of a second. The chip has a clock that ticks 72,000 times a second, so the program waits for 72 ticks. Two
programmers write this down:

- `delay = 72;`
- `delay_ticks = 72;    /* 1/1000 second: 72,000 ticks a second, see data sheet, section 8.3 */`

A year later, the chip is replaced by a faster one, whose clock ticks 144,000 times a second. Now 72 is wrong. In the first program, nobody knows where the 72 came from, and somebody searches for days. In the second one, everybody sees at once that it has to be 144.
:::

## Mistakes everyone makes [Core]

::: mistake A comment that is never closed
```c file=open-comment.c broken
#include <stdio.h>

int main(void)
{
    printf("Doors closed\n");    /* safety first
    printf("Motor on\n");
    printf("Going up\n");        /* finally */
    return 0;
}
```

```output for=open-comment.c tool=compiler
open-comment.c: In function ‘main’:
open-comment.c:7:34: warning: ‘/*’ within comment [-Wcomment]
    7 |     printf("Going up\n");        /* finally */
```

```output for=open-comment.c
Doors closed
```

**What you see:** two lines of output are missing. In a real lift, the motor would never be switched on.

**Why:** the first comment has no `*/`. So it goes on until the *next* `*/`, which is at the end of line 7. Everything between them is part of the comment. A `/*` inside a comment does
not start a second one, but GCC finds it suspicious and warns you. As so often, the cause is *above* the line in the message.

**Fixed:** close the comment in line 5, where it began:

```c
    printf("Doors closed\n");    /* safety first */
```

**How to avoid it:** use `//` for notes at the end of a line, because it cannot forget to end. Also watch the colours in your editor: if half of the file suddenly has the colour of comments, a `*/` is
missing.
:::

::: mistake A comment that lies
```c file=liar.c broken
#include <stdio.h>

int main(void)
{
    int seats = 72;    // the small bus

    printf("%d seats\n", seats);
    return 0;
}
```

```output for=liar.c
72 seats
```

**What you see:** nothing unusual. The program compiles without a message. But in the example further up, the small bus had 48 seats, and the large one 72.

**Why:** somebody changed the number, and not the comment beside it. Now the two disagree. From the code alone, you cannot tell which one is right: is this the small bus with a wrong number, or the large bus with an old comment?

**Fixed:** ask somebody who knows, and correct the number or the comment.

**How to avoid it:** say less in comments and more in names. `int large_bus_seats = 72;` needs no comment, and a name is harder to overlook.
:::

Some shorter ones:

- **Comments inside comments.** `/* ... /* ... */ ... */` does not work. The first `*/` ends the comment, and C reads the rest as code. To switch off many lines, put `//` in front of each. In VS Code,
  select them and press Ctrl+/ (Command+/ on a Mac).
- **Leaving old code in comments for years.** Nobody dares to delete it, and nobody knows what it was for. Delete it.
- **Names that differ in one letter,** such as `value1` and `valuel`. The last one ends in a small L. Use names that look different.

::: wondering
**How many comments should I write?** While you learn, as many as help you. Later you will write fewer. If a line needs a long explanation, first try to make the line clearer.

**Do I have to write comments in English?** No, but names and comments in one language are easier to read. If other people will read the program, choose the language they share.

**Can I use letters such as ä or é in names?** GCC accepts many of them, but not every compiler and tool does. Plain letters always work. In texts between quotes, such letters are no problem in the Ubuntu
terminal of this book.
:::

## Names that are already taken [Deeper]

Some names are *reserved*, which means that they are kept for the compiler and the standard library, although they are not keywords. If you use one, your program may break in strange ways, or it may work today
and break with the next version.

One rule matters now: **do not begin a name with an underscore.** Names such as `__count` and `_Count` are always reserved. `_count` is allowed in some places and not in others, so do not use names of this kind either.

Two more rules are only for *functions* of your own, which you will write from Part 4 on:

- **Do not give your function the name of a function from the standard library**, such as `printf`, `time` or `floor`.
- **Do not begin the name of your function with `str`, `mem` or `is` followed by a small letter**, such as `isready`. The library may get new functions with such names.

For variables inside `main`, these two rules do not apply. `island` is a fine name for a variable. In the previous chapter you had a variable called `floor`, and that was allowed, too.

GCC does not warn you about most of this. You simply have to know it.

## A comment that eats the next line [Deeper]

This is a rare but nasty trap. If a `//` comment ends with a backslash, the *next* line belongs to it as well:

```c file=backslash.c broken
#include <stdio.h>

int main(void)
{
    int copies = 1;

    // The files are in C:\work\
    copies = copies + 1;

    printf("%d\n", copies);
    return 0;
}
```

```output for=backslash.c tool=compiler
backslash.c: In function ‘main’:
backslash.c:7:5: warning: multi-line comment [-Wcomment]
    7 |     // The files are in C:\work\
      |     ^
```

```output for=backslash.c
1
```

A backslash at the very end of a line means "this line continues below". C joins the two lines before it looks at the comments. So the addition disappeared. The option `-Wall`, which you always use, makes GCC warn you. That is one more
reason to read warnings.

## Other spellings of C [Expert]

In the last chapter of Part 1, you met trigraphs, such as `??!` for `|`. They replaced signs that were missing on some keyboards. There are two more helpers of this kind, and
they are still in C23.

**Digraphs** are pairs of signs that stand for one: `<%` for `{`, `%>` for `}`, `<:` for `[`, `:>` for `]`, and `%:` for `#`. This is a correct program:

```c file=digraph.c
%:include <stdio.h>

int main(void)
<%
    printf("Who needs braces? <%%\n");
    return 0;
%>
```

```output for=digraph.c
Who needs braces? <%
```

Unlike trigraphs, they do not change the text between quotes. (The `%%` in the text prints one `%`. The [next chapter](02-03-printing-with-printf.md) explains why.)

**`iso646.h`** is a file of the standard library, like `stdio.h`. It gives words to some signs that C uses in conditions: `and` for `&&`, `or` for `||`, `not` for `!`, and a few more. You will learn those signs in [Part 3](03-02-combining-conditions.md).

You will hardly ever see any of these. If you do, now you know that it is not a printing error.

One more detail: how long may a name be? The standard says that a compiler must look at least at the first 63 characters of a name. If two names differ only after that, a compiler may take them for the same name. (For names that are used in several files of one
program, it is only 31 characters.) GCC always looks at all characters.

## Exercises [Core]

Save your answers in `my-work/02-02/`, and check them from there with
`python3 ../../tools/try.py 02-02 1`. The script sees only the output. For names, comments and layout, compare your code with the solution.

::: exercise 1 Predict, then change
Which lines does this program print? Decide first, and then save it as `ex1.c` and run it.

```c file=ex1-start.c
#include <stdio.h>

int main(void)
{
    printf("one\n");       // printf("two\n");
    /* printf("three\n"); */ printf("four\n");
    // printf("five\n");   printf("six\n");
    printf("// seven\n");
    return 0;
}
```

```output for=ex1-start.c predict
one
four
// seven
```

Now switch lines on and off, by changing *only the comment signs*, so that the program prints `one`, `two`, `four` and `// seven`.

::: hint
Where does the comment in line 5 begin? What happens if you remove the `//` there?
:::

::: hint
C allows two statements in one line. (It is not good style, but it is only an exercise.)
:::

::: solution
```c file=ex1.c
#include <stdio.h>

int main(void)
{
    printf("one\n");       printf("two\n");
    /* printf("three\n"); */ printf("four\n");
    // printf("five\n");   printf("six\n");
    printf("// seven\n");
    return 0;
}
```

```output for=ex1.c
one
two
four
// seven
```

The `//` in front of `seven` stands between quotes. There it is text, not a comment.
:::
:::

::: exercise 2 Complete and tidy up
This program works out how much money is left, but its last step is missing, and it is hard to read. Save it as `ex2.c`. First give the variables better names and lay the code out properly. The numbers are the
money you have, 50, and the price of a ticket, 18. Two tickets are bought. Then add the missing part, so that it prints `14 left`.

```c file=ex2-starter.c starter
#include <stdio.h>
int main(void){
int a=50;
  int b=18;
a=a-b;
      printf("%d left\n",a);return 0;}
```

::: hint
Begin with the layout. Each statement gets its own line, and everything inside the braces moves four spaces to the right.
:::

::: hint
One ticket has been paid for. What about the second one?
:::

::: solution
```c file=ex2.c
#include <stdio.h>

int main(void)
{
    int money = 50;
    int ticket_price = 18;

    money = money - ticket_price;
    money = money - ticket_price;    // the second ticket

    printf("%d left\n", money);
    return 0;
}
```

```output for=ex2.c
14 left
```

Your names may be different. Would somebody else understand them without asking you?
:::
:::

::: exercise 3 Repair the names
This program should print `Total: 15`. All its mistakes have to do with names and comments. Save it as `ex3.c` and repair it. Fix the first message first.

```c file=ex3-starter.c starter
#include <stdio.h>

int main(void)
{
    int 1st_price = 5;
    int second price = 7;
    int new = 3;
    int long = 0;        / start at zero

    long = 1st_price + second price + New;
    printf("Total: %d\n", long);
    return 0;
}
```

::: hint
Three of the four names break a rule: one begins with a digit, one contains a space, and one is a keyword.
:::

::: hint
`new` is allowed in C. But look at how it is written in line 10. And how many slashes does a comment need?
:::

::: solution
```c file=ex3.c
#include <stdio.h>

int main(void)
{
    int first_price = 5;
    int second_price = 7;
    int new_price = 3;
    int total = 0;        // start at zero

    total = first_price + second_price + new_price;
    printf("Total: %d\n", total);
    return 0;
}
```

```output for=ex3.c
Total: 15
```

`new` is a keyword in C++, so many C programmers avoid it, too.
:::
:::

::: exercise 4 From an empty file
Write a program `ex4.c` for a water tank. It holds 200 litres. First 35 litres are used, and then 60 more. Print the rest in the form `105 litres left`. Pay attention to:

- a comment at the top that says what the program does
- names that contain the unit
- one comment that says *why* or *where from*, not *what*
- the layout of this book

::: hint
Three variables are enough: one for what is in the tank, and one for each use.
:::

::: hint
Invent a reason for one number, such as "one shower".
:::

::: solution
```c file=ex4.c
#include <stdio.h>

/* Works out how much water is left in the garden tank. */
int main(void)
{
    int tank_litres = 200;       // full, after the rain
    int shower_litres = 35;
    int garden_litres = 60;      // six watering cans of 10 litres

    tank_litres = tank_litres - shower_litres;
    tank_litres = tank_litres - garden_litres;

    printf("%d litres left\n", tank_litres);
    return 0;
}
```

```output for=ex4.c
105 litres left
```
:::
:::

::: challenge 5 A program about comments
Write a program that prints this text exactly. A variable called `forms` holds the number of comment forms in C, 2. Print it with the text, and also let `main` return it as
the exit status. (That is only for practice. `try.py` expects the 2 here.) You can see that with `echo $?`, as in [the terminal chapter](01-03-the-terminal.md).

```
/* This is not a comment. */
// "Neither is this."
C has 2 forms of comments.
```

The 2 in the last line should come from the variable.

::: hint
Between quotes, the comment signs are ordinary characters. Which other characters need a backslash?
:::

::: hint
`return` can be followed by a variable: `return forms;`.
:::

::: solution
```c file=ex5.c exit=2
#include <stdio.h>

int main(void)
{
    int forms = 2;

    printf("/* This is not a comment. */\n");
    printf("// \"Neither is this.\"\n");
    printf("C has %d forms of comments.\n", forms);
    return forms;
}
```

```output for=ex5.c
/* This is not a comment. */
// "Neither is this."
C has 2 forms of comments.
```
:::
:::

## Quiz [Core]

```quiz
Q: Which comment is the most useful?
- [ ] `count = count + 1;  // add 1 to count` :: The code already says that.
- [ ] `count = count + 1;  // important!!!` :: Why is it important? The comment does not say.
- [x] `count = count + 1;  // the driver needs a seat, too` :: Yes. It gives the reason, which you cannot see in the code.
why: The code shows what happens. A comment should add what the code cannot show.

Q: Does a long variable name make the program slower?
- [ ] Yes, because the processor has to read it each time :: The processor sees places in memory, not names.
- [x] No. The finished program normally contains no names of variables :: Yes. The names are for you and the compiler.
- [ ] Only if it is longer than 31 characters :: Speed has nothing to do with the length.
why: A name is a label for people. After the translation, a variable is only a place in memory.

Q: Your program has the wrong indentation, but it compiles without a message. What is true?
- [ ] It will do something wrong :: The compiler ignores the indentation, so it changes nothing about what the program does.
- [x] It works as written, but people can misunderstand it :: Yes. That is how mistakes stay hidden.
- [ ] GCC corrects the indentation :: GCC does not change your file. Your editor can do it for you.
why: Layout is for people. The compiler goes by braces and semicolons.

Q: Which of these can be the name of a variable in C?
- [x] `Return` :: It is allowed, because capital and small letters differ. But it is a bad name, because it is so easy to confuse.
- [ ] `return` :: That is a keyword.
- [ ] `max-speed` :: The `-` means minus.
why: The rules tell you what is *possible*. Good judgement tells you what is wise.
```

## Summary [Core]

::: summary
- Comments are for people. The compiler removes them first.
- A good comment says why, or where a number comes from. A wrong one is worse than none.
- Layout shows what belongs together, but the compiler does not read it.
- Names use letters, digits and `_`. They do not begin with a digit, and they are not keywords.
- Put the meaning, and if possible the unit, into the name.

| To do this | Write this |
|---|---|
| comment to the end of the line | `// the small bus` |
| comment over several lines | `/* ... */` |
| switch off a line | `//` in front of it |
| name of several words | `minutes_left` |
| format the file in VS Code | Shift+Alt+F (Linux: Ctrl+Shift+I) |
:::

Your code is now pleasant to read. The next chapter does the same for its output: numbers in neat columns, and the full power of `printf`.
