# The story of C

On 28 July 2025, people at the University of Utah were cleaning out a storage room. There they found an old magnetic tape.
In the 1970s, computers stored programs and files on such tapes. The label said: Unix, fourth edition. That is an operating
system from 1973.

Why was this exciting?

- Linux, which you use in this book, took most of its ideas from Unix.
- As far as anybody knew, no complete copy of the fourth edition was left in the world.
- The fourth edition was the first one with a **kernel** written in C. The kernel is the central part of an operating system: it
  starts the programs and shares out the memory.

A few months later, specialists managed to read the tape. The old system ran again, on a modern computer that imitated the old one.
More than fifty years later, people could see how the first large program in C worked.

C is older than most people who write it. Why does it still run your phone, your car and your washing machine? And who decides what a
C program means?

::: goals
- Tell in a few sentences where C comes from
- Say what C is used for today, and what it is not used for
- Explain what the C standard is, and what C17 means
- Name three C compilers, and know what differs between them
:::

There is nothing to learn by heart here. Lean back and read.

## Where C comes from [Core]

Around 1970, a computer was as large as a cupboard, and its memory was smaller than one photo on your phone. Programs that had to be
fast were written in **assembly language**, a form of machine code with short names in place of numbers. It gives you full
control, but it has two disadvantages. Even small programs need many lines. And every kind of processor has its own assembly
language, so a program for one machine is useless on the next.

At Bell Labs, a research centre in the USA, Ken Thompson and Dennis Ritchie were building a new operating system, Unix. They wrote its
kernel in assembly language, but they wanted something more comfortable for their other programs. So Thompson made a small language called B, which
came from an older one called BCPL.

Then they got a new computer, a PDP-11, and B did not fit it well. B knew only one kind of value, a number of a fixed size. The new computer could also
work with single bytes, which is practical for text. So Ritchie added different kinds of values to the language, and changed its compiler step by step.
By 1972 so much was different that it was a new language. It got the next letter: C.

```flow alt="BCPL from the 1960s led to B around 1969, made by Ken Thompson, which led to C around 1972, made by Dennis Ritchie. In 1973, the kernel of Unix was written in C. In 1989, the first standard, C89, was finished. The versions C99, C11, C17 and C23 followed."
BCPL (1960s) -> B, by Ken Thompson (about 1969) -> C, by Dennis Ritchie (about 1972) -> The kernel of Unix is written in C (1973) -> The first standard: C89 (1989) -> C99, C11, C17, C23
```

You will meet the standards in the lower half of this picture later in this chapter.

In 1973 they wrote the kernel of Unix a second time, now in C. Many people believed that an operating system had to be written in
assembly to be fast enough. This one was fast enough, and people could read it.

It could also travel. When Unix had to move to a different kind of computer, most of the C code could stay. Only a small part had to be
written again. This is called **portability**, and you know its basis already: source code is translated again for each kind of
processor.

That is the idea behind C to this day. **C is close to the machine, but not tied to one machine.** You decide yourself how
the bytes in memory are used, and C does little that you have not asked for. The price: C expects that you know what you are doing. While your
program runs, C hardly checks whether what it does makes sense. So it lets you make mistakes that other languages prevent.

```quiz
Q: What was the main advantage of writing Unix in C and not in assembly language?
- [x] Most of the code could be used again on a different computer :: Yes. A compiler for the new machine translates the same source code.
- [ ] C programs are always faster than assembly :: Assembly can be at least as fast. C was fast *enough*.
- [ ] C needs no compiler :: It does. Assembly needs a translator as well, but a simpler one.
why: Assembly belongs to one kind of processor. C source code can be compiled for many.
```

## What C is used for [Core]

You use C code every day, usually without seeing it:

| Where | Examples |
|---|---|
| operating systems | the Linux kernel, which is also inside Android phones; large parts of Windows and macOS |
| firmware | washing machines, cars, medical devices, keyboards, satellites |
| tools for programmers | Git, and the usual version of the language Python |
| databases | SQLite, which is built into phones and browsers |
| libraries | code for pictures, sound, compression and secure connections |

These have something in common. They must be small or fast, or they work directly with hardware. Often other programs are built on
top of them. Nearly every other language can call functions written in C, so C is also the language in which different languages meet.

C is *not* the first choice everywhere. For a website, a phone app or a quick analysis of some numbers, other languages get you there
in less time. And for new programs that have to be especially safe, some teams now choose Rust, a younger language that prevents many of the
memory mistakes that C allows.

