# Reading error messages

Somebody typed this program and forgot two characters. Can you see where?

```c file=cascade.c should-fail
#include <stdio.h>

int main(void)
{
    printf("Doors closed.\n);
    printf("Lift going up.\n")
    return 0;
}
```

A `"` is missing at the end of the text in line 5, and a `;` at the end of line 6. That is all. But look at what GCC says
about it:

```output for=cascade.c tool=compiler
cascade.c: In function ‘main’:
cascade.c:5:12: warning: missing terminating " character
    5 |     printf("Doors closed.\n);
      |            ^
cascade.c:5:12: error: missing terminating " character
    5 |     printf("Doors closed.\n);
      |            ^~~~~~~~~~~~~~~~~~
cascade.c:6:31: error: expected ‘)’ before ‘return’
    6 |     printf("Lift going up.\n")
      |                               ^
      |                               )
    7 |     return 0;
      |     ~~~~~~
cascade.c:5:11: note: to match this ‘(’
    5 |     printf("Doors closed.\n);
      |           ^
cascade.c:6:5: error: passing argument 1 of ‘printf’ makes pointer from integer without a cast [-Wint-conversion]
    6 |     printf("Lift going up.\n")
      |     ^~~~~~~~~~~~~~~~~~~~~~~~~~
      |     |
      |     int
In file included from cascade.c:1:
/usr/include/stdio.h:370:43: note: expected ‘const char * restrict’ but argument is of type ‘int’
  370 | extern int printf (const char *__restrict __format, ...);
      |                    ~~~~~~~~~~~~~~~~~~~~~~~^~~~~~~~
cascade.c:8:1: warning: format not a string literal and no format arguments [-Wformat-security]
    8 | }
      | ^
cascade.c:7:14: error: expected ‘;’ before ‘}’ token
    7 |     return 0;
      |              ^
      |              ;
    8 | }
      | ~
```

That is a lot of text for two small mistakes. It is full of words such as "pointer", "integer" and "cast", which
belong to later chapters. You can skip them today. Beginners often look at such a page, think that they have done everything wrong, and start
changing things at random. You will do something better: read three things in the first message, fix one mistake, and compile
again. This chapter shows you which three things.

::: goals
- Find the file, the line and the reason in any GCC message
- Tell an error from a warning, and know why you should not ignore either
- Work through a long list of messages without getting lost
- Look in the right place when the line that GCC names looks correct
:::

## The parts of a message [Core]

Start with a short message. Here a semicolon is missing at the end of line 5:

```c file=semicolon.c should-fail
#include <stdio.h>

int main(void)
{
    printf("Doors closed.\n")
    return 0;
}
```

```output for=semicolon.c tool=compiler
semicolon.c: In function ‘main’:
semicolon.c:5:30: error: expected ‘;’ before ‘return’
    5 |     printf("Doors closed.\n")
      |                              ^
      |                              ;
    6 |     return 0;
      |     ~~~~~~
```

The second line is the one that matters. It always has the same shape:

| Part | Here | It tells you |
|---|---|---|
| file | `semicolon.c` | in which file |
| line | `5` | in which line |
| column | `30` | how far along that line |
| kind | `error` | how serious it is |
| reason | `expected ‘;’ before ‘return’` | what GCC noticed |

Below that, GCC shows your own code again. The `^` marks the exact place, and a character on its own below it, here
`;`, is a suggestion: "perhaps this is missing". The suggestion is a guess, but often a good one.

The first line, `In function ‘main’`, only says which function the problem is in. At the moment you have
just one.

So read every message in this order: **line, kind, reason.** Then look at your code. Everything else can
wait.

The words sound strange until you have seen them a few times. These are the ones you will meet first:

| GCC says | It usually means |
|---|---|
| `expected ‘;’ before ...` | a `;` is missing just before this place |
| `missing terminating " character` | text in quotes has no quote at the end (the `^` points to the quote where the text begins) |
| `implicit declaration of function ...` | GCC has never heard of this function: a misspelt name, or a missing `#include` |
| `‘...’ undeclared` | GCC has never heard of this name: often a misspelt word |
| `No such file or directory` | a misspelt file name, or the wrong folder |
| `expected declaration or statement at end of input` | a `}` is missing |

