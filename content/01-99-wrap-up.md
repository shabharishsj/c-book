# Part 1 wrap-up

Eight chapters ago, you may never have seen a line of C. Now you can write a program, build it, run it, and repair it when GCC complains.
Before Part 2 begins, use all of that once in a small project of your own, and then find out what stayed in your memory.

::: goals
- Build a complete program from a drawing, in small steps
- Use escape sequences, exit statuses and the terminal without looking them up
- Find out which chapters of Part 1 deserve a second look
:::

## What you can do now [Core]

This picture holds most of Part 1:

```flow alt="Plan on paper. Write the code and save it. Compile with gcc. Is there a message? Yes: fix the first one, and go back to compiling. No: run the program. Is the output as planned? No: find the reason, and go back to writing. Yes: finished."
Plan on paper -> Write the code, save it -> Compile it with `gcc` -> Any message? -no-> Run the program -> Is the output as planned? -yes-> Finished [good]
Any message? -yes-> Fix the first one -> Compile it with `gcc`
Is the output as planned? -no-> Find the reason -> Write the code, save it
```

Go through the list and be honest. If you hesitate at a line, open that chapter for five minutes.

| Can you ... | If not, look here |
|---|---|
| write a program that prints two lines, from an empty file? | [Your first program](01-01-your-first-program.md) |
| type the whole `gcc` command, and say what each part does? | [Set up your computer](01-02-set-up-your-computer.md) |
| say where you are in the terminal, and move somewhere else? | [The terminal](01-03-the-terminal.md) |
| explain the difference between a program and a process? | [How computers run programs](01-04-how-computers-run-programs.md) |
| name the three things to read first in a GCC message? | [Reading error messages](01-05-reading-error-messages.md) |
| read `1011` and `0x2c`? | [Binary and hex](01-06-binary-and-hex.md) |
| trace a list of steps on paper? | [How to think through a problem](01-07-how-to-think-through-a-problem.md) |
| say what `-std=c17` refers to? | [The story of C](01-08-the-story-of-c.md) |

You do not have to know every detail by heart. It is enough to know that something exists and where to find it.

## Project: a card about you [Core]

You will write a program that prints a small card with a name on it. First you build the card of Ada Byte, a person who does not exist,
because the script can check that one. Then you change it into your own.

This is the finished card. It is the plan, so look at it closely before you type anything:

```
+------------------------------+
|  ADA BYTE                    |
|  "Small steps, every day."   |
|                              |
|  Learning: C (C17)           |
|  Started:  2026 = 0x7ea      |
|                              |
|    /\_/\                     |
|   ( o.o )                    |
|    > ^ <                     |
+------------------------------+
```

### Step 1: understand it

Answer these questions on paper:

- How many lines does the card have, and how many characters are in each line?
- Which lines are the same?
- Which characters need a backslash in C?

The answers: the card has 11 lines, and each has 32 characters: `|`, then 30, then `|`. The first and the last line are the same, and so are the
two lines without any text. The quotes and the backslashes of the cat's ears need a backslash.

::: tip Every line is equally long
The right edge is straight only if every line has 32 characters *in the output*. Do not count them in your code. `\"` and `\\` are two
characters in the code, but only one on the card. So lines with escape sequences look too long in the editor, and that is correct.
:::

### Step 2: build it in pieces

1. Open a new terminal in VS Code. It starts in the book folder. Type `mkdir my-work/01-99` and `cd my-work/01-99`. Then make the file
   `ex1.c` in this folder.
2. Write the parts that every program needs: `#include`, `main`, the braces and `return 0;`. Compile.
3. Print the top edge and the bottom edge. Compile, run and look.
4. Print one line without text between them: `|`, 30 spaces and `|`. Is the right edge straight?
5. Copy that line and put the text in, one line at a time. Each character that you add to the card replaces one space.
6. Leave the cat for the end. It has the most backslashes.

::: project 1 Ada's card
Print the card exactly as shown above. Save the program as `my-work/01-99/ex1.c`. To check it, type
`python3 ../../tools/try.py 01-99 1` in that folder.

::: hint
Begin with the two lines that have no text: the edge, `+`, 30 times `-` and `+`, and the empty line, `|`, 30 spaces and `|`.
:::

::: hint
If the right edge jumps in one line, count the characters in the *output* of that line. Then add or remove spaces before the last `|`.
:::