So why learn C? Because it shows you what happens inside the computer. After C, words such as memory, address and byte are no longer
abstract. And if you want to write firmware, there is hardly a way around it.

## Who decides what C means? [Core]

At first, there was only Ritchie's own compiler. If you wanted to know whether something was correct C, you tried it with this compiler. In 1978, Ritchie and Brian Kernighan described the language in a book. Then other
people wrote compilers, and each understood some details differently. The same program could give different results.

So a committee wrote down exact rules. The result is the **C standard**: a document that says what a C program may look like, and what it has to do.
It was finished in 1989 in the USA. Since 1990 it belongs to ISO, the international organisation that also makes standards for
paper sizes and screws.

::: mental-model The rules of a game
The standard is like the rules of chess. Many companies make chess sets. They look different and cost different amounts, but the
rules are the same for all, so you can play with anybody.

Compilers are the chess sets. If you follow the rules, your program works with any of them.

**Where this breaks down:** the rules of chess cover every move. The C standard leaves some things open on purpose, because computers are
different. For example, it does not say exactly how large an `int` is. In such cases, compilers may differ.
You will see what that means at [the end of Part 2](02-08-when-c-makes-no-promise.md).
:::

The committee still works, and from time to time it publishes a new version. The versions are named after years:

| Name | Year | What it brought, in short |
|---|---|---|
| C89 or C90 | 1989, 1990 | the first standard (first in the USA, a year later for the whole world) |
| C99 | 1999 | many additions, such as new kinds of numbers |
| C11 | 2011 | support for programs that do several things at once |
| **C17** | 2018 | corrections, but no new features |
| C23 | 2024 | the newest version, with many small improvements |

The table shows the year of publication. C17 and C23 appeared a year later than their names say, because the names come from
the year in which the work was nearly finished.

This book uses **C17**. It is supported by all important compilers, and nearly everything in it is also true for C11 and C23. The new things in C23
have [chapters of their own](13-18-c23-new-keywords.md) in Part 13.

That is what `-std=c17` in your command means: "Follow the rules of C17." If you leave it out, GCC uses its own default. This default
changes from time to time. GCC 15, for example, uses C23 together with some additions of its own. If you want to know what you get,
say what you want.

### An old program meets a new compiler

The standard changes slowly and carefully, so old code usually still works. But not always. This program is written in the style of
the 1970s. Compare its third line with `int main(void)`. The word `int` says that `main` hands back a whole number, and in those days
you could leave it out:

```c file=old.c should-fail
#include <stdio.h>

main()
{
    printf("Greetings from the seventies.\n");
}
```

Compile it with the usual command, `gcc -std=c17 -Wall -Wextra -Wpedantic old.c -o old`. GCC refuses (from version 14 on; older versions
only give a warning):

```output for=old.c tool=compiler
old.c:3:1: error: return type defaults to ‘int’ [-Wimplicit-int]
    3 | main()
      | ^~~~
```

"Defaults to `int`" describes the old rule: if you did not say what `main` hands back, C assumed `int`. C99 removed that rule. If you tell
GCC to follow the first standard, the program works:

```console
$ gcc -std=c89 old.c -o old
$ ./old
Greetings from the seventies.
```

So whether a program is correct can depend on the version of the standard. You will find code like this in old books and on old
web pages. It is not nonsense. It is a different edition of the rules.

```quiz
Q: What does `-std=c17` do?
- [ ] It downloads the C17 compiler :: There is one GCC, and it knows several versions of the rules.
- [x] It tells GCC which version of the C standard to follow :: Yes. Without it, you get the default of your GCC version.
- [ ] It makes the program run only on computers from 2017 or later :: The option concerns the rules for your source code, not the age of the computer.
why: The standard exists in several versions, and a compiler can follow more than one.
```

## Three compilers [Core]

The standard is a document. It cannot translate anything. For that you need a compiler, and there are several. Three of them matter most on
PCs:

| | GCC | Clang | MSVC |
|---|---|---|---|
| Made by | the GNU project, since 1987 | the LLVM project, public since 2007 | Microsoft |
| Usual on | Linux, and most firmware tools | macOS; also used for Android | Windows, inside Visual Studio |
| Free to use | yes, open source | yes, open source | a free edition exists; not open source |
| Command | `gcc` | `clang` | `cl` |
| Asking for warnings | `-Wall -Wextra` | `-Wall -Wextra` | `/W4` |
| Choosing C17 | `-std=c17` | `-std=c17` | `/std:c17` |

*Open source* means that anybody may read the source code of the compiler and change it.