To *declare* something means to tell the compiler that it exists, and what it is. That is what `#include <stdio.h>` does for
`printf`. "Implicit declaration" is GCC's way of saying "nobody has declared this".

"Expected" is GCC's favourite word. It means: "I was reading along, and by the rules of C something else should
have come here." A `token` is one piece of your code, such as a name, a number or a `;`. Names that
you never typed, such as `cc1` and `collect2`, are parts of GCC.

```quiz
Q: GCC prints `door.c:12:28: error: expected ‘;’ before ‘printf’`. Where do you look first?
- [ ] Line 28, character 12 :: The line comes first and the column second.
- [x] Line 12, near character 28 :: Yes. That is probably the end of the line. The `;` is missing there, before the `printf` on the next line.
- [ ] At the first line of the file, because mistakes start there :: GCC names a line. Begin there.
why: The numbers are line, then column. "Before" names the next thing that GCC found, which can be on the next line.
```

## Errors and warnings [Core]

GCC has two main kinds of messages.

An **error** means: "This is not C that I can translate." GCC makes no program. You have to fix it.

A **warning** means: "I can translate this, but it looks wrong." GCC makes the program anyway. Here is
one. In line 5, the writer typed only the text, and forgot `printf` and its round brackets:

```c file=forgot.c broken
#include <stdio.h>

int main(void)
{
    "Doors closed.\n";
    printf("Lift going up.\n");
    return 0;
}
```

```output for=forgot.c tool=compiler
forgot.c: In function ‘main’:
forgot.c:5:5: warning: statement with no effect [-Wunused-value]
    5 |     "Doors closed.\n";
      |     ^~~~~~~~~~~~~~~~~
```

There is a program now, and it runs:

```output for=forgot.c
Lift going up.
```

`Doors closed.` does not appear. For C, a text on its own is a correct statement. It does nothing, and that is
exactly what the warning says: `statement with no effect`. The words in square brackets,
`-Wunused-value`, are the name of this warning.

Imagine finding that without the warning, in a program with a thousand lines. The compiler would have told you,
in one second, which line to look at.

| | Error | Warning |
|---|---|---|
| Does GCC make a program? | no | yes |
| Is the code correct C? | no | it may be, but it probably does not do what you want |
| What do you do? | fix it | fix it as well |

**Treat a warning like an error.** In this book, a program is finished when GCC prints nothing at all. Now
and then a warning is harmless. But if you leave ten harmless ones on the screen, you will not notice the
eleventh, which is not.

GCC gives most warnings only if you ask for them, and that is what `-Wall -Wextra -Wpedantic` is for. Without these options, GCC compiles `forgot.c` in
silence:

```console
$ gcc -std=c17 forgot.c -o forgot
$ ./forgot
Lift going up.
```

### Two more kinds

A `fatal error` is an error after which GCC cannot go on reading at all. The usual cause is a file that it cannot
find:

```c file=studio.c should-fail
#include <studio.h>

int main(void)
{
    printf("Hello!\n");
    return 0;
}
```

```output for=studio.c tool=compiler
studio.c:1:10: fatal error: studio.h: No such file or directory
    1 | #include <studio.h>
      |          ^~~~~~~~~~
compilation terminated.
```

The name is `stdio.h`, not `studio.h`. After you fix it, more messages may appear, because GCC has not yet looked at
the rest of the file.

A `note` is not a problem of its own. It belongs to the message above it and adds a hint.

```quiz
Q: GCC printed one warning and no error. What is true?
- [x] There is a program, but it probably does not do what you meant :: Yes. Read the warning before you trust the program.
- [ ] There is no program, because something is wrong :: That is how errors work. A warning does not stop GCC.
- [ ] Everything is fine :: The program runs, but GCC saw something that looks like a mistake.
why: Errors stop the build. Warnings do not, and that makes them easier to overlook and more dangerous.
```

