# Your first program

C is a language for giving instructions to a computer. In a few minutes you will have a C program
running. It is seven lines long, and by the end of this chapter you will know what each line is for.
You need no experience at all.

::: goals
- Run a real C program
- Say what a program is, and what a compiler does
- Explain each line of a small C program
- Print the text you want, on the lines you want
- Fix three mistakes that every beginner makes
:::

## Run it now [Core]

Here is a complete C program:

```c file=hello.c
#include <stdio.h>

int main(void)
{
    printf("Hello!\n");
    return 0;
}
```

And here is what it does when it runs:

```output for=hello.c
Hello!
```

It shows one word on the screen. That is a small result, but it is a real program. The software in many
washing machines and cars is written in C, too.

The quickest way to run it yourself is a website that runs C for you:

1. Open [onlinegdb.com/online_c_compiler](https://www.onlinegdb.com/online_c_compiler) in your
   browser. You do not need an account.
2. Find the **Language** list and check that it says **C**. C++ is a different language.
3. Delete the example text in the editor.
4. Type the program above. Leave out the line numbers at the left edge: they are not part of
   the program. Lines 5 and 6 begin with four spaces. The editor may put them there for you. If not,
   press the space bar four times. They only make the program easier to read.
5. Press **Run**.

`Hello!` appears in the lower part of the page. The site may add a line of its own to say that
the program has finished. If you see an error message instead, compare your text with the
program above, one character at a time. Every bracket, quote mark and `;` counts.

::: tip Type it, do not paste it
Copying is faster, but typing teaches you more. Your fingers learn where the `;` goes, and you
meet small mistakes early, while they are easy to find.
:::

::: wondering
**Do I have to use that website?** No. It only saves you from installing anything today. The
next chapter sets up your own computer, and from then on you will not need the site. If you are
offline, read this chapter now and run the programs after the next one.

**The buttons look different from what you describe. Is that a problem?** No. Websites change.
Look for a choice of language and a button that means "run".
:::

## What just happened? [Core]

A **program** is a list of instructions for a computer. Yours held one instruction that you
could see working: show the word `Hello!`.

::: mental-model A recipe
A program is like a recipe. It is written down once, in steps. Anyone can then follow the steps
as often as they like, and get the same dish each time.

**Where this breaks down:** a cook uses common sense. If a recipe says "add salt" twice by
accident, a cook notices. A computer does not. It does what you wrote, not what you meant.
:::

Keep that last sentence in mind. When a program does something odd, the computer is nearly
always following your instructions exactly, and one of them says something you did not intend.

There is one more step between your text and the result. The text you typed is called **source
code**. People can read it, but the computer's processor cannot. It only understands very small
instructions stored as numbers.

So the source code must be translated first. The tool that does this is a **compiler**. It reads
your source code, checks it, and writes a program that the computer can run. Doing this is called
**compiling**.

```flow alt="You write source code. The compiler translates it into a program. The computer runs the program, and it prints Hello!"
Source code -> Compiler -> Program -> Hello!
```

When you pressed **Run**, the website did two things: it compiled your source code, and then it
ran the program that came out. On your own computer you will do these as two separate steps.

This order matters. The compiler reads *all* of your code before *any* of it runs. If it finds
text that is not correct C, it stops and shows an error message, and there is no program to run.

```flow alt="The compiler reads all of your source code. Did it find a mistake? Yes: you get an error message and no program. No: you get a program, it runs, and prints Hello!"
Compiler reads all of your code -> Did it find a mistake? -yes-> Error message, no program [bad]
Did it find a mistake? -no-> Program -> It runs and prints Hello! [good]
```

```quiz
Q: You make a typing mistake in the last line of a program, and the compiler reports an error. What do you see from the lines before it?
- [ ] They run, and the program stops at the mistake :: That would happen if the computer read your text line by line while running. In C, the whole file is translated first.
- [ ] The compiler repairs the mistake and everything runs :: A compiler may suggest a repair, but it does not change your code.
- [x] Nothing. No line runs :: Right. The compiler could not finish, so there is no program to run.
why: Compiling comes first and covers the whole file. Only after it succeeds is there a program that can run.
```

## Line by line [Core]

Here is the program again, one piece at a time. Do not try to learn it by heart. You will type
these lines so often that they will stay with you on their own. Line 2 is empty. Empty
lines are only there to make the code easier to read.

**Line 1: `#include <stdio.h>`**

C itself is a small language. It has no built-in way to show text. That skill comes from a
collection of ready-made code called the **standard library**, which is supplied with C
compilers. This line asks for the part that handles **input and output**: text coming into a program, for
example from the keyboard, and text going out of it, for example to the screen.

`#include` means "bring in the contents of this file". The file is `stdio.h`. It lies on the same
computer as the compiler, and it describes to the compiler what the input and output part can do. So
without this line, the compiler does not know what `printf` is. The name is short for "standard input
and output", not "studio". The `<` and `>` around it say that it comes with the compiler. You will
learn about such files in [Part 9](09-07-header-files.md).

**Line 3: `int main(void)`**

This line starts a **function**: a group of instructions with a name. This one is called `main`,
and that name is special. When your program runs, it begins at `main`. A program can have many
functions, but it needs one called `main`.

The words around it have meanings too.

- `int` is short for "integer", which means a whole number, such as 0 or 7. When `main` finishes, it
  hands one whole number to the system that started your program: Windows, Linux or the website, for
  example. The number says whether everything went well. The word `int` tells the compiler that such a
  number will come.
- `(void)` stands where a function says what information it needs before it can start. `printf`, for
  example, needs the text that it shall print. `void` means "nothing": `main` needs no information.

Both ideas will make more sense when you write functions of your own in
[Part 4](04-01-writing-functions.md). Until then, copy this line exactly.

**Lines 4 and 7: `{` and `}`**

These curly brackets, or **braces**, mark where `main` begins and where it ends. Everything
between them belongs to `main`. They always come in pairs.

**Line 5: `printf("Hello!\n");`**

This is the line that does the visible work. `printf` is a function from the standard library
that shows text on the screen. (Say "print f". The *f* stands for "formatted".) Programmers call
this **printing**, although no paper is involved.

The text to print goes inside round brackets and double quotes. The brackets hold the information that
you give to `printf`. The quotes show where the text
starts and stops, so they are not printed themselves. The `\n` at the end is not printed as two
characters either. It means "start a new line", and you will test it in a moment.

**Line 6: `return 0;`**

This line ends `main` and hands over the whole number that `int` announced. Zero means
"everything went well". You will see that number for yourself in [the terminal chapter](01-03-the-terminal.md).

### What the semicolon is for

An instruction such as `printf("Hello!\n");` is called a **statement**. Both kinds of
statement in this chapter, `printf(...)` and `return 0`, end with a semicolon, `;`, much as a
sentence ends with a full stop. Later you will meet a few statements that do not.

Look at where there is *no* semicolon: after `#include <stdio.h>`, after `int main(void)`, and
after the braces. None of those is a step that your running program carries out. `#include` is a
request to the compiler, and it is finished before your program runs. `int main(void)` is like a heading.
The braces after it hold the steps that belong to this heading.

| Line | What it is for | Ends with `;`? |
|---|---|---|
| `#include <stdio.h>` | makes `printf` available | no |
| `int main(void)` | names the place where the program begins | no |
| `{` and `}` | begin and end `main` | no |
| `printf("Hello!\n");` | prints text | yes |
| `return 0;` | ends `main` and reports success | yes |

## One step after another [Core]

A program with one instruction is a short recipe. Here is one with three:

```c file=morning.c
#include <stdio.h>

int main(void)
{
    printf("Wake up.\n");
    printf("Make coffee.\n");
    printf("Write some C.\n");
    return 0;
}
```

```output for=morning.c
Wake up.
Make coffee.
Write some C.
```

The statements run from top to bottom, one at a time. Each one finishes before the next one
starts. If you moved the coffee line to the top, the coffee would be printed first. The computer
would not find that strange.

Try it yourself. These four lines stand between the braces of a program that counts down, but they have
been mixed up. Move them with the arrows, here on the page. You need not type anything.

```reorder for=countdown.c lines=5-8
Put the lines in order, so that the program prints 3, 2, 1 and then Go!
```

```c file=countdown.c hidden
#include <stdio.h>

int main(void)
{
    printf("3\n");
    printf("2\n");
    printf("1\n");
    printf("Go!\n");
    return 0;
}
```

The finished program should show this:

```output for=countdown.c
3
2
1
Go!
```

## Where lines end [Core]

Now look closely at `\n`. In the next program, one `printf` has no `\n`. Before you look at the
output, decide what you expect to see, and on how many lines.

```c file=lines.c
#include <stdio.h>

int main(void)
{
    printf("One");
    printf("Two\n");
    printf("Three\n");
    return 0;
}
```

```output for=lines.c predict
OneTwo
Three
```

Many people expect three lines. There are two, because `printf` does not start a new line for
you. It prints exactly what is between the quotes and stops there. The next `printf` carries on
from the same spot. Follow it one statement at a time:

| After this statement | the screen shows | the next text goes |
|---|---|---|
| `printf("One");` | `One` | directly behind `One` |
| `printf("Two\n");` | `OneTwo` | to the start of line 2 |
| `printf("Three\n");` | `OneTwo`, and `Three` below it | to the start of line 3 |

So a new line on the screen comes from `\n`, not from a new `printf`. It works in the other
direction as well. One `printf` can print several lines:

```c file=poem.c
#include <stdio.h>

int main(void)
{
    printf("Tea is hot,\ncode is new,\n\none line is empty.\n");
    return 0;
}
```

```output for=poem.c
Tea is hot,
code is new,

one line is empty.
```

Notice the empty line. The first `\n` of the pair ends the line "code is new,". The second one
ends a line with nothing on it.

### Characters that need a backslash

The character `\` is a **backslash**. Inside quotes it means "the next character is special". In
`\n`, it turns the letter `n` into "new line". A backslash together with the character after it
is called an **escape sequence**.

You need two more today. A double quote normally ends the text, so to print one you write `\"`.
And because the backslash itself has a special job, you write `\\` to print one.

```c file=quotes.c
#include <stdio.h>

int main(void)
{
    printf("She said \"hi\" to me.\n");
    printf("This is a backslash: \\\n");
    return 0;
}
```

```output for=quotes.c
She said "hi" to me.
This is a backslash: \
```

Read the end of the second `printf` slowly, two characters at a time. `\\` prints one backslash,
and then `\n` ends the line.

| You write | You get |
|---|---|
| `\n` | a new line |
| `\"` | a double quote |
| `\\` | one backslash |

::: wondering
**Why is it `\n` and not just the Enter key?** Because text in quotes must end on the line where
it began. If you press Enter in the middle of it, the compiler reports an error. `\n` lets you
ask for a new line without breaking your own.

**Do the spaces at the start of the lines matter?** Not to the compiler. They are there for
people, to show that these lines belong inside `main`. Four spaces are usual. Spaces *between the quotes* do matter:
they are part of the text, so they are printed.
:::

## Mistakes everyone makes [Core]

You will make these mistakes. So does everyone who writes C, including people who have done it
for years. The aim is not to avoid them all, but to recognise them quickly.

Some messages below mention the name of a file, such as `no-semicolon.c`. A compiler reads the source code
from a file, and each program in this book has one. The website also puts your text into a file. It
chooses the name itself, for example `main.c`, so you will see that name in your messages.

Two numbers follow the name. In `5:23`, the compiler noticed a problem in line 5, at character 23 of
that line. The spaces at the beginning count as characters, too. Below that, the message shows your line
again. The character `^` points to the place, and `~` underlines a word. If there is a `;` below the `^`,
it is a suggestion: "put a `;` here". Where this book leaves out part of a long message, it shows `[...]`.

::: mistake A missing semicolon
```c file=no-semicolon.c should-fail
#include <stdio.h>

int main(void)
{
    printf("Hello!\n")
    return 0;
}
```

The compiler stops and says:

```output for=no-semicolon.c tool=compiler
no-semicolon.c: In function ‘main’:
no-semicolon.c:5:23: error: expected ‘;’ before ‘return’
    5 |     printf("Hello!\n")
      |                       ^
      |                       ;
    6 |     return 0;
      |     ~~~~~~
```

**Why:** without the `;`, the compiler does not know that the instruction is finished. It reads on, comes
to the word `return` in line 6, and sees that something is missing. So it says: I expected a `;` before
`return`. The `^` points behind the round bracket in line 5, and that is where the `;` belongs.

**Fixed:**

```c
    printf("Hello!\n");
```

**How to avoid it:** type the `;` as soon as you close the round bracket. Some compilers name the *next*
line, line 6 in this case, because that is where they noticed the problem. So if the named line looks
right, look at the line before it.
:::

::: mistake A capital letter in the wrong place
```c file=capital.c should-fail
#include <stdio.h>

int main(void)
{
    Printf("Hello!\n");
    return 0;
}
```

```output for=capital.c tool=compiler lines=1-4
capital.c: In function ‘main’:
capital.c:5:5: error: implicit declaration of function ‘Printf’; did you mean ‘printf’? [-Wimplicit-function-declaration]
    5 |     Printf("Hello!\n");
      |     ^~~~~~
[...]
```

**Why:** in C, `Printf` and `printf` are two different names. The library has a `printf`. Nobody
has made a `Printf`. You can ignore most of the words in this message for now. "Implicit
declaration of function" means "nobody has told me about this function". The useful part comes
after it: "did you mean 'printf'?". The text in square brackets, beginning with `-W`, is only the
compiler's name for this kind of problem.

**Fixed:**

```c
    printf("Hello!\n");
```

**How to avoid it:** use small letters for everything you have seen so far, except the text
between the quotes.
:::

::: mistake A forgotten new line
```c file=no-newline.c broken
#include <stdio.h>

int main(void)
{
    printf("Name: Ada");
    printf("Job: engineer");
    return 0;
}
```

This time the compiler says nothing at all, and the program runs:

```output for=no-newline.c
Name: AdaJob: engineer
```

**Why:** this is correct C, so there is nothing for the compiler to report. It checks that your
code follows the rules of the language. It cannot know that you wanted two lines.

**Fixed:**

```c
    printf("Name: Ada\n");
    printf("Job: engineer\n");
```

**How to avoid it:** end the text with `\n` unless you want the next text on the same line.
:::

The third mistake is the most important one. "It compiles" does not mean "it does what I want".
Always run your program and look at the result.

Some shorter ones to know about:

- **A missing quote**, as in `printf("Hello!\n);`. The text never ends, so you may get several
  confusing messages for one mistake.
- **`mian` instead of `main`**. Your program then has no `main`, so it has nowhere to begin. You get an
  error message that contains the words "undefined reference to `main`".
- **`/n` instead of `\n`**. This compiles, and prints the two characters `/n`.
- **Curly quotes**, like “these”. Word processors insert them. C only accepts the straight kind,
  `"`. So do not write programs in Word or a similar program. The website is fine.

## Is the last line needed? [Deeper]

If you delete `return 0;` from `main`, the program still works and still reports success.
C has had several versions, named after years. This book uses the one called C17, and there,
reaching the closing brace of `main` counts as `return 0;`. The rule belongs to `main` only.

This book writes the line anyway. It shows clearly where the program ends, and it prepares you
for functions where giving back the right number is your job.

::: fun-fact A famous first line
Many programming courses begin with a program that prints "hello, world". The habit was made
popular by a C book: *The C Programming Language* by Brian Kernighan and Dennis Ritchie, from
1978. Ritchie is the person who created C.
:::

## Other ways to write main [Expert]

The rules of C are written down in a document called the **C standard**. C17 is one version of
it, and C23 is a newer one. The numbers stand for years: 2017 and 2023.

You may see `int main()` in older code, with nothing between the round brackets. It works, but
in C17 it says less than `int main(void)`. The empty brackets say nothing about what the function
needs, while `void` says clearly that it needs nothing. From C23 on, both mean the same.

You may also see `void main(void)`. The first `void` says that `main` hands over no number at all. The
standard only promises that a `main` with `int` in front works everywhere. Whether another form is
accepted depends on the compiler, so do not use it for the programs in this book. [A later chapter](04-02-prototypes-and-copies.md) covers all the forms.

## Exercises [Core]

Reading about C feels easy. Writing it is what makes it stay, so please do at least the first
four. For now, use the website. Then click on **Solution** below the exercise, and compare your output
with the one in the book.

::: tip After the next chapter
You can skip this box for now. The next chapter shows how to save your answers on your own computer. The
book came with a small program that can then check them for you. That is what the lines at the end of each
exercise are for.
:::

::: exercise 1 Predict, then change
First predict: how many lines does this program print? Then run it.

```c file=ex1-start.c
#include <stdio.h>

int main(void)
{
    printf("I am ");
    printf("learning C.\n");
    return 0;
}
```

```output for=ex1-start.c predict
I am learning C.
```

Now change it, so that it prints these two lines:

- `I am learning C.`
- `It is going well.`

::: hint
The first line on the screen is already right. What do you need to add for the second one?
:::

::: hint
Add one more `printf` between the line with `learning C.` and `return 0;`.
:::

::: solution
```c file=ex1.c
#include <stdio.h>

int main(void)
{
    printf("I am ");
    printf("learning C.\n");
    printf("It is going well.\n");
    return 0;
}
```

```output for=ex1.c
I am learning C.
It is going well.
```

The new line goes after the others, because statements run from top to bottom. It must come
before `return 0;`, because that is where `main` ends.
:::
:::

::: exercise 2 Finish the shopping list
This program should print a title, an empty line, and then three things to buy: `milk`, `bread`
and `apples`, each on its own line. So far it prints only the title and `apples`. Add what is
missing.

```c file=ex2-starter.c starter
#include <stdio.h>

int main(void)
{
    printf("Shopping list\n");
    printf("apples\n");
    return 0;
}
```

::: hint
Two items are missing, and so is the empty line. Think about where each one belongs.
:::

::: hint
Two `\n` next to each other give you an empty line.
:::

::: solution
```c file=ex2.c
#include <stdio.h>

int main(void)
{
    printf("Shopping list\n\n");
    printf("milk\n");
    printf("bread\n");
    printf("apples\n");
    return 0;
}
```

```output for=ex2.c
Shopping list

milk
bread
apples
```

You could also write the empty line as a statement of its own: `printf("\n");`.
:::
:::

::: exercise 3 Repair the program
This program should print `Ready.` and `Steady.` on two lines. It has three mistakes. The
compiler can find only two of them.

```c file=ex3-starter.c starter
#include <stdio.h>

int main(void)
{
    printf("Ready.")
    Printf("Steady.\n");
    return 0;
}
```

::: hint
Fix what the compiler complains about, then compile again. A second message may appear only
after the first mistake is gone. When it compiles, look at the output.
:::

::: hint
The first mistake is at the end of line 5, and the second is at the start of line 6. The third
one is between the quotes in line 5.
:::

::: solution
```c file=ex3.c
#include <stdio.h>

int main(void)
{
    printf("Ready.\n");
    printf("Steady.\n");
    return 0;
}
```

```output for=ex3.c
Ready.
Steady.
```

The three repairs: a `;` at the end of line 5, a small `p` in line 6, and a `\n` after `Ready.`
Without that `\n`, the program compiles but prints `Ready.Steady.` on one line.
:::
:::

::: exercise 4 From an empty file
Look away from this page, and start with an empty editor. Write a program that
prints this sentence, with the quotes:

`My first "real" program works.`

Look back only when you are stuck, then look away again.

::: hint
Write the parts that every program has first: the `#include` line, `main`, its braces and
`return 0;`.
:::

::: hint
A plain `"` would end your text too early. Which escape sequence prints a double quote?
:::

::: solution
```c file=ex4.c
#include <stdio.h>

int main(void)
{
    printf("My first \"real\" program works.\n");
    return 0;
}
```

```output for=ex4.c
My first "real" program works.
```
:::
:::

::: challenge 5 Draw a cat
Print this cat. It has three lines, and the first and last lines begin with one space.

```
 /\_/\
( o.o )
 > ^ <
```

::: hint
One of the characters in the first line has a special job inside quotes.
:::

::: hint
The first line contains two backslashes, so you will type four.
:::

::: solution
```c file=ex5.c
#include <stdio.h>

int main(void)
{
    printf(" /\\_/\\\n");
    printf("( o.o )\n");
    printf(" > ^ <\n");
    return 0;
}
```

```output for=ex5.c
 /\_/\
( o.o )
 > ^ <
```

The end of the first line looks alarming: `\\\n`. Read it in pairs, `\\` and then `\n`.
:::
:::

## Quiz [Core]

```quiz
Q: What does a compiler do?
- [ ] It runs your source code line by line :: The compiler does not run your code. It produces something that can be run.
- [x] It translates source code into a program the computer can run :: Yes. It also checks the code on the way.
- [ ] It corrects mistakes in your source code :: It reports mistakes and sometimes suggests a repair. Changing the code is your job.
why: People write source code, and the processor needs instructions stored as numbers. The compiler translates from one to the other.

Q: Where does a C program begin?
- [ ] At the first line of the file :: The first line is usually an `#include`, which makes library functions available.
- [x] At the function called `main` :: Yes, wherever `main` stands in the file.
- [ ] At the first `printf` :: The first `printf` is often the first thing you can see, but the program can do other work before it.
why: The name `main` marks the starting place.

Q: What does `return 0;` at the end of `main` tell the system?
- [ ] That the program printed nothing :: The number has nothing to do with what was printed.
- [ ] That the program should run again :: It ends `main`. Nothing is repeated.
- [x] That everything went well :: Yes. Zero means success.
why: `main` hands one whole number to the system that started the program, and zero means "everything went well".

Q: How many lines of output does this produce? `printf("A\nB"); printf("C\n");`
- [x] Two :: Right. The lines are `A` and `BC`.
- [ ] One :: There is a `\n` between A and B, so there is more than one line.
- [ ] Three :: Nothing ends the line after B, so C joins it.
why: Only `\n` ends a line. The second `printf` carries on where the first one stopped.

Q: What does this print? `printf("Red"); printf("Blue\n");`
- [x] `RedBlue` on one line :: Right. There is no `\n` and no space between the two words.
- [ ] `Red` and `Blue` on two lines :: Nothing ends the line after `Red`. A new `printf` does not start a new line.
- [ ] `Red Blue` on one line :: There is no space between the quotes, so none is printed.
why: `printf` prints exactly what is between the quotes. It adds nothing, not even a space.

Q: Your program compiles without any message. What do you know for certain?
- [ ] It does what you want :: The compiler cannot know what you want.
- [x] The compiler found nothing to complain about :: Yes, and no more than that.
- [ ] It contains no mistakes :: The forgotten `\n` was a mistake, and the compiler accepted it.
why: The compiler checks the rules of the language. Whether the result is what you wanted is something you check by running it.
```

## Summary [Core]

::: summary
- A program is a list of instructions. The computer follows them exactly, from top to bottom.
- You write source code. The compiler translates all of it before anything runs.
- A program begins at `main`. Braces mark where `main` begins and ends.
- `printf` prints what is between the quotes. A new line comes only from `\n`.
- Compiling without errors is the first step. Then run the program and check what it does.

| To do this | Write this |
|---|---|
| start a program that prints | `#include <stdio.h>` |
| mark where it begins | `int main(void)` and then `{ }` |
| print a line of text | `printf("text\n");` |
| print a double quote | `\"` |
| print a backslash | `\\` |
| end the program and report success | `return 0;` |
:::

You have now written, run and repaired C programs. Next, you will set up your own computer, so
that you no longer need the website.