What does the choice mean for you?

- **Your C code is the same.** If it follows the standard, all three can compile it, apart from the few cases in the last point.
- **The messages differ.** Each compiler has its own words, and sometimes one notices a mistake that the others miss.
- **The additions differ.** Each compiler offers extra features that are not in the standard, called **extensions**. Code that uses
  them may not compile elsewhere. The option `-Wpedantic` in your command warns you about most of them.
- **How complete they are differs.** GCC and Clang follow new versions of the standard quite closely. MSVC was made mainly for C++, a related
  language. Some newer parts of C are missing in it, and so are some parts that the standard itself calls optional, which means that a
  compiler may leave them out.

This book uses GCC, because it is free, runs on Linux and is the most common compiler for firmware. If you know one, you can learn another
in an afternoon.

Be careful on a Mac. As [the chapter on setup](01-02-set-up-your-computer.md) said, the command `gcc` normally starts Clang there. If you want to know
which compiler you really have, type `gcc --version` and read the first line.

::: tip Which source can you trust?
When two web pages disagree about C, ask two questions. Which version of the standard do they mean? And do they describe the rule, or only what one
compiler did on one day? "It works on my computer" is not a rule.
:::

::: fun-fact A new B
Ken Thompson made the language B on a computer that had only 8K bytes of memory for it. That is about 8000 characters, or a few pages
of text, and the compiler had to fit in there. So he took the older language BCPL, and left out or shortened everything he could. Dennis Ritchie, who
tells this in his history of C, calls B "BCPL squeezed into 8K bytes".

C came from B, and it kept this short way of writing: `{` and `}` in place of words, `int` in place of "integer". Today, the memory of a PC is
more than a million times larger, and we still type the short names.
:::

## Mistakes everyone makes [Core]

::: mistake Learning from a page that is too old
**What you see:** you copy a program from an old web page, and GCC reports `return type defaults to ‘int’`, or `implicit declaration of
function`.

**Why:** the page follows an older version of C. In those days, you could leave out `int`, and you could also use `printf` without an `#include` line.
Newer versions of C do not allow this.

**Fixed:** write `int main(void)`, and add the missing `#include` lines:

```c file=new.c
#include <stdio.h>

int main(void)
{
    printf("Greetings from today.\n");
    return 0;
}
```

```output for=new.c
Greetings from today.
```

**How to avoid it:** look for the year. If a page writes `main()` without `int`, be careful with the rest of it as well.
:::

::: mistake Mixing up C, C++ and C#
**What you see:** you search the web for help, and the answer contains `cout << "Hello"`, which is C++, or `Console.WriteLine`, which is C#. GCC does
not understand it.

**Why:** these are three different languages. C++ grew out of C and has a great deal more in it. C# has little more in common with C than the letter and
the braces.

**Fixed:** in C, you print with `printf`.

**How to avoid it:** add "in C, not C++" to your search. Give your files the ending `.c`. With the ending `.cpp`, GCC treats them as C++.
:::

Some shorter ones:

- **"C is dead."** People have said so for decades. Look at the table of uses again.
- **"The newest version is always the best choice."** Many chips have older compilers. C17 works nearly everywhere.
- **"My compiler accepts it, so it is correct C."** Compilers accept extensions, too. Use `-std=c17 -Wpedantic`.

::: wondering
**Do I have to read the standard?** No. It is written for people who make compilers, and it is hard to read. This book tells you when a
detail in it matters.

**Is C++ simply a better C?** It is a different language, with other goals and habits. Knowing C will help you to learn it.

**Is C17 out of date now that C23 exists?** No. C23 added to C17 and changed a few things, but nearly every good C17 program is also a C23
program.
:::

## One source, two results [Deeper]

Can the version of the rules change what a program *does*? In rare cases, yes. This program looks harmless. It is compiled with the usual
command, so with the rules of C17:

```c file=trigraph.c broken
#include <stdio.h>

int main(void)
{
    printf("What??!\n");
    return 0;
}
```

```output for=trigraph.c tool=compiler
trigraph.c: In function ‘main’:
trigraph.c:5:17: warning: trigraph ‘??!’ converted to ‘|’ [-Wtrigraphs]
    5 |     printf("What??!\n");
```

```output for=trigraph.c
What|
```

The question marks are gone. In the 1980s, some keyboards had no `|` or `{`. So the first standard gave each missing character a
replacement of three characters that begins with `??`. They are called *trigraphs*, and `??!` means `|`. Hardly anybody needs them today, but the rule is still in C17.

