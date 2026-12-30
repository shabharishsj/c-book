# When C makes no promise

Is a number plus one larger than the number itself? Let us ask the computer, in two ways. This program uses the largest value that fits into an `int` on this computer:

```c file=more.c broken
#include <stdio.h>

int main(void)
{
    int people = 2147483647;
    int more = people + 1;

    printf("%d\n", more > people);
    printf("%d\n", people + 1 > people);
    return 0;
}
```

Both `printf` lines ask: is `people` plus 1 larger than `people`? The only difference is that for the first one, the sum was stored in the variable `more` before. Here are the answers, 1 for yes and 0 for no:

```output for=more.c
0
1
```

One "no" and one "yes", in the same run of the same program. GCC gave no warning, and neither answer is a mistake of GCC.

The mistake is in the program. It does something for which C makes no promise. You have met such places several times in this part. This chapter collects them, explains why they exist, and shows you how to stay out of trouble.

::: goals
- Explain what undefined behaviour is, and why "it works on my computer" proves nothing
- Tell it apart from two harmless relatives
- Name the cases that you have met so far
- Let GCC and its helpers search for them
:::

## What the standard promises [Core]

You know from [the story of C](01-08-the-story-of-c.md) that C is described in a document, the standard. For most of what you write, it says exactly what has to happen. `2 + 3` is 5, with every compiler, on every computer, every time.

But in some places, the standard says, in effect: *a correct program does not do this. If yours does it anyway, we say nothing about what happens.* This is **undefined behaviour**, often shortened to UB.

"Nothing" really means nothing. The program may:

- print the result that you expected
- print something else, or something different each time
- stop with a message
- go on and do something wrong much later, in a place that has nothing to do with the mistake

All of these are allowed. So is a program that works for three years and fails on the day when somebody installs a new version of the compiler.

::: mental-model The guarantee on a drill
You buy a drill, and it comes with a guarantee: if you use it as the manual says, it will work. If you use the drill as a hammer, the guarantee ends. The maker does not say that it *will* break. Perhaps it survives. Perhaps it breaks at once, and perhaps next week. You cannot complain, whatever happens.

The standard is the manual, and undefined behaviour is the use as a hammer.

**Where this breaks down:** you know when you are hammering with a drill. In C, you often do not notice, because the program looks perfectly normal.
:::

## The cases you have met [Core]

These are the places in this part where the guarantee ends:

| What you do | Chapter | What you should do |
|---|---|---|
| read a variable that has no value yet | [02-01](02-01-variables-and-int.md) | give it a value in the declaration |
| give `printf` a value that does not fit the letter | [02-03](02-03-printing-with-printf.md) | never ignore a format warning |
| give `printf` fewer values than gaps | [02-03](02-03-printing-with-printf.md) | count them |
| divide an `int` by 0 | [02-04](02-04-arithmetic.md) | make sure that it cannot be 0 |
| calculate a result that is too large for an `int` | here | think about the largest possible value |

The last one is new, and you saw it at the beginning. An `int` has a largest value, on your computer 2,147,483,647. If the result of a calculation is larger, there is an **overflow**, and for an `int`, that is undefined behaviour.

What happened in `more.c`? The two questions were answered in two different ways:

| | First question: `more > people` | Second question: `people + 1 > people` |
|---|---|---|
| Who answered? | the processor, while the program ran | GCC, while it compiled |
| How? | It really added 1. The correct result does not fit into the 32 bits of an `int`. The bits that came out stand for a large negative number. ([Part 4](04-07-how-integers-are-stored.md) explains why.) | GCC thought: "Overflow never happens in a correct program. So a number plus one is always larger. I do not have to calculate." |
| Answer | a negative number is not larger than `people`: 0 | 1 |

Why did GCC treat the two lines differently? In the second line, it sees at one glance "a number plus one, compared with the same number". In the first one, the sum was put into a variable, and without a special option, GCC does not look back at where `more` came from.

Both ways are allowed, because the program had left the guarantee. You cannot rely on seeing these two answers either. Another compiler, or the next version of GCC, may give others.

::: mistake "But I tested it"
```c file=tested.c broken
#include <stdio.h>

int main(void)
{
    int visitors;

    visitors = visitors + 1;
    printf("%d\n", visitors);
    return 0;
}
```

