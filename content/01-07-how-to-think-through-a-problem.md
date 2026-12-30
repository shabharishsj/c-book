# How to think through a problem

On 23 September 1999, a spacecraft reached Mars after a journey of more than nine months. It was meant to fly around the
planet and study its weather. Instead it came far too low, and it was lost.

What had happened? On the journey, the spacecraft fired its small engines from time to time. Each time, this pushed it a tiny
bit to the side. People on Earth had to know how strong each push was, because they used it to calculate where the spacecraft was.
Two programs on Earth worked together on this:

1. The first program calculated the strength of each push, and wrote the number into a file. It used *pounds*, a unit that is
   common in the USA.
2. The second program read the number and calculated the path. It expected *newtons*, the unit that is used in science.
   One pound is about 4.4 newtons.

Suppose that the first program wrote the number 10:

| | It means | In newtons |
|---|---|---|
| the first program writes 10 | 10 pounds | about 44 |
| the second program reads 10 | 10 newtons | 10 |

So the second program believed that every push was more than four times weaker than it really was. The mistakes added up for
months. In the end, the spacecraft was not where everybody thought it was.

Each program did what its authors wanted. But nobody had made sure that the authors wanted the same thing. No compiler can find such a
mistake. It happened before the code, in the understanding of the problem. This chapter is about that part of the work.

::: goals
- Turn a vague task into a clear one, with examples
- Solve a problem on paper before you write code
- Write a solution as steps in plain words
- Trace those steps by hand, and find mistakes in them
- Turn the steps into a program, piece by piece
:::

There is little C in this chapter, on purpose. People who get stuck in front of an empty file often know enough C. What they
do not know yet is what the program should do, step by step.

## The five steps [Core]

Here is a method that works for tiny problems and for big ones:

```flow alt="Understand the problem, make examples, write the steps in words, and trace them: follow them by hand. Is the result right? If yes, write the code. If no, go back to writing the steps."
Understand the problem -> Make examples -> Write the steps in words -> Trace them: follow them by hand -> Is the result right? -yes-> Write the code [good]
Is the result right? -no-> Write the steps in words
```

Only the last of the five is typing. Beginners are often ashamed that they sit and think. That *is* the work.

::: mental-model A drawing before the house
Nobody builds a house by putting bricks on a field and waiting to see what it becomes. First there is a drawing. On paper,
moving a wall takes a minute. In a finished house, it takes weeks.

Your steps in plain words are the drawing, and the code is the house.

**Where this breaks down:** code is much easier to change than a house. So the drawing does not have to be perfect. Plan a
little, build a little, look at it, and plan again.
:::

You will follow the method with one small problem:

> A fence is 10 metres long. There is a post every 2 metres. How many posts do you need?

Decide on an answer now, before you read on. Write it down.

## Understand and make examples [Core]

First say the problem again in your own words, and answer three questions:

| Question | For the fence |
|---|---|
| What do I know at the start? | the length, 10 m, and the distance between posts, 2 m |
| What should come out? | the number of posts |
| Which rules apply? | a post every 2 m; and is there a post at each end? |

The third question found something. The task does not say whether there is a post at both ends. A fence usually has one, so
let us decide: yes. When you work for somebody else, *ask*. A wrong guess here makes everything after it wrong, however good the
code is.

What you know at the start is called the **input**, and what should come out is the **output**. You have met these words already. They
fit a problem on paper just as well as a program.

Now make examples, and begin with the smallest one you can think of. Draw it. Here `|` is a post and `==` is two metres of
fence:

| Length | Drawing | Posts |
|---|---|---|
| 2 m | `\|==\|` | 2 |
| 4 m | `\|==\|==\|` | 3 |
| 6 m | `\|==\|==\|==\|` | 4 |

Do you see it? Many people answer 5 to the first question, because 10 divided by 2 is 5. But 5 is the number of *gaps*. There is
always one post more than there are gaps, so the answer is 6.

An example that you worked out by hand does two jobs. It shows you how the problem behaves, and later it tells you whether your
program is right. Always write it down *before* you see what the program says.

```quiz
Q: A task says: "Print the numbers between 3 and 6." What should you do first?
- [ ] Write a program that prints 3, 4, 5 and 6 :: Perhaps. But somebody else may mean only 4 and 5.
- [x] Find out whether 3 and 6 belong to it :: Yes. "Between" is not clear, and both answers make sense.
- [ ] Write a program that prints 4 and 5 :: Perhaps. But then you have guessed.
why: The edges of a problem are where people misunderstand each other. Ask, or write down your decision.
```