::: hint
The ears of the cat are `/\_/\`. In C, you write `/\\_/\\`.
:::

::: solution
```c file=ex1.c
#include <stdio.h>

int main(void)
{
    printf("+------------------------------+\n");
    printf("|  ADA BYTE                    |\n");
    printf("|  \"Small steps, every day.\"   |\n");
    printf("|                              |\n");
    printf("|  Learning: C (C17)           |\n");
    printf("|  Started:  2026 = 0x7ea      |\n");
    printf("|                              |\n");
    printf("|    /\\_/\\                     |\n");
    printf("|   ( o.o )                    |\n");
    printf("|    > ^ <                     |\n");
    printf("+------------------------------+\n");
    return 0;
}
```

```output for=ex1.c
+------------------------------+
|  ADA BYTE                    |
|  "Small steps, every day."   |
|                              |
|  Learning: C (C17)           |
|  Started:  2026 = 0x7ea      |
|                              |
|    /\_/\                     |
|   ( o.o )                    |
|    > ^ <                     |
+------------------------------+
```
:::
:::

### Step 3: make it yours

Now copy the program, so that Ada's card stays as it is:

```console setup="mkdir 01-99; cp ex1.c 01-99; cd 01-99"
$ cp ex1.c me.c
$ ls *.c
ex1.c  me.c
```

The second command only checks the result: it lists all files whose names end in `.c`.

Change `me.c`. Here are some ideas, from easy to hard:

- your own name, and a sentence that you like, in quotes
- the year in which *you* started, in decimal and in hex
- a different animal, or a small house
- a wider card, for a longer sentence. Which lines have to change? (All of them. That is a good reason to plan the width first.)

There is no single right answer, so the script cannot check this one. Check it yourself: does it compile without a message, and is the right edge
straight?

::: mental-model The drawing and the house again
In [the chapter about problems](01-07-how-to-think-through-a-problem.md), the plan was the drawing and the code was the house. Here the
picture of the card was the drawing. You built one piece at a time, and after each piece you compared the two. The
projects at the end of the later parts are larger, but the way of working is the same.

**Where this breaks down:** here you got a finished drawing. From now on, you will more and more often have to make it yourself.
:::

## One more repair [Core]

::: exercise 2 The broken doorbell
This program plays a doorbell at which nobody opens the door. It should print `Ding` and `dong!` on two lines, and then report a failure
with the number 3. It has
six mistakes, and they come from all over Part 1. GCC finds only some of them. Save it as `ex2.c`
in `my-work/01-99`, and check it with `python3 ../../tools/try.py 01-99 2`.

```c file=ex2-starter.c starter
#include <studio.h>

int main(void)
{
    printf("Ding")
    return 3;
    Printf("dong!/n");
}
```

::: hint
Fix the first message, compile, and repeat. When GCC is silent, compare the output with the task.
:::

::: hint
Look at the order of the lines. What happens to a statement after `return`?
:::

::: hint
Look at the direction of the slash in the last text, and at the end of the first text.
:::

::: solution
```c file=ex2.c exit=3
#include <stdio.h>

int main(void)
{
    printf("Ding\n");
    printf("dong!\n");
    return 3;
}
```

```output for=ex2.c
Ding
dong!
```

The six mistakes: `studio.h` in place of `stdio.h`; no `\n` after `Ding`; no `;` at the end of that line; `return` before the last
`printf`; a capital `P`; and `/n` in place of `\n`.
:::
:::

::: mistake Stopping when GCC is silent
After the first repairs, GCC says nothing more. Many people stop there. But silence means only that the program follows the rules of C. In
the doorbell, GCC reports three of the six mistakes and says nothing about the others.

**How to avoid it:** have the expected output ready before you run the program, and compare every line and the exit status.
:::

## Mixed quiz [Core]

These questions come from the whole of Part 1, in no special order. Try to answer before you look at the choices. An explanation
appears after you check each answer.

```quiz
Q: You type `./card`, and the shell says `No such file or directory`. The file `card.c` is in the folder. What is most likely?
- [ ] The program has an error in it :: Then GCC would have told you, when you compiled.
- [ ] You need `sudo` :: Running your own program never needs that.
- [x] You have not compiled it yet :: Yes. `card.c` is only the source code. There is no program called `card`.
why: `gcc` makes the program from the source file. Before that, there is nothing to run.