## Fix the first error first [Core]

Now back to the long list at the start of this chapter. Two characters were missing, but there were more than two
messages. Why?

::: mental-model Following directions
Somebody follows your written directions through a town: second street left, at the church turn right. If
the *first* step is wrong, they are soon in the wrong street. They report: "There is no church. There is no
bridge. There is no station." Those three complaints have one cause, and it is the first step.

GCC reads your code in the same way, from top to bottom. After one mistake it can lose its way, and then
correct lines look wrong to it.

**Where this breaks down:** GCC does not stop at the first problem. It tries to find its way back, and often
it succeeds. So a later message can also be a real, separate mistake.
:::

You cannot know which later messages are real. You do not need to. Use this method:

```flow alt="Compile. Is there a message? If yes, go to the first one, fix only this one, and go back to compiling. If no, run the program."
Compile -> Any message? -yes-> Go to the first one -> Fix only this one -> Compile
Any message? -no-> Run the program [good]
```

Try it on the list. The first message is about line 5: `missing terminating " character`. "Terminating" means
"at the end". (GCC says it twice here, once as a warning and once as an error. It is one problem.) The `^` points to the quote
where the text begins. The missing one belongs at the end of the text, between `\n` and the round bracket. Add it there, change nothing else,
save and compile again. (In the book, the new version has the name `cascade2.c`. You would go on with the same file.)

```c file=cascade2.c should-fail
#include <stdio.h>

int main(void)
{
    printf("Doors closed.\n");
    printf("Lift going up.\n")
    return 0;
}
```

```output for=cascade2.c tool=compiler
cascade2.c: In function ‘main’:
cascade2.c:6:31: error: expected ‘;’ before ‘return’
    6 |     printf("Lift going up.\n")
      |                               ^
      |                               ;
    7 |     return 0;
      |     ~~~~~~
```

One small message is left, and you know it already. Add the `;`, compile again, and GCC is silent.

Compare this message with the first list. There, GCC wanted a `)` in line 6, and even a second `;` in line 7, where there is one already. Both
suggestions were wrong. Because of the missing quote, GCC had lost its way, and took line 5 and line 6 for one long, broken statement. If
you had followed all of its suggestions, you would have made the program worse. That is why you look only at the first message.

Two habits make this method work:

- **Scroll up.** The terminal shows the end of a long list, but the message you need is the first one. If you cannot
  see where the list begins, type `clear` to empty the window, and compile again. Then scroll to the very top: the first
  message is there.
- **Change one thing at a time.** If you change three things and the message is gone, you do not know which one
  helped, and the other two may be new mistakes.

## When the line looks right [Core]

Sometimes you look at the line that GCC names, and there is nothing wrong with it. Remember what the line number
means. **It is the place where GCC noticed the problem, not always the place where you made it.** GCC reads from top to
bottom. So whatever confused it stands at that place or *before* it.

Here is a clear example. A closing brace is missing:

```c file=brace.c should-fail
#include <stdio.h>

int main(void)
{
    printf("Doors closed.\n");
    return 0;
```

```output for=brace.c tool=compiler
brace.c: In function ‘main’:
brace.c:6:5: error: expected declaration or statement at end of input
    6 |     return 0;
      |     ^~~~~~
```

GCC names line 6, `return 0;`. That line is perfect. What happened? In line 4, a `{` was opened. From then on, GCC waited for
the `}` that belongs to it. It read to the end of the file, the "end of input", and the `}` did not come. Only there could GCC be sure that
it was missing, so it named the last line that it had read.

The cause is the open `{` in line 4, and you find it by going upwards. Then you decide where its `}` belongs: here, in a new line below
`return 0;`.

So when a line looks right, go upwards:

```flow alt="Look at the line that GCC names. Is something wrong there? Yes: fix it. No: look at the end of the line before it. Is a semicolon missing there? Yes: add it. No: go further up and look for a quote, a round bracket or a brace that was opened and never closed."
Look at the line that GCC names -> Is something wrong there? -yes-> Fix it
Is something wrong there? -no-> Look at the line before it -> Is a `;` missing at its end? -yes-> Add it
Is a `;` missing at its end? -no-> Look further up for a `"`, `(` or `{` that was never closed
```

### When no line is named at all

One message looks different from all others. In this program, `main` is misspelt:

```c file=mian.c should-fail
#include <stdio.h>