```output for=tested.c tool=compiler
tested.c: In function ‘main’:
tested.c:7:14: warning: ‘visitors’ is used uninitialized [-Wuninitialized]
    7 |     visitors = visitors + 1;
      |     ~~~~~~~~~^~~~~~~~~~~~~~
tested.c:5:9: note: ‘visitors’ was declared here
    5 |     int visitors;
      |         ^~~~~~~~
```

**What you see:** perhaps a 1. Then you say: "The warning is wrong, it works." Tomorrow, after a small change somewhere else in the program, it prints 32767.

**Why:** the variable has no first value. Whether you find a 0 there is an accident.

**Fixed:** `int visitors = 0;`

**How to avoid it:** a test shows what happened *once*. Undefined behaviour cannot be tested away. It has to be removed from the code.
:::

```quiz
Q: A program with undefined behaviour prints the right result, a hundred times in a row. What does that prove?
- [ ] That it is correct :: It has only been lucky a hundred times.
- [ ] That this kind of undefined behaviour is harmless :: There is no harmless kind.
- [x] Nothing :: Yes. The right result is one of the things that may happen. The next compiler or the next computer may do something else.
why: C does not promise the result. So nobody can rely on it, however often it appeared.
```

## Two harmless relatives [Core]

Not everything that the standard leaves open is dangerous. Beside "undefined", there are two more words, "implementation-defined" and "unspecified". You will meet all three again and again in this book.

**Implementation-defined** means: each compiler may choose, but it must choose *something sensible, always the same, and write it down*. One example is the largest `int`. It is 2,147,483,647 with GCC on a PC, and it may be only 32,767 on a small chip.

Another example is a `char` that gets the number 200. With GCC on an ordinary PC, a `char` goes from -128 to 127, and with GCC for many Arm chips, it goes from 0 to 255. The option `-funsigned-char` makes GCC on your PC behave as on such a chip:

```c file=big-char.c
#include <stdio.h>

int main(void)
{
    int big = 200;
    char c = big;

    printf("%d\n", c);
    return 0;
}
```

```output for=big-char.c
-56
```

Why -56? A `char` has eight bits, so there are 256 patterns, and the compiler decides which numbers they stand for. If the numbers go from 0 to 255, the pattern `11001000` means 200. If they go from -128 to 127, the upper half of the patterns is used for the negative numbers, and each of them means 256 less: 200 - 256 = -56. This is the same program with the other
choice:

```console
$ gcc -std=c17 -Wall -Wextra -Wpedantic -funsigned-char big-char.c -o big-char
$ ./big-char
200
```

Neither result is wrong. But a program that depends on one of them does not work everywhere.

**Unspecified** means: there are several correct ways, and the compiler may take any of them, without telling you. The usual example is an *order*. If you want to see it, you need a `printf` that uses other `printf`s as its values. (As you may remember, `printf` hands back the number of characters it has printed.)

```c file=order.c broken
#include <stdio.h>

int main(void)
{
    printf("%d %d\n", printf("first\n"), printf("second\n"));
    return 0;
}
```

```output for=order.c
second
first
6 7
```

The 6 and the 7 are the numbers that the two inner `printf`s hand back: "first" has five letters and a new line, and "second" has six and a new line. They are printed in the order in which they stand in the line.

But did you expect "first" to be printed before "second"? C does not say in which order the values after the commas are worked out. Here, GCC began with the last one. Another compiler may begin with the first. Both follow the rules. So never write code where that order matters.

Here are all three side by side:

| | Who decides? | Can you rely on it? | Example |
|---|---|---|---|
| **implementation-defined** | the compiler, and it is written in its documentation | yes, with this compiler on this kind of computer | the size of an `int` |
| **unspecified** | the compiler, and it does not tell you | only that it will be one of the allowed ways | which value after a comma is worked out first |
| **undefined** | nobody | on nothing at all | dividing an `int` by 0 |

```flow alt="Does the standard say exactly what happens? If yes, all is well. If no, does it say that the compiler must choose one of several ways? If yes, it is implementation-defined or unspecified. If no, it is undefined."
Does C say what happens? -yes-> You can rely on it [good]
Does C say what happens? -no-> Must the compiler choose a sensible way? -yes-> Implementation-defined or unspecified
Must the compiler choose a sensible way? -no-> Undefined: stay away [bad]
```

```quiz
Q: On your PC, an `int` has 4 bytes. On a small chip it may have 2. What is that?
- [ ] Undefined behaviour :: Then nobody could use `int` at all. Each compiler has chosen a size and documents it.
- [x] Implementation-defined :: Yes. You can look it up for each compiler.
- [ ] A mistake in one of the compilers :: The standard allows both.
why: The size is left to the implementation, which is the compiler with its library.
```