## Write the steps in words [Core]

Now describe how to get from the input to the output. Use plain language, one small action on each line, and give each line a
number. A list of steps that leads to a result is called an **algorithm**.

For the fence, imagine that you walk along it and set the posts:

1. Set the first post at the start, and count 1.
2. If you are at the end of the fence, stop. The count is the answer.
3. Walk 2 metres, set a post, and add 1 to the count.
4. Go back to step 2.

How small should a step be? Small enough that somebody who does not know the problem could follow it without asking. "Find the number
of posts" is not a step. It is the problem again.

If a step is still too big, treat it as a small problem of its own, and split it in the same way. That is how large
programs are made. Nobody can think about a whole browser at once, but people can think about one small part.

Here is a second algorithm. It finds the highest number in a list, such as a list of temperatures. Each of these lines prints
one step, and the lines have been mixed up:

```reorder for=highest.c lines=5-8
Put the lines in order, so that the printed steps find the highest number in a list.
```

```c file=highest.c hidden
#include <stdio.h>

int main(void)
{
    printf("Remember the first number.\n");
    printf("Go to the next number. None left? Stop.\n");
    printf("If it is higher, remember it instead.\n");
    printf("Go back to step 2.\n");
    return 0;
}
```

The finished program prints this. Step 2 is the way out: as soon as there is no next number, you do not go on to step 3, and
the number you remember is the answer.

```output for=highest.c
Remember the first number.
Go to the next number. None left? Stop.
If it is higher, remember it instead.
Go back to step 2.
```

## Trace by hand [Core]

You have steps. Are they right? You can find out without a computer: be the computer yourself.

**Tracing** means that you follow the steps one by one, exactly as they are written, and note every value that
changes. Make a table with one column for each value.

Here is the trace for the fence of 10 metres:

| Step | What happens | Place | Count |
|---|---|---|---|
| 1 | set the first post | 0 m | 1 |
| 2 | not at the end | 0 m | 1 |
| 3 | walk and set | 2 m | 2 |
| 2, 3 | not at the end; walk and set | 4 m | 3 |
| 2, 3 | not at the end; walk and set | 6 m | 4 |
| 2, 3 | not at the end; walk and set | 8 m | 5 |
| 2, 3 | not at the end; walk and set | 10 m | 6 |
| 2 | at the end: stop | 10 m | **6** |

The result agrees with the drawing. The important word is *exactly*. Do what the step says, not what you meant. If you
skip ahead because "it is clear what happens", you trace your wish and not your steps.

### A trace that finds a mistake

Somebody writes the steps for the highest number a little differently:

1. Remember 0.
2. Go to the next number. If there is none, the remembered one is the answer.
3. If it is higher than the one you remember, remember it.
4. Go back to step 2.

They try it with the temperatures 12, 19 and 15:

| Next number | Is it higher? | Remembered |
|---|---|---|
| (start) | | 0 |
| 12 | 12 is higher than 0 | 12 |
| 19 | 19 is higher than 12 | 19 |
| 15 | no | **19** |

That is right. Then winter comes, and the list is -5, -3 and -8. What does the trace give now? Do it yourself before you
read on.

| Next number | Is it higher? | Remembered |
|---|---|---|
| (start) | | 0 |
| -5 | no | 0 |
| -3 | no | 0 |
| -8 | no | **0** |

The result is 0, and that number is not even in the list. The first example was too friendly to show the problem. The repair is
in the version you put in order above: start with the *first number of the list*, not with 0.

So choose your examples with care. Try a normal case, and then try to break your steps:

- the smallest case, such as a list with one number, or a fence of 0 metres
- negative numbers, zero, and very large numbers
- all values the same
- exactly at the edge, such as the last post

```quiz
Q: You trace the *repaired* steps with a list that has only one number, 7. What is the result?
- [ ] 0 :: That would come from the version that starts with 0, and only for a number that is not higher than 0.
- [ ] There is no result :: Step 1 already remembers a number. The list has one, so there is a result.
- [x] 7 :: Yes. You remember 7. There is no next number, so you stop.
why: Follow the steps exactly: remember the first number, look for the next one, find none, stop.
```

## From steps to code [Core]

Now, at last, the code. You translate your steps one at a time. There is a limit today: a program that counts has to remember a
number, and you will learn that in the next part. So far you can only print. So we choose a task that needs no memory, and let the program
*draw* the fence. The steps become:

1. Draw the first post.
2. Draw two metres of fence and a post, five times.
3. End the line.

```c file=fence.c
#include <stdio.h>

int main(void)
{
    printf("|");
    printf("==|");
    printf("==|");
    printf("==|");
    printf("==|");
    printf("==|");
    printf("\n");
    printf("6 posts\n");
    return 0;
}
```

```output for=fence.c
|==|==|==|==|==|
6 posts
```

The 6 in the last line was typed in by hand, so it proves nothing. The drawing does: count its posts, and compare them with your
example. Five gaps, six posts. Notice that the first line of the program does step 1, the
next five lines do step 2, and so on. When code follows the plan, you can check it against the plan.

Writing `printf("==|");` five times is boring, and your steps already said it better: "five times". In
[Part 3](03-06-counting-with-for.md), you will learn to say that in C.

### Build it in small pieces

Do not type the whole program and then compile it for the first time. Work like this:

1. Write the frame: `#include`, `main`, the braces and `return 0;`. Compile.
2. Add the first post. Compile and run.
3. Add one gap with its post. Compile, run and look.
4. Add the rest.

If something breaks, you know where to look: in the piece you have just added.

### Tracing C code

You can trace a program in the same way as steps in words. The value that changes here is the text on the screen. Trace this
program on paper before you look at the table below it:

```c file=trace.c
#include <stdio.h>

int main(void)
{
    printf("A");
    printf("B\nC");
    printf("\n");
    printf("D\n");
    return 0;
}
```

| After code line | Unfinished line on the screen | Finished lines on the screen |
|---|---|---|
| 5 | `A` | |
| 6 | `C` | `AB` |
| 7 | (empty) | `AB`, `C` |
| 8 | (empty) | `AB`, `C`, `D` |

```output for=trace.c
AB
C
D
```

When a program does something you do not understand, trace it on paper. It feels slow. But it is much faster than changing lines at
random and hoping.

::: tip Explain it to a duck
Many programmers explain a problem aloud to somebody who does not answer, such as a rubber duck on the desk. To explain a step,
you have to know exactly what it does. Quite often you hear your own mistake in the middle of a sentence.
:::

::: bug-story More than one mistake
The spacecraft from the start of this chapter was the *Mars Climate Orbiter*. After it was lost, a group of investigators wrote a report.
They found that several things had gone wrong, one after the other:

1. The two teams had a written agreement: all numbers in the file are in newtons. The first program did not follow it.
2. Before the flight, the programs were tested. But the tests did not show the difference.
3. During the flight, some people noticed that the calculated path did not fit well with what they measured. They said so, but
   nobody followed it up properly.

So the report did not only blame the people who had written the program. It asked for better checks, and it asked people to speak up when
something looks odd.

The lesson for you is small and practical. Write the unit next to every number: "10 m", not "10". And if a result looks odd, do not
explain it away. Find out why.
:::

## Mistakes everyone makes [Core]

::: mistake One too few, or one too many
```c file=fence-short.c broken
#include <stdio.h>

int main(void)
{
    printf("==|");
    printf("==|");
    printf("==|");
    printf("==|");
    printf("==|");
    printf("\n");
    return 0;
}
```

```output for=fence-short.c
==|==|==|==|==|
```

**What you see:** no error and no warning. The fence has five posts, and its left end hangs in the air.

**Why:** the writer thought "10 divided by 2 is 5" and forgot the first post. This mistake is so common that it has a name:
the *off-by-one error*. Experienced programmers make it, too.

**Fixed:** draw the first post before the five pieces, as in `fence.c`.

**How to avoid it:** test with the smallest case. For a fence of 2 metres, the drawing shows two posts at once.
:::

::: mistake Testing only the friendly case
**What you see:** the program was right every time you tried it. Then somebody else uses it, and the answer is wrong.

**Why:** you tested with the example that you had in mind while writing. The version with "Remember 0" was right for every
summer day.

**Fixed:** trace at least one normal case, one smallest case and one case that you find unpleasant.

**How to avoid it:** write the examples down before the steps. Later you will be tempted to choose only those that work.
:::

Some shorter ones:

- **Typing at once.** If you do not know what the program should do for one example, you cannot write it. Go back to the paper.
- **Planning for days.** If the plan does not get better any more, build a small piece of it. That will teach you more.
- **Solving a different problem.** When you have finished, read the task once more, slowly.