int mian(void)
{
    printf("Doors closed.\n");
    return 0;
}
```

```output for=mian.c tool=compiler
/usr/bin/x86_64-linux-gnu-ld.bfd: /usr/lib/gcc/x86_64-linux-gnu/15/../../../x86_64-linux-gnu/Scrt1.o: in function `_start':
(.text+0x1b): undefined reference to `main'
collect2: error: ld returned 1 exit status
```

There is no line number, and no picture of your code. That is because your code was translated without any
problem: a function may be called `mian`. The trouble came one step later. A tool called the
**linker** (`ld` in the message) puts the finished program together. GCC adds a little code that starts `main`, as you saw in the
last chapter. This code asks for a function called `main`, and there is none. That is what "undefined reference to `main`" means:
"somebody asks for `main`, and nobody has it". No program was made. You can skip the long names in the message, such as `Scrt1.o` and `_start`: they
belong to that little code.

(If you misspell `printf`, you get an ordinary message with a line number instead, because GCC already notices it while it
translates.)

When you see `undefined reference`, look for a misspelt name, not for a missing semicolon. The linker
gets its own chapter in [Part 9](09-04-symbols-and-linking.md).

::: tip Search for the reason, not for your file
If you do not understand a message, search the web for it. Copy only the reason, such as
`expected declaration or statement at end of input`. Leave out your file name and the line numbers, because nobody
else has those. Thousands of people have had the same message before you.
:::

::: fun-fact The bug in the logbook
Programmers call a mistake in a program a **bug**. The word is older than computers: engineers had long used
it for a hidden fault in a machine. (A bug is also an insect.)

In September 1947, the Harvard Mark II, a computer as big as a room, did not work properly. Its engineers
looked for the cause, and found a real insect, a moth. It was stuck inside one of the many switches that the computer worked with. They taped it into the
logbook, the book in which they wrote down what happened each day, and wrote beside it: "First actual case of bug
being found." That was the joke: this time, the bug was a real bug.

The page with the moth still exists. It belongs to the Smithsonian museum in Washington. The engineers did one thing that is worth copying: they wrote down what
they found.
:::

## Mistakes everyone makes [Core]

::: mistake Fixing the last message first
**What you see:** the bottom of the list says something puzzling about a line that looks fine, and nothing you do to
that line helps. This program has one mistake, and the messages are about four different lines:

```c file=last.c should-fail
#include <stdio.h>

int main(void)
{
    printf("One\n);
    printf("Two\n");
    return 0;
}
```

```output for=last.c tool=compiler
last.c: In function ‘main’:
last.c:5:12: warning: missing terminating " character
    5 |     printf("One\n);
      |            ^
last.c:5:12: error: missing terminating " character
    5 |     printf("One\n);
      |            ^~~~~~~~
last.c:6:20: error: expected ‘)’ before ‘;’ token
    6 |     printf("Two\n");
      |                    ^
      |                    )
last.c:5:11: note: to match this ‘(’
    5 |     printf("One\n);
      |           ^
last.c:6:5: error: passing argument 1 of ‘printf’ makes pointer from integer without a cast [-Wint-conversion]
    6 |     printf("Two\n");
      |     ^~~~~~~~~~~~~~~
      |     |
      |     int
In file included from last.c:1:
/usr/include/stdio.h:370:43: note: expected ‘const char * restrict’ but argument is of type ‘int’
  370 | extern int printf (const char *__restrict __format, ...);
      |                    ~~~~~~~~~~~~~~~~~~~~~~~^~~~~~~~
last.c:8:1: warning: format not a string literal and no format arguments [-Wformat-security]
    8 | }
      | ^
last.c:7:14: error: expected ‘;’ before ‘}’ token
    7 |     return 0;
      |              ^
      |              ;
    8 | }
      | ~