## Why does C do this? [Core]

Other languages check more. If you divide by zero or if a number gets too large, they stop with a clear message. Why not C?

There are two reasons, and both come from [the time when C was made](01-08-the-story-of-c.md).

**Speed.** Every check costs time. If C had to test for overflow at every addition, all programs would pay for it, also the correct ones. C trusts you to have done your work.

**Many different computers.** A division by zero stops the program on one processor and gives 0 on another. If the standard demanded one of these, the other processor would need extra code for every division. So the standard leaves it open.

There is a third effect, and it surprises even experienced people. Compilers *use* the freedom. They reason like a detective. Suppose that a program first calculates `100 / n`, and asks only afterwards whether `n == 0`. GCC may think: "A correct program never divides by zero. Here it has divided by `n`. So `n` is not 0. I need not ask, the answer is always no." This makes correct programs faster. And it makes broken programs behave in
very strange ways.

::: bug-story The check that disappeared
In 2009, a mistake was found in Linux, in a part that handles network connections. In plain words, the source code said:

1. Read something from a certain place in memory.
2. Is there really such a place? If not, stop here.
3. Go on, and work with the place.

(Every place in memory has a number. The number 0 is used as a sign for "there is no such place". So step 2 asks whether the number is 0.) Steps 1 and 2 are the wrong way round. If there is no such place, step 1 is already undefined behaviour. But the programmers thought that it was harmless, because the check was there.

Then GCC translated the code:

```flow alt="GCC reads step 1: the place is used. It reasons: in a correct program, the place exists. Then it comes to step 2: does the place exist? The answer must always be yes, so the check is not needed. The finished program contains only steps 1 and 3."
Step 1: the place is used -> GCC: "In a correct program, the place exists" -> Step 2: is there really such a place -> GCC: "The answer is always yes. I leave this check out." -> The finished program: only steps 1 and 3 [bad]
```

So the finished program never stopped at step 2. Somebody who was allowed to use the computer as an ordinary user could take advantage of this. They made sure that the number of the place was 0, and put data of their own at the place 0 in memory. That was possible at that time. Linux should have stopped at step 2. Instead, it went on and worked with the data of the
attacker. In the end, the attacker was the administrator of the computer.

In the source code, everybody could see the check. In the finished program, it did not exist. The programmers then put the steps into the right order, and Linux is now compiled with an option that tells GCC to keep such checks.
:::

::: in-firmware No safety net
On your PC, Linux stops a process that misbehaves, and the damage ends there. On a small chip, there is often nobody to stop it. After an overflow, the motor may turn in the wrong direction. That is why rules for cars and medical devices forbid undefined behaviour, and why their makers use several tools to search for it.

A program also often moves from one chip to another. Everything that is implementation-defined can change with it.
:::

## How to stay out of trouble [Core]

You do not have to know every rule by heart. There are more than two hundred kinds of undefined behaviour, and hardly anybody knows them all. These habits protect you from most of them:

1. **Compile with all warnings, and fix every one.** GCC finds the first three cases in the table by itself, and also a division by a 0 that stands in the code.
2. **Give every variable a value when you declare it.**
3. **Before each division, ask whether it can be 0. Before each large multiplication, ask how large it can get.**
4. **Let the program check itself.** Add `-fsanitize=undefined` while you are writing and testing.

You saw the last one in [the chapter on arithmetic](02-04-arithmetic.md). It puts small checks into the finished program. They cost time, but while you are testing, that does not matter. For the program from the beginning, it reports:

```output for=more.c tool=sanitizer match="signed integer overflow" lines=1-1
more.c:6:9: runtime error: signed integer overflow: 2147483647 + 1 cannot be represented in type 'int'
```

It names the file, the line, the column and the reason. "Signed integer" is the general name for whole number types that can be negative, such as `int`. "Cannot be represented" means that the result does not fit.

It reports only line 6. The sum in line 9 is never really calculated, because GCC already knew the answer. To see this report yourself, compile with `gcc -std=c17 -Wall -Wextra -Wpedantic -fsanitize=undefined more.c -o more`, and run `./more`.

This helper is called the *undefined behaviour sanitizer*. It has a relative, `-fsanitize=address`, that watches over the memory. You will need that one from Part 5 on. The script `try.py` has been using both for your exercises all the time.

But remember: the sanitizer sees only what really happens while the program runs. If your test never divides by zero, it says nothing. **No report does not mean that the program is correct.**