::: wondering
**Do real programmers do this?** Yes, although not always on paper. With experience, small problems need only a moment.
For hard ones, everybody draws boxes and arrows.

**What if I cannot find any steps?** Solve one small example by hand, slowly, and write down everything that you do, also the
things that seem too simple. Those notes are your first version of the steps.

**Is there only one right answer?** No. Two correct algorithms can look quite different. First make one that works. Then
ask whether it could be simpler.
:::

## Pseudocode and flowcharts [Deeper]

There are two well-known ways to write down an algorithm.

**Pseudocode** is a mixture of plain words and the form of a program. It has no fixed rules. You indent the
steps that belong together:

```text file=highest.txt
remember the first number
while there is a next number:
    if the next number is higher than the remembered one:
        remember the next number
the remembered number is the answer
```

A *flowchart* shows the same with boxes and arrows, like the picture of the five steps above. It is good for showing decisions, but
it soon becomes large.

Use whichever helps you think. Neither is a duty, and nobody will compile them.

## Exercises [Core]

Save your answers in `my-work/01-07/`, and check them from there with
`python3 ../../tools/try.py 01-07 1`. Do the paper part each time. It is the real exercise.

::: exercise 1 Trace, then change
Trace this program on paper, with a table like the one above. How many lines does it print, and what is on each? Then save it as
`ex1.c` and run it.

```c file=ex1-start.c
#include <stdio.h>

int main(void)
{
    printf("To");
    printf("day\n");
    printf("is\na");
    printf(" good day.\n");
    return 0;
}
```

```output for=ex1-start.c predict
Today
is
a good day.
```

Now change one of the four `printf` lines, so that it prints two lines: `Today` and `is a good day.`

::: hint
Which `\n` cuts the sentence into pieces?
:::

::: hint
If you only remove that `\n`, the two words touch. What do you have to put in its place?
:::

::: solution
```c file=ex1.c
#include <stdio.h>

int main(void)
{
    printf("To");
    printf("day\n");
    printf("is a");
    printf(" good day.\n");
    return 0;
}
```

```output for=ex1.c
Today
is a good day.
```
:::
:::

::: exercise 2 Complete the plan
A shelf is 6 metres wide. It is made of boards that are 2 metres long, and there is a support at each end and at each place where two boards
meet. This program should draw it, with `I` for a support and `____` for a board, and then print the numbers. Work out the numbers
with a drawing first. Save it as `ex2.c` and complete it.

```c file=ex2-starter.c starter
#include <stdio.h>

int main(void)
{
    printf("I");
    printf("____I");

    printf("\n");
    printf("Boards: ?\n");
    printf("Supports: ?\n");
    return 0;
}
```

::: hint
How many boards of 2 metres make 6 metres?
:::

::: hint
It is the fence again. There is one support more than there are boards.
:::

::: solution
```c file=ex2.c
#include <stdio.h>

int main(void)
{
    printf("I");
    printf("____I");
    printf("____I");
    printf("____I");
    printf("\n");
    printf("Boards: 3\n");
    printf("Supports: 4\n");
    return 0;
}
```

```output for=ex2.c
I____I____I____I
Boards: 3
Supports: 4
```
:::
:::

::: exercise 3 Repair the steps
This program prints an algorithm for finding the **lowest** number in a list. Trace it with the list 4, 9, 2. It gives a
wrong result. Two of the printed steps have to change. Find out which ones, and why. Save the program as `ex3.c` and correct
them. Each repair replaces only one or two words, and you have seen all the words you need in this chapter.

```c file=ex3-starter.c starter
#include <stdio.h>

int main(void)
{
    printf("1. Remember 0.\n");
    printf("2. Go to the next number. If there is none, stop.\n");
    printf("3. If it is higher, remember it.\n");
    printf("4. Go back to step 2.\n");
    return 0;
}
```

::: hint
What does the trace remember after 4, after 9 and after 2?
:::

::: hint
If you repair only step 3, trace again. No number in the list is lower than 0. For the script, step 1 should end with `the first
number.`, and step 3 should say `lower`.
:::

::: solution
```c file=ex3.c
#include <stdio.h>

int main(void)
{
    printf("1. Remember the first number.\n");
    printf("2. Go to the next number. If there is none, stop.\n");
    printf("3. If it is lower, remember it.\n");
    printf("4. Go back to step 2.\n");
    return 0;
}
```