C23 removed it. With `-std=c23`, GCC says that it ignores the trigraph, and the same file prints what you typed. (This needs GCC 14 or newer. For
GCC 13, the option is called `-std=c2x`.)

```console needs="gcc>=14"
$ gcc -std=c23 -Wall -Wextra -Wpedantic trigraph.c -o trigraph
trigraph.c: In function ‘main’:
trigraph.c:5:17: warning: trigraph ‘??!’ ignored, use ‘-trigraphs’ to enable [-Wtrigraphs]
    5 |     printf("What??!\n");
$ ./trigraph
What??!
```

You will probably never meet this by accident. But it shows why the version belongs in the command.

## What "conforming" means [Expert]

A compiler together with its library is called an *implementation*. If it does everything that the standard asks for, it is *conforming*. It may have
extensions, as long as they do not change what a correct program does.

The standard describes two kinds of environment for C programs. A **hosted** one has an operating system and the whole standard library. A PC is
one. A **freestanding** one needs only a small part of the library. There, a program does not even have to begin at `main`: the implementation decides
what the first function is called. The small computers inside devices often work like that. You will return to this in [Part 16](16-08-startup-code.md).

One detail concerns this book. GCC's extensions are of two kinds:

- **Some change what a correct C program does.** For example, without any `-std` option, GCC ignores trigraphs, although C17 has them. Then the program
  above prints `What??!`. The option `-std=c17` switches extensions of this kind off.
- **The others only add something**, such as an extra function or a new way to write something. They keep working with `-std=c17`, and GCC says
  nothing about it. That is why you also need `-Wpedantic`: it warns when you use one.

There is also the option `-std=gnu17`. It means "C17 with all extensions of GCC", and *gnu* is the name of the project that makes GCC. The chapters
about Linux and firmware use it, and they say so.

## Exercises [Core]

Save your answers in `my-work/01-08/`, and check them from there with
`python3 ../../tools/try.py 01-08 1`.

::: exercise 1 Three versions of the rules
Save this program as `ex1.c`. Compile it three times, with `-std=c99`, with `-std=c11` and with `-std=c17`, and run it each time. Predict
first: will the output differ?

```c file=ex1-start.c
#include <stdio.h>

int main(void)
{
    printf("C was born about 1972.\n");
    return 0;
}
```

```output for=ex1-start.c
C was born about 1972.
```

Then add a second line of output: `This program follows C17.`

::: hint
Does the program use anything that changed between these versions?
:::

::: hint
Add one more `printf` before `return 0;`.
:::

::: solution
```c file=ex1.c
#include <stdio.h>

int main(void)
{
    printf("C was born about 1972.\n");
    printf("This program follows C17.\n");
    return 0;
}
```

```output for=ex1.c
C was born about 1972.
This program follows C17.
```

The output is the same every time. Most of C has not changed for decades.
:::
:::

::: exercise 2 Complete the family tree
This program should print the ancestors of C and the first and the newest standard, from oldest to newest. Save it as `ex2.c`. Add `B`, `C89` and `C23` in
the right places, each on its own line.

```c file=ex2-starter.c starter
#include <stdio.h>

int main(void)
{
    printf("BCPL\n");
    printf("C\n");
    printf("C17\n");
    return 0;
}
```

::: hint
The letter C comes after B, in the alphabet and in history.
:::

::: hint
The number in the name of a standard is a year, without the century.
:::

::: solution
```c file=ex2.c
#include <stdio.h>

int main(void)
{
    printf("BCPL\n");
    printf("B\n");
    printf("C\n");
    printf("C89\n");
    printf("C17\n");
    printf("C23\n");
    return 0;
}
```

```output for=ex2.c
BCPL
B
C
C89
C17
C23
```
:::
:::

::: exercise 3 Bring an old program up to date
This program comes from another time. Save it as `ex3.c` and repair it, so that it compiles without a message with the usual command,
`gcc -std=c17 -Wall -Wextra -Wpedantic ex3.c -o ex3`. It should print `Old code, new rules.` and return 0.

```c file=ex3-starter.c starter
main()
{
    printf("Old code, new rules.");
}
```

::: hint
Compare it with any program of today. What stands above `main`, in front of `main` and in its round brackets?
:::

::: hint
When it compiles without a message, run it. Does the `$` of your terminal stand directly behind the text? Then a new line is missing.
:::

::: solution
```c file=ex3.c
#include <stdio.h>

int main(void)
{
    printf("Old code, new rules.\n");
    return 0;
}
```