::: tip Three questions for a strange program
GCC reasoned about `more.c` even without a special option. It does so much more with `-O2`, which asks for a faster program (that is a capital letter O, not a zero): `gcc -std=c17 -Wall -Wextra -Wpedantic -O2 more.c -o more`. This is called *optimising*. So if a program behaves strangely, ask: does it behave differently with `-O2`? Does it change when I add a `printf` that has nothing to do with the problem? Does it work on one computer and not on another? If one answer is yes, look for undefined behaviour first.
:::

## Mistakes everyone makes [Core]

::: mistake A multiplication that is too large
```c file=too-large.c broken
#include <stdio.h>

int main(void)
{
    int days = 30;
    int seconds = days * 24 * 60 * 60;
    int milliseconds = seconds * 1000;

    printf("%d\n", milliseconds);
    return 0;
}
```

```output for=too-large.c tool=sanitizer match="signed integer overflow" lines=1-1
too-large.c:7:9: runtime error: signed integer overflow: 2592000 * 1000 cannot be represented in type 'int'
```

**What you see:** without the sanitizer, usually a negative number, and no warning. If you change the 30 days to 20, the result is right.

**Why:** 30 days have 2,592,000,000 milliseconds. That is more than an `int` can hold.

**Fixed:** stay with the seconds. 2,592,000 fits easily. If you really need milliseconds, calculate with a `double`: `double milliseconds = seconds * 1000.0;`, and print it with `%.0f`. The literal needs its point, because otherwise two `int`s are multiplied first. In [Part 4](04-06-integer-types-and-limits.md), you will get larger whole number types.

**How to avoid it:** estimate. If a result can reach two billion, an `int` is the wrong type.
:::

::: mistake Looking for a rule in the output
**What you see:** somebody writes a small program to find out "what C does" with an uninitialised variable or with a strange statement such as `a = a++;`, for which the standard makes no promise either. They run it, note the result, and use it as a rule.

**Why it is wrong:** the program shows what *this* compiler did *today*. For undefined behaviour, there is no rule to find.

**Fixed:** look it up, in a good book or in the standard. An experiment can show you what is possible, but never what is promised.

**How to avoid it:** say "on my computer, I saw", not "C does".
:::

Some shorter ones:

- **Calling everything "undefined" that surprises you.** `7 / 2` is 3 by a clear rule, everywhere. Surprising is not the same as undefined.
- **Turning off a warning, because the program works.** The warning is often the only sign you will ever get.
- **Believing that a crash is the worst case.** It is the best one, because you notice it. A wrong result that nobody notices is worse.

::: wondering
**Can undefined behaviour damage my computer?** Hardly. On a PC, the operating system keeps each process in its own space. But in programs that are connected to the internet, it is one of the most frequent ways for attackers to get in.

**Why does GCC not report it as an error?** Often it cannot know. Whether `n` is 0 is decided only when the program runs. Where GCC can see it, it usually warns you.

**Do other languages have this, too?** C++ has it in the same way. Languages such as Python or Java avoid it, and pay with speed. Rust checks a great deal already while compiling.
:::

## The words of the standard [Deeper]

There is a common misunderstanding: that undefined behaviour affects only the one line in which it happens. The standard goes further. If a program does something undefined during a run, it makes no promise about *that whole run*. A compiler may carry out statements in another order, if a correct program does not notice it. So something that stands *below* the first undefined line may happen early, and something that stands *above* it may be missing. So do not use the last line on
the screen as proof that everything up to there was right.

Some rules of the standard are called *constraints*. An example: you must declare a variable before you use it. If you break a constraint, the compiler has to give you a message. For undefined behaviour, it does not have to say anything.

At the end of the standard, in the part called Annex J, there are lists of everything that is undefined, unspecified or implementation-defined. It is a useful place to look something up, but it is not easy to read.

## Overflow is not always undefined [Expert]

What you learned here about overflow holds for signed types such as `int`. For *unsigned* types, which have no negative numbers, the standard promises something exact: the result goes round like a clock. After the largest value comes 0. You will meet these types in [Part 4](04-06-integer-types-and-limits.md).

And the conversion of 200 into a `char` in `big-char.c` is not an overflow in this sense. No calculation went wrong. A value was put into a type that is too small. For signed types, the result of such a conversion is implementation-defined, and C23 has not changed that. GCC documents what it does: it keeps the bits on the right that have room in the new type.