```

**Why:** the first message is the real one. The rest follow from it, because the text in line 5 never ended
properly. Look at the last message: it wants a `;` in line 7, although there is one. If you add another one there, nothing
gets better.

**Fixed:** the missing quote in line 5.

```c
    printf("One\n");
```

**How to avoid it:** always scroll to the first message.
:::

::: mistake Running the program although GCC reported an error
Suppose that you wrote `semicolon.c` some time ago. At that time it printed `I am the old program.`, and you compiled it with the name
`doors` for the program. Today you changed the text in the file, and lost a `;`:

```console setup="gcc last-old.c -o doors"
$ gcc -std=c17 -Wall -Wextra -Wpedantic semicolon.c -o doors
semicolon.c: In function ‘main’:
semicolon.c:5:30: error: expected ‘;’ before ‘return’
    5 |     printf("Doors closed.\n")
      |                              ^
      |                              ;
    6 |     return 0;
      |     ~~~~~~                    
$ ./doors
I am the old program.
```

**What you see:** the program runs, but it prints something old.

**Why:** GCC made no new program, so `doors` is still the one from an earlier, successful compile.

**Fixed:** repair the error, compile again and then run.

**How to avoid it:** join the two commands with `&&`, as in [the terminal chapter](01-03-the-terminal.md). Then a failed
compile, the shell does not run the program.
:::

```c file=last-old.c hidden quiet
#include <stdio.h>