```output for=ex3.c
Old code, new rules.
```

Four things were missing: the `#include` line, `int`, `void` and the `\n`. The `return 0;` is good style, but C17 does not need it in
`main`.
:::
:::

::: exercise 4 From an empty file
Write a program `ex4.c` that explains C to a friend in three lines:

- `C is close to the machine.`
- `C is not tied to one machine.`
- `The "C standard" sets the rules.`

::: hint
The third line contains two quotes that should be printed.
:::

::: hint
Inside the text, write `\"` for each of them.
:::

::: solution
```c file=ex4.c
#include <stdio.h>

int main(void)
{
    printf("C is close to the machine.\n");
    printf("C is not tied to one machine.\n");
    printf("The \"C standard\" sets the rules.\n");
    return 0;
}
```

```output for=ex4.c
C is close to the machine.
C is not tied to one machine.
The "C standard" sets the rules.
```
:::
:::

::: challenge 5 Years in hex
Write a program `ex5.c` that prints the year of C's birth and the year when C17 was published, in decimal and in hex. Replace the question marks.
Calculate on paper, as in [the chapter on hex](01-06-binary-and-hex.md). To check one of them in the shell, type `printf '%x\n' 1972`.

```
1972 = 0x???
2018 = 0x???
```

::: hint
You need three hex digits. From the right, their places are worth 1, 16 and 256.
:::

::: hint
256 fits seven times into 1972, and 180 is left. How often does 16 fit into 180?
:::

::: solution
```c file=ex5.c
#include <stdio.h>

int main(void)
{
    printf("1972 = 0x7b4\n");
    printf("2018 = 0x7e2\n");
    return 0;
}
```

```output for=ex5.c
1972 = 0x7b4
2018 = 0x7e2
```

1972 is 7 x 256 + 11 x 16 + 4, and 2018 is 7 x 256 + 14 x 16 + 2. Check it in the shell:

```console
$ printf '%x %x\n' 1972 2018
7b4 7e2
```
:::
:::

## Quiz [Core]

```quiz
Q: What is the C standard?
- [x] A document with the rules for C programs and compilers :: Yes. A committee works on it, and ISO publishes it.
- [ ] The compiler that all others are measured against :: No compiler has that role. The rules are written in a document.
- [ ] A library of ready-made functions :: That is the standard *library*. It is described in the standard.
why: The standard says what C is. Compilers put it into practice.

Q: Your program uses an extension of GCC. What does that mean?
- [ ] It runs faster than normal C :: Perhaps, perhaps not. An extension is about what you may write.
- [x] It may not compile with another compiler :: Yes. Extensions are additions that the standard does not contain.
- [ ] It is a C23 program :: Some extensions were later added to the standard, but in general the two have nothing to do with each other.
why: Only what is in the standard is the same everywhere.

Q: Which job would you probably *not* do in C?
- [x] A website for a small shop :: Right. It is possible in C, but other languages get you there much faster.
- [ ] The software inside a heart-rate sensor :: Small memory, close to the hardware: a typical job for C.
- [ ] A part of an operating system :: That is what C was made for.
why: C is strong where programs must be small, fast or close to the hardware.

Q: A friend's compiler gives a different *warning* for the same correct program. What do you conclude?
- [ ] One of the two compilers is broken :: Compilers may choose their warnings. The standard leaves that to them.
- [ ] The program is not C :: The message was a warning about a correct program.
- [x] Nothing bad. Compilers use their own words and look for different things :: Yes. Read both. A second opinion is useful.
why: The standard says which rules a compiler must check, but not how the messages look, and extra warnings are allowed.
```

## Summary [Core]

::: summary
- Dennis Ritchie made C at Bell Labs around 1972, for the Unix operating system.
- C is close to the machine, but not tied to one machine. It is used for operating systems, firmware and other things that must be small
  or fast.
- The C standard is the book of rules. This book uses the version C17, and that is why you type `-std=c17`.
- GCC, Clang and MSVC are three compilers for the same language. Messages and extensions differ.

| Word | Meaning |
|---|---|
| portability | the same source code works on different computers |
| C89, C99, C11, C17, C23 | versions of the standard |
| extension | an addition by one compiler |
| `-std=c17` | follow the rules of C17 |
| `-Wpedantic` | warn about code that is not in the standard |
:::

This is the end of the preparations. You have a computer that builds C programs, and you know how to use the terminal, how to read messages, how
to count in binary and how to plan. In Part 2 your programs begin to *remember* things.