GCC has an option, `-fwrapv`, that gives overflow of `int` a fixed meaning. Some large projects, including the Linux kernel, use options of this kind. Then the program is no longer written in standard C, but in "C with this option", and it must never be compiled without it.

## Exercises [Core]

Save your answers in `my-work/02-08/`, and check them from there with
`python3 ../../tools/try.py 02-08 1`.

::: exercise 1 Surprising or undefined?
This program has no undefined behaviour at all. Every line follows a clear rule from this part. Predict the output, then save the program as `ex1.c` and run it. (`-n` is the negative of `n`, and it is worked out before the division. `'A'` is 65.)

```c file=ex1-start.c
#include <stdio.h>

int main(void)
{
    int n = 7;

    printf("%d\n", n / 2);
    printf("%d\n", -n / 2);
    printf("%d\n", 'A' + 1);
    printf("%.1f\n", n / 2 * 2.0);
    printf("%d\n", 0 / n);
    return 0;
}
```

```output for=ex1-start.c predict
3
-3
66
6.0
0
```

One change to the value of `n` would make one of the lines undefined. Which value, and which line? Do not try it. Instead, change `n` to -7 and predict again.

::: hint
In which line does `n` stand to the right of a `/`?
:::

::: hint
For -7: a division of whole numbers throws away the part after the point, so -3.5 becomes -3.
:::

::: solution
```c file=ex1.c
#include <stdio.h>

int main(void)
{
    int n = -7;

    printf("%d\n", n / 2);
    printf("%d\n", -n / 2);
    printf("%d\n", 'A' + 1);
    printf("%.1f\n", n / 2 * 2.0);
    printf("%d\n", 0 / n);
    return 0;
}
```

```output for=ex1.c
-3
3
66
-6.0
0
```

With `n` equal to 0, the last line would divide by zero. `0 / n` is fine as long as `n` is something else.
:::
:::

::: exercise 2 Complete the sum
This program should add 10, 20 and 30, and print `sum: 60`. Two things are missing. One is the 30. The other one is something that every variable needs, and without it, the program is undefined. Save it as `ex2.c`, compile it with all warnings, and complete it.

```c file=ex2-starter.c starter
#include <stdio.h>

int main(void)
{
    int sum;

    sum += 10;
    sum += 20;

    printf("sum: %d\n", sum);
    return 0;
}
```

::: hint
What does `sum += 10` need to know before it can add anything?
:::

::: hint
`sum += 10` means `sum = sum + 10`. The `sum` on the right must have a value.
:::

::: solution
```c file=ex2.c
#include <stdio.h>

int main(void)
{
    int sum = 0;

    sum += 10;
    sum += 20;
    sum += 30;

    printf("sum: %d\n", sum);
    return 0;
}
```

```output for=ex2.c
sum: 60
```
:::
:::

::: exercise 3 Three times undefined
This program leaves the guarantee in three places. Repair them, so that it prints the lines below. Save it as `ex3.c`.

```
price: 4.50
hours in 1000 years: 8766000
average: no data
```

There are no measurements, so there is no average. So replace the last calculation by a `printf` that only prints the text, and delete the variables that you no longer need. A year has 365.25 days on average, so 8766 hours.

```c file=ex3-starter.c starter
#include <stdio.h>

int main(void)
{
    int hours_per_year;
    int years = 1000;
    int total = 0;
    int count = 0;

    printf("price: %d\n", 4.5);
    printf("hours in 1000 years: %d\n", years * hours_per_year);
    printf("average: %d\n", total / count);
    return 0;
}
```

::: hint
GCC warns about two of them. What is the third one?
:::

::: hint
What is the value of `count`, and where does it stand in the last calculation?
:::

::: solution
```c file=ex3.c
#include <stdio.h>

int main(void)
{
    int hours_per_year = 8766;
    int years = 1000;

    printf("price: %.2f\n", 4.5);
    printf("hours in 1000 years: %d\n", years * hours_per_year);
    printf("average: no data\n");
    return 0;
}
```

```output for=ex3.c
price: 4.50
hours in 1000 years: 8766000
average: no data
```

The three places: `%d` for a `double`, a variable without a value, and a division by zero. If you removed the calculation but kept `total` and `count`, GCC tells you that they are not used.
:::
:::

::: exercise 4 From an empty file
A device counts the milliseconds since it was switched on, in an `int`. The largest `int` is 2147483647, and a day has 86,400,000 milliseconds. Write a program `ex4.c` that works out how many full days the device can run before the number becomes too large, and how many milliseconds are left after those days. Print:

```
full days: 24
left over: 73883647 ms
```

Your program must not contain an overflow itself. Test it with `-fsanitize=undefined`.

::: hint
You do not need to multiply at all. Which operator tells you how often one number fits into another?
:::

::: hint
Store 2147483647 and 86400000 in two variables. Then use `/` and `%`.
:::

::: solution
```c file=ex4.c
#include <stdio.h>

int main(void)
{
    int largest = 2147483647;
    int ms_per_day = 86400000;

    printf("full days: %d\n", largest / ms_per_day);
    printf("left over: %d ms\n", largest % ms_per_day);
    return 0;
}
```

```output for=ex4.c
full days: 24
left over: 73883647 ms
```

This is a real problem. A device that counts milliseconds in an `int` gets into trouble after almost 25 days, long after all the tests are over.
:::
:::

::: challenge 5 The middle of two large numbers
What is the middle between 2,000,000,000 and 2,100,000,000? The obvious way is `(low + high) / 2`. Why is that undefined behaviour here? Find another way that never leaves the range of an `int`, and print:

```
middle: 2050000000
```

Use two `int` variables, `low` and `high`, and no `double`. [Trace your calculation](01-07-how-to-think-through-a-problem.md) on paper, and note the value of every step.

::: hint
How large is `low + high`, and how large can an `int` be?
:::

::: hint
Begin at `low` and go half of the way to `high`. How long is the whole way?
:::

::: solution
```c file=ex5.c
#include <stdio.h>

int main(void)
{
    int low = 2000000000;
    int high = 2100000000;

    int middle = low + (high - low) / 2;

    printf("middle: %d\n", middle);
    return 0;
}
```

```output for=ex5.c
middle: 2050000000
```

The steps are 100,000,000, then 50,000,000, then 2,050,000,000. None of them is too large. The obvious way needs 4,100,000,000 in between. This mistake was hidden for years in well-known library programs that search in sorted lists.
:::
:::

## Quiz [Core]

```quiz
Q: What does "undefined behaviour" mean?
- [ ] The program crashes :: It may. It may also seem to work. A crash is only one possibility.
- [ ] The compiler chooses, and writes it in its documentation :: That is "implementation-defined".
- [x] The standard promises nothing at all about what happens :: Yes. Every result is allowed, including the one you hoped for.
why: The word is about the missing promise, not about a certain result.

Q: Your program works. With `-O2`, it prints nonsense. What is the most likely reason?
- [ ] GCC has a bug :: That happens, but very rarely. Look at your own code first.
- [ ] `-O2` is meant only for experts :: It is used for most finished programs.
- [x] The program has undefined behaviour :: Yes. Different options may lead to different results only if the program left the guarantee, or depended on something unspecified.
why: For a correct program, `-O2` changes the speed, not the result.

Q: Which of these is *not* undefined behaviour?
- [x] `int x = 5 / 10;` :: Right. By a clear rule, the result is 0.
- [ ] `int x; printf("%d\n", x);` :: The variable has no value.
- [ ] `int x = 2147483647 + 1;`, with an `int` of 32 bits :: That is an overflow.
why: A result that surprises you can still be exactly defined.

Q: The sanitizer reports nothing. What do you know?
- [ ] The program has no undefined behaviour :: It may appear with other values, or it may be of a kind that this tool does not see.
- [x] In this run, it did not see any of the problems it can recognise :: Yes, no more than that.
- [ ] The program is correct :: Even a program without undefined behaviour can print the wrong result.
why: A tool can prove that there *is* a mistake. It cannot prove that there is none.
```

## Summary [Core]

::: summary
- Undefined behaviour means that C promises nothing. "It works" proves nothing.
- Implementation-defined: the compiler chooses and tells you. Unspecified: it chooses and does not tell you.
- An `int` that gets too large is an overflow, and that is undefined.
- C does this for speed, and because computers differ. Compilers use it when they optimise.
- Use all warnings, give every variable a value, and test with the sanitizer.

| Word | In short |
|---|---|
| undefined | no guarantee at all |
| unspecified | one of several ways, you do not know which |
| implementation-defined | look it up for your compiler |
| overflow | the result does not fit into the type |
| `-O2` | make the program faster |
| `-fsanitize=undefined` | let the program report undefined behaviour while it runs |
:::

This was the last chapter with new material in Part 2. You can now store, calculate, compare and print, and you know where the edges are. Next comes the wrap-up, with a project of your own.