```output for=ex3.c
1. Remember the first number.
2. Go to the next number. If there is none, stop.
3. If it is lower, remember it.
4. Go back to step 2.
```

The old steps gave 9, the highest number. With only step 3 repaired, they give 0, which is not in the list. With both repairs,
the trace is 4, 4, 2.
:::
:::

::: exercise 4 From an empty file
Write a program `ex4.c` that draws a frame out of the character `#`. The frame is 6 characters wide and 4 lines high, and it is empty
inside. After the frame, print how many `#` it has, in the form `10 signs`, but with the right number.

Draw it on squared paper and count before you write any code.

::: hint
There are only two different kinds of lines in the frame.
:::

::: hint
Top and bottom have 6 signs each. The two lines between them have only 2 each. If you got 20, you counted the corners twice.
:::

::: solution
```c file=ex4.c
#include <stdio.h>

int main(void)
{
    printf("######\n");
    printf("#    #\n");
    printf("#    #\n");
    printf("######\n");
    printf("16 signs\n");
    return 0;
}
```

```output for=ex4.c
######
#    #
#    #
######
16 signs
```
:::
:::

::: challenge 5 The round fence
A garden is round. The fence around it is 12 metres long in total, and there is a post every 2 metres. How many posts are there? Draw it first:
it is *not* the same as with a straight fence.

Write a program that prints the answer twice, in decimal and as a binary number with four digits, in this form. Replace the question
marks. The binary digits come from [the last chapter](01-06-binary-and-hex.md).

```
Round fence: ? posts
In binary: ????
```

::: hint
Go once around. What stands at the place where you started?
:::

::: hint
In a circle, the last post is the first post. So there are as many posts as gaps.
:::

::: solution
```c file=ex5.c
#include <stdio.h>

int main(void)
{
    printf("Round fence: 6 posts\n");
    printf("In binary: 0110\n");
    return 0;
}
```

```output for=ex5.c
Round fence: 6 posts
In binary: 0110
```
:::
:::

## Quiz [Core]

```quiz
Q: What should you have before you write the first line of code?
- [x] At least one example, with its correct result, and rough steps :: Yes. Without an example you cannot tell whether the program is right.
- [ ] A plan for every detail :: A complete plan is rarely possible, and it changes as soon as you begin.
- [ ] Nothing. The code shows you the way :: Sometimes it does. More often you end up with code that solves a different problem.
why: The example says *what* should happen, and the steps say *how*.

Q: You read a book from page 10 to page 20, both included. How many pages is that?
- [ ] 10 :: 20 - 10 counts the steps between the pages. Test it with pages 10 to 11: that is two pages.
- [ ] 12 :: Test it with the smallest case. From page 10 to page 10 is one page.
- [x] 11 :: Yes. It is the fence problem: one page more than there are gaps between them.
why: When you are unsure, try the smallest case. It shows whether you need the extra one.

Q: While you trace, step 3 gives a result that you know is wrong. What do you do?
- [ ] Write down the correct value and go on :: Then the table shows what you wanted, not what the steps do.
- [ ] Start to write the code, because the computer will do it right :: The computer follows the same steps, and it gets the same wrong result.
- [x] Write down what the step gives, and then find out why :: Yes. You have found a mistake in the steps, and that is the purpose of tracing.
why: Tracing works only if you do exactly what the steps say.

Q: Your new program of 40 lines prints nonsense. What would have made the search easier?
- [ ] Shorter texts between the quotes :: The length of the texts does not show which part is wrong.
- [x] Compiling and running after every few lines :: Yes. Then the mistake is in the few lines you added last.
- [ ] A faster computer :: The computer is not slow. The question is where to look.
why: Small pieces make small problems.
```

## Summary [Core]

::: summary
- Understand first: what is known, what should come out, and which rules apply? Ask about the edges.
- Work out examples by hand, beginning with the smallest.
- An algorithm is a list of small, clear steps that leads to a result.
- Trace the steps exactly, with a table of all values that change. Use unfriendly examples, too.
- Turn the steps into code one piece at a time, and run it after each piece.

| When this happens | Do this |
|---|---|
| you do not know how to begin | solve one tiny example by hand |
| a step is too big | split it into smaller ones |
| the result is wrong by one | draw the smallest case |
| the program does something strange | trace it on paper |
| you cannot see your mistake | explain the program aloud |
:::

You can now plan a program as well as compile one. The next chapter closes this part with a look back: where C comes from, who decides what it
means, and why it is still everywhere after more than fifty years.