Q: What does `printf("a\\nb\n");` print?
- [ ] `a` and `b` on two lines :: Read the text in pairs. `\\` is a backslash, and then comes an ordinary `n`.
- [ ] `a\\nb` on one line :: Two backslashes in the code print one.
- [x] `a\nb` on one line :: Yes. `\\` prints one backslash, `n` is just a letter, and the last `\n` ends the line.
why: Inside quotes, `\\` is one escape sequence. The `n` after it has nothing to do with it.

Q: You are in `/home/ada/c-book/my-work/01-05`. Which command takes you to `/home/ada/c-book/tools`?
- [x] `cd ../../tools` :: Yes. Two steps up is the book folder.
- [ ] `cd ../tools` :: One step up is `my-work`, and it has no `tools`.
- [ ] `cd /tools` :: A path that starts with `/` begins at the top of the tree.
why: Go up once for each folder you want to leave, and then down.

Q: Which of these numbers is the same as `0x1a`?
- [x] 26 :: Yes. 16 + 10.
- [ ] 11 :: `a` is 10, and the `1` is worth 16.
- [ ] `00011100` :: That is `0x1c`. The right half should be `1010`.
why: `0x1a` is 1 x 16 + 10, or `00011010`.

Q: The programs `check` and `start` each print a line of text. You type `./check && ./start`, and only the text of `check` appears. What do you know?
- [ ] `check` printed the wrong text :: The shell does not read the text. It looks only at the exit status.
- [x] `check` returned a number other than 0 :: Yes. So the shell did not start `start`.
- [ ] `start` printed nothing :: It did not even run.
why: `&&` starts the second command only after an exit status of 0.

Q: GCC shows a warning in line 9 and, below it, an error in line 14. What do you do first?
- [ ] Fix line 14, because an error is worse :: The error may be a consequence of the problem in line 9.
- [x] Look at line 9 :: Yes. The first message first, whatever its kind.
- [ ] Run the program and see what happens :: Because of the error, there is no new program.
why: GCC reads from top to bottom, so begin where the trouble begins.

Q: Where is your program while it runs?
- [x] In memory, as a process :: Yes. When it ends, Linux takes the memory back.
- [ ] Only on the disk :: The file stays there, but the processor works with what is in memory.
- [ ] In the terminal :: The terminal shows the output. It does not run the program.
why: Starting a program loads it into memory. A process is the running program with its memory.

Q: A way through a garden is 20 metres long, and there is a lamp every 5 metres, also at both ends. How many lamps are there?
- [ ] 4 :: That is the number of gaps. Draw it.
- [x] 5 :: Yes. Four gaps, and one lamp more.
- [ ] 6 :: Test the smallest case: 5 metres need two lamps, 10 metres need three.
why: It is the fence again. This kind of mistake is called off-by-one.

Q: You compile a correct program with `-std=c17` and later with `-std=c23`. What do you expect?
- [ ] Two completely different programs :: The versions of the standard differ in details, not in the basics.
- [x] Nearly always the same result :: Yes. Most of the language did not change.
- [ ] An error, because a file can have only one version :: The option belongs to the command, not to the file.
why: New versions of the standard take care not to break old code. The exceptions are rare.

Q: What does the backslash do in `printf("\"");`?
- [ ] It is printed in front of the quote :: Only `\\` prints a backslash.
- [ ] It starts a new line :: That is `\n`.
- [x] It says that the quote after it belongs to the text :: Yes. Without it, the text would end there.
why: A `"` normally ends the text. `\"` prints one instead.
```

If you had eight or more right at the first try, go on. If not, do not worry. Read the explanations, and try the quiz once more
tomorrow. You remember things much better if you come back to them after a day.

## Summary [Core]

::: summary
- You plan first, then you write and compile in small pieces.
- You fix the first message first, and you compare the output with the plan.
- You know that `return` reports success or failure, and `echo $?` shows it.
- From Part 2 on, each chapter adds one new tool to this way of working.

| Command | Use |
|---|---|
| `gcc -std=c17 -Wall -Wextra -Wpedantic me.c -o me` | build |
| `./me` | run |
| `echo $?` | see the exit status |
| `python3 ../../tools/try.py 01-99 1` | check project 1 of this chapter |
:::

So far, your programs always say the same thing. In Part 2 they learn to store values, to calculate with them and to print the results.