int main(void)
{
    printf("I am the old program.\n");
    return 0;
}
```

Some shorter ones:

- **Deleting the line that GCC complains about.** The message goes away, and so does the work that the line did.
- **Looking for the mistake in `stdio.h`.** Some messages also show a line from `/usr/include/stdio.h`. That file is
  fine. GCC only shows you the line in which `printf` is declared. Look at the line in your own file.
- **Reading the message as blame.** People who have written C for thirty years get these messages every day.
- **Forgetting to save.** If a message does not change after your repair, look at the line of code that GCC
  prints. If it shows your old text, the file was not saved.

::: wondering
**Why does GCC not repair the mistake itself, if it knows that a `;` is missing?** It does not know. It
guesses. A wrong repair that nobody notices would be worse than a message.

**My messages have different words. Why?** Another version of GCC, or another compiler, uses other words. The
order of line, kind and reason is nearly always the same.

**Can a program without errors and warnings still be wrong?** Yes. The compiler checks the language, not your
plan. If the program should print 3 and prints 4, no message will tell you.
:::

## Let GCC be stricter [Deeper]

Two options help if long lists bother you, or if you tend to overlook warnings.

`-fmax-errors=1` makes GCC stop after the first error. (Warnings do not count, so one may come before it.)

```console
$ gcc -std=c17 -Wall -Wextra -Wpedantic -fmax-errors=1 last.c -o last
last.c: In function ‘main’:
last.c:5:12: warning: missing terminating " character
    5 |     printf("One\n);
      |            ^
last.c:5:12: error: missing terminating " character
    5 |     printf("One\n);
      |            ^~~~~~~~
compilation terminated due to -fmax-errors=1.
```

`-Werror` turns every warning into an error, so there is no program until the warnings are gone:

```console
$ gcc -std=c17 -Wall -Wextra -Wpedantic -Werror forgot.c -o forgot
forgot.c: In function ‘main’:
forgot.c:5:5: error: statement with no effect [-Werror=unused-value]
    5 |     "Doors closed.\n";
      |     ^~~~~~~~~~~~~~~~~
cc1: all warnings being treated as errors
$ echo $?
1
```

Many teams use `-Werror` for their own work. For programs that others will compile, it can be a nuisance: a newer
GCC may have new warnings, and then the program no longer builds.

## What the standard asks for [Expert]

The *C standard* is the document with the rules of C, which `-std=c17` refers to. [The story of C](01-08-the-story-of-c.md) tells more
about it. It does not use the words "error" and "warning". It lists rules that a compiler has to check.
If a program breaks one of them, the compiler has to give at least one message, called a **diagnostic**. After that, it
may refuse the program or accept it.

So whether something is an error or a warning is often the choice of the compiler, and it can change.
Calling a function that was never declared was only a warning in GCC up to version 13. From version 14 on, it is an
error. `-Wpedantic` asks GCC to report everything that the standard wants reported. It does
not find every mistake. For some mistakes, the standard does not demand a message, and then it is up to you to avoid them.

## Exercises [Core]

Save your answers in `my-work/01-05/`, and check them from there with
`python3 ../../tools/try.py 01-05 1`.

::: exercise 1 Break it on purpose
Save this correct program as `ex1.c`, and compile and run it.

```c file=ex1-start.c
#include <stdio.h>

int main(void)
{
    printf("Floor 1\n");
    printf("Floor 2\n");
    return 0;
}
```

```output for=ex1-start.c
Floor 1
Floor 2
```

Now make each of these mistakes, one at a time. Before you compile, predict the line number and the reason.
Afterwards undo the mistake.

1. Remove the `;` at the end of line 5.
2. Remove the `}` in the last line.
3. Write `prinft` in line 6.

When the program is correct again, add a line that prints `Floor 3`.

::: hint
For the first two, look at `semicolon.c` and `brace.c` in this chapter. For the third one, look at `Printf` in
[the first chapter](01-01-your-first-program.md).
:::

::: hint
For the second one, GCC notices the problem only at the end of the file.
:::

::: solution
```c file=ex1.c
#include <stdio.h>

int main(void)
{
    printf("Floor 1\n");
    printf("Floor 2\n");
    printf("Floor 3\n");
    return 0;
}
```

```output for=ex1.c
Floor 1
Floor 2
Floor 3
```

The messages were: (1) line 5, `expected ‘;’ before ‘printf’`, (2) line 7, `expected declaration or statement at
end of input`, (3) line 6, `implicit declaration of function ‘prinft’`.
:::
:::

::: exercise 2 Let GCC tell you what is missing
This program is not finished. It should print `Doors open.` and `Mind the gap.` on two lines. Save it as `ex2.c`,
compile it, and complete it with the help of the messages.

```c file=ex2-starter.c starter
int main(void)
{
    printf("Doors open.\n");
    return 0;
```

::: hint
Begin with the first message. What makes `printf` available?
:::

::: hint
"End of input" means that the file ended too early. When it compiles, one line of output is still missing, and
GCC cannot know that.
:::

::: solution
```c file=ex2.c
#include <stdio.h>

int main(void)
{
    printf("Doors open.\n");
    printf("Mind the gap.\n");
    return 0;
}
```

```output for=ex2.c
Doors open.
Mind the gap.
```
:::
:::

::: exercise 3 Repair the program
This program should print the three lines `Going up.`, `Going down.` and `Stopped.`. It has four
mistakes. Save it as `ex3.c`, and fix only the first message each time before you compile again.

```c file=ex3-starter.c starter
#include <stdio.h>

int main(void)
{
    printf("Going up.\n);
    printf("Going down.\n")
    "Stopped.\n";
    Return 0;
}
```

::: hint
The mistakes are in four different lines, one in each of the lines 5 to 8.
:::

::: hint
One of them gives only a warning. For the last one, GCC says that a name is `undeclared`. In the first chapter,
a capital letter caused a similar problem.
:::

::: solution
```c file=ex3.c
#include <stdio.h>

int main(void)
{
    printf("Going up.\n");
    printf("Going down.\n");
    printf("Stopped.\n");
    return 0;
}
```

```output for=ex3.c
Going up.
Going down.
Stopped.
```

The four repairs: the quote in line 5, the `;` in line 6, the missing `printf` in line 7, and the small `r` in
line 8.
:::
:::

::: exercise 4 From an empty file
Without looking back, write a program `ex4.c` that prints your method, in three lines:

- `1. Compile.`
- `2. Fix the first message.`
- `3. Go back to 1.`

Try to get it through GCC without a single message. If one appears, use the method.

::: hint
Before you compile, check each line for its closing quote, its closing bracket and its `;`.
:::

::: hint
Each `printf` needs a `\n` at the end of its text.
:::

::: solution
```c file=ex4.c
#include <stdio.h>

int main(void)
{
    printf("1. Compile.\n");
    printf("2. Fix the first message.\n");
    printf("3. Go back to 1.\n");
    return 0;
}
```

```output for=ex4.c
1. Compile.
2. Fix the first message.
3. Go back to 1.
```
:::
:::

::: challenge 5 Be the compiler
Write a program `ex5.c` that prints this message and then reports a failure, as GCC does when it finds an error. The exit
status should be 1, so the last line of `main` is `return 1;`.

```
lift.c:5:9: error: missing "quote"
    5 | printf(Up\n);
      |        ^
```

::: hint
Which characters need a backslash? In the first chapter, you printed a `"` with `\"`, and a `\` with `\\`. One of them is
in the second line, between `Up` and `n`.
:::

::: hint
To print the two characters `\n`, write `\\n`.
:::

::: solution
```c file=ex5.c exit=1
#include <stdio.h>

int main(void)
{
    printf("lift.c:5:9: error: missing \"quote\"\n");
    printf("    5 | printf(Up\\n);\n");
    printf("      |        ^\n");
    return 1;
}
```

```output for=ex5.c
lift.c:5:9: error: missing "quote"
    5 | printf(Up\n);
      |        ^
```
:::
:::

## Quiz [Core]

```quiz
Q: GCC prints eleven messages. What do you do?
- [ ] Fix all eleven and then compile :: Many of them may not be real. You could spend time on correct lines, and damage them.
- [x] Fix the first one and compile again :: Yes. Often several others disappear with it.
- [ ] Start with the last one, because it is on the screen :: The last one is the one most likely to be a consequence of something earlier.
why: GCC reads from top to bottom, and one mistake can make later lines look wrong.

Q: GCC reports an error in line 8, but line 8 is correct. Where is the mistake most likely?
- [ ] In a line after line 8 :: GCC had hardly looked at those lines when it noticed the problem.
- [x] In a line before line 8 :: Right. Look for a missing `;`, or for a quote or brace that was never closed.
- [ ] In GCC :: Compilers do have bugs, but at this stage it is almost never the reason.
why: The number says where GCC noticed the problem. The cause is there or earlier.

Q: What does `undefined reference to ‘main’` tell you?
- [x] The linker found no function called `main` :: Yes. The name is probably misspelt.
- [ ] Line 1 is wrong :: The message names no line, because every line could be translated.
- [ ] `main` needs a semicolon :: A missing or extra semicolon gives a message from the compiler, with a line number.
why: The compiler translated your code. Then the linker could not put the program together.

Q: Why should you fix warnings, although the program runs?
- [ ] Because GCC deletes programs with warnings :: It does not. The program is there and can be run.
- [ ] Because warnings make the program slow :: Warnings are only messages. They do not change the program.
- [x] Because a warning usually points to something you did not mean :: Yes. In `forgot.c`, a whole line of output was missing.
why: The compiler found something suspicious and told you for free. Finding it yourself later takes much longer.
```

## Summary [Core]

::: summary
- Read a message in this order: line, kind, reason.
- An error means no program. A warning means a program that probably does something you did not want. Fix both.
- Fix the first message, compile again, and repeat until GCC is silent.
- The mistake is where GCC points, or before it.
- `undefined reference` comes from the linker, and usually means a misspelt name.

| GCC says | Look for |
|---|---|
| `expected ‘;’ before ...` | a missing `;` at the marked place |
| `missing terminating "` | a missing quote |
| `implicit declaration of function` | a misspelt name, or a missing `#include` |
| `end of input` | a missing `}` |
| `No such file or directory` | a misspelt file name |
| `statement with no effect` | something you forgot to write, such as `printf` |
| `undefined reference to ‘main’` | a misspelt `main` |
:::

You can now read what GCC tells you, and that will save you many hours. The next chapter is about numbers: how
a computer stores them with only two signs, and why programmers write some of them with letters.
