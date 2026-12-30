# Find your crash

Twelve sweets are to be shared. First among three children, then among two, then one, and then none. This program does it, and then it dies:

```c file=sweets.c broken exit=SIGFPE
#include <stdio.h>

int share(int sweets, int children)
{
    return sweets / children;
}

int main(void)
{
    int children = 3;

    while (children >= 0) {
        printf("%d children: %d each\n", children, share(12, children));
        children--;
    }
    return 0;
}
```

```output for=sweets.c exit=SIGFPE
3 children: 4 each
2 children: 6 each
1 children: 12 each
```

You can probably see the mistake. The program has 17 lines. But imagine that it had 17,000. Below the output, the shell adds only one short message: "Floating point exception". That is not even true, because there is no floating-point number in it. The real reason is a division by 0, but the message does not say that. It names no file, no line and no variable.

From this part on, your programs will crash more often. That has to do with the things that are coming now: arrays, strings and pointers. So before that, you get three tools that answer the question "where?" in a few seconds.

::: goals
- Compile with `-g`, so that messages show lines of your source code
- Let a sanitizer show you the place of a crash
- Look into a crashed program with the debugger GDB
- Follow one fixed recipe in place of guessing
:::

## What a crash is [Core]

A **crash** is not something that your program does. It is something that is done *to* it. The processor meets an instruction that it cannot carry out, or an access to memory that does not belong to the program. The processor reports this to the operating system, so to Linux. Linux then stops your program. For that, it sends the program a **signal**, a short message with a number.

You will meet mostly these three:

| The shell shows | Signal | Usual reason |
|---|---|---|
| `Segmentation fault` | SIGSEGV | access to memory that is not yours |
| `Floating point exception` | SIGFPE | a *whole* number divided by 0 |
| `Aborted` | SIGABRT | the program stopped itself, for example by `assert` |

You know that `return 0;` in `main` hands a number to the shell, the exit status. `echo $?` prints the last one. After a crash, it is 128 plus the number of the signal. SIGFPE has the number 8, so you see 136. (Here, `> result.txt` sends the normal output into a file, so that only the message of the shell is left. If you type the command yourself, the message is shorter: only `Floating point exception`.)

```console varying-output
$ gcc -std=c17 sweets.c -o sweets
$ ./sweets > result.txt
bash: line 3: 127592 Floating point exception   ./sweets > result.txt
$ echo $?
136
```

So a crash is good news, in a way. The mistake did not remain hidden. But where is it?

## Step 1: -g and the sanitizers [Core]

Machine code knows no lines and no names. The option `-g` tells GCC to put a table into the program: this instruction belongs to that line, and this place in memory to that variable. It does not change what the program does. It only makes the file larger. From now on, always compile with `-g` when you are looking for a mistake.

You already know [the sanitizer for undefined behaviour](02-08-when-c-makes-no-promise.md). There is a second one, which watches over the memory. It is called **AddressSanitizer**. You switch on both together.

Now the program reports the crash itself. (You simply type `./sweets`. Then the normal output comes first, and after it a long report. The additions behind `./sweets` are only for this book: they show nothing but the first six lines of the report.)

```console match="sweets\.c:5:\d+: runtime error: division by zero[\s\S]*#0 .*sweets\.c:5[\s\S]*#1 .*sweets\.c:13"
$ gcc -std=c17 -Wall -Wextra -Wpedantic -g -fsanitize=address,undefined sweets.c -o sweets
$ ./sweets 2>&1 >/dev/null | head -n 6
sweets.c:5:19: runtime error: division by zero
AddressSanitizer:DEADLYSIGNAL
=================================================================
==128898==ERROR: AddressSanitizer: FPE on unknown address 0x5b1ecdfed25e (pc 0x5b1ecdfed25e bp 0x7ffc62191a50 sp 0x7ffc62191a30 T0)
    #0 0x5b1ecdfed25e in share ~/05-01-find-your-crash/sweets.c:5
    #1 0x5b1ecdfed28d in main ~/05-01-find-your-crash/sweets.c:13
```

Here it is: file `sweets.c`, line 5, "division by zero". Two tools have noticed the same crash. The first line comes from the sanitizer for undefined behaviour, and it is the clearest one. Below it, AddressSanitizer begins its own report. It says only "FPE", and that is short for "floating point exception". (Here you see only the first lines of it. The long numbers with `0x` are addresses, and you can ignore them.) In such a report, look for three things only:

1. **What?** The line with `runtime error`, or, if there is none, the one with `ERROR`.
2. **Where?** The first line with `#0`, `#1`, ... that names *your* file.
3. **How did I get there?** The lines below it, which say who called whom.

A program with sanitizers is about twice as slow and needs much more memory. So this is a setting for searching and testing, and not for the finished program.

```quiz
Q: In a report, you see `#0 in printf`, `#1 in show_list names.c:12`, `#2 in main names.c:30`. Where do you look first?
- [ ] In `printf` :: That is a function of the library. It is nearly certain that it got something wrong from you.
- [ ] In line 30 of `names.c` :: That is only the caller. You go there if line 12 looks right.
- [x] In line 12 of `names.c` :: Yes. It is the first line that belongs to you.
why: Read from the top down, up to the first line in your own file.
```

## Step 2: look inside with GDB [Core]

The sanitizer says *where*. Often you want to know *why*: which value did `children` have? For that, there is the **debugger**, a program that runs yours and can stop it. The one that belongs to GCC is called **GDB**. (You installed it in [Part 1](01-02-set-up-your-computer.md). If the shell says that it does not know `gdb`, type `sudo apt install gdb`.) Compile once more for it, with `-g`, but without the sanitizers. Otherwise, the sanitizer would end the program before GDB can look at it.

```console setup="export DEBUGINFOD_URLS=" match="Arithmetic exception[\s\S]*share \(sweets=12, children=0\)[\s\S]*children = 0"
$ gcc -std=c17 -g sweets.c -o sweets
$ gdb -q -batch -ex run -ex backtrace -ex "frame 1" -ex "info locals" ./sweets
[Thread debugging using libthread_db enabled]
Using host libthread_db library "/usr/lib/x86_64-linux-gnu/libthread_db.so.1".
3 children: 4 each
2 children: 6 each
1 children: 12 each

Program received signal SIGFPE, Arithmetic exception.
0x000055555555515b in share (sweets=12, children=0) at sweets.c:5
5	    return sweets / children;
#0  0x000055555555515b in share (sweets=12, children=0) at sweets.c:5
#1  0x0000555555555184 in main () at sweets.c:13
#1  0x0000555555555184 in main () at sweets.c:13
13	        printf("%d children: %d each\n", children, share(12, children));
children = 0
```

Here, all commands were given in one line (each behind an `-ex`), so that you see the whole session at once. When you do it yourself, you start GDB with `gdb ./sweets`. Then it shows `(gdb)` and waits. You type one command after the other, each with the Enter key:

```
(gdb) run
(gdb) backtrace
(gdb) frame 1
(gdb) info locals
(gdb) quit
```

After each command, you see its answer, as above. (At the first `run`, GDB may ask whether it should use *debuginfod*, a service on the internet. Answer `n`. If an answer is longer than the window, GDB stops and waits: the Enter key shows more, and `q` skips the rest.)

Read what it says: the program got the signal SIGFPE, in `share`, with `sweets=12` and `children=0`. There you have the reason. The list from `backtrace` has two lines, `#0` and `#1`. Each of them stands for one call that is still open, and GDB calls it a *frame*. `frame 1` means: "show me the call number 1", so here `main`. It does not run anything. The second `#1` is the answer to it. (You can ignore the long `0x` numbers and the lines about "Thread debugging" and "libthread_db". They always appear.)

These are the commands that you need for a crash:

| Command | Short | What it does |
|---|---|---|
| `run` | `r` | starts the program |
| `backtrace` | `bt` | who called whom? The crash is at the top. |
| `frame 1` | `f 1` | go to number 1 in this list, and so to the caller |
| `print children` | `p children` | the value of a variable or of any expression |
| `info locals` | | all local variables of this function |
| `quit` | `q` | ends GDB |

The list from `backtrace` is the [stack of calls](04-03-scope-and-lifetime.md) that you know from Part 4. Now you see it for real.

### Stop before it happens

Sometimes the crash is only the end of a longer story. Then stop *earlier*, and go through the program line by line. The place where it should stop is called a **breakpoint**:

```console continue match="Breakpoint 1, main[\s\S]*= 3[\s\S]*= 2"
$ gdb -q -batch -ex "break 13" -ex run -ex "print children" -ex continue -ex "print children" ./sweets
Breakpoint 1 at 0x1175: file sweets.c, line 13.
[Thread debugging using libthread_db enabled]
Using host libthread_db library "/usr/lib/x86_64-linux-gnu/libthread_db.so.1".

Breakpoint 1, main () at sweets.c:13
13	        printf("%d children: %d each\n", children, share(12, children));
$1 = 3
3 children: 4 each

Breakpoint 1, main () at sweets.c:13
13	        printf("%d children: %d each\n", children, share(12, children));
$2 = 2
```

| Command | Short | What it does |
|---|---|---|
| `break 13` | `b 13` | stop each time before line 13 |
| `break share` | `b share` | stop at the start of a function |
| `next` | `n` | carry out one line. If it calls a function, the whole function runs, and you stop after it |
| `step` | `s` | one line, but go *into* a function that is called |
| `continue` | `c` | go on to the next breakpoint |

At a breakpoint, the line that is shown has *not* been carried out yet. `$1`, `$2` and so on are only numbers that GDB gives to the values it has printed.

In VS Code, you can do the same with the mouse. A click to the left of a line number sets a breakpoint, and the key F5 starts the program. VS Code then uses GDB for you.

::: mental-model The film and the pause button
A program is like a film that is over in a thousandth of a second. A crash is the moment in which the film breaks off. `printf` gives you single photos that you had to order before. A debugger is the pause button: you stop the film, look at every corner of the picture, and go on in small steps.

**Where this breaks down:** a debugger cannot simply go *back*. If you have gone too far, you have to start again. And a film does not change because you pause it. But a program that measures time, or that controls a motor, may behave differently if you stop it.
:::

## The recipe [Core]

When a program crashes, do not stare at the source code and do not change anything yet. Always do the same:

1. **Make it happen again.** Which input was it? Without that, you cannot check later whether it is really gone.
2. **Compile with everything:** `-Wall -Wextra -g -fsanitize=address,undefined`. Read the warnings. Often you are done here.
3. **Run it, and read the first report.** What, where, and how did it get there?
4. **Look at the values.** For this, compile again with `-g`, but without the sanitizers. In GDB: `run`, `backtrace`, `frame`, `print`. Which value is not what you expected?
5. **Go back.** The place of the crash is not always the place of the mistake. Where does the wrong value come from?
6. **Repair one thing**, and test with the input from step 1. Then write a test with `assert` for this input, so that the mistake cannot come back unnoticed.

```flow alt="Make the crash happen again. Compile with all checks. Read the first report: which line, and what? Look at the values with GDB: which one is wrong? Was the value already wrong when the function got it? Yes: go to the caller, and ask the same question there. No: here is the mistake. Repair it, and test with the same input."
Make the crash happen again -> Compile with `-g` and the sanitizers -> Read the first report: which line, and what -> Look at the values with GDB: which one is wrong -> Was the value already wrong when the function got it? -yes-> Go to the caller, and look there -> Was the value already wrong when the function got it?
Was the value already wrong when the function got it? -no-> Here is the mistake: repair it, and test with the same input [good]
```

Step 5 is the one that is most often left out. In our example, the crash is in `share`, line 5. But `share` only does what it was asked. The mistake is in `main`: the loop goes to 0, and it must end at 1. So the repair is `while (children > 0)`.

::: in-firmware When nobody sees the crash
On a chip, there is no shell that prints "Segmentation fault". The processor jumps to a special function, and normally that is an endless loop. The device simply stands still. But GDB can work with it as well: a small adapter connects the PC with the chip, and then you use the same commands, `break`, `print`, `backtrace`, on a program that runs in a coffee machine. In [Part 16](16-08-startup-code.md), you will do that with a simulated chip.
:::

## Mistakes everyone makes [Core]

::: mistake Trusting printf in a crash
```c file=lost.c broken exit=SIGFPE
#include <stdio.h>

int main(void)
{
    int parts = 0;

    printf("start\n");
    printf("before the division");
    printf("%d\n", 10 / parts);
    return 0;
}
```

```output for=lost.c exit=SIGFPE
start
```

**What you see:** "before the division" is missing, so you think that the crash happened earlier.

**Why:** the output of `printf` is first collected in memory, and on the screen, it is shown only at the end of a line. The crash destroys what was still waiting. If the output goes into a file or through `|`, even whole lines are lost.

**Fixed:** `fprintf(stderr, "before the division\n");`. This writes to a second output for error messages, `stderr`, which is not collected. (A `\n` at the end of a normal `printf` helps as well, but only on the screen.)

**How to avoid it:** do not search for a crash with `printf`. The reports of the sanitizer and the answers of GDB are never lost in this way.
:::

::: mistake Repairing the place of the crash
You find the division by 0, and you write `if (children == 0) { return 0; }` into `share`.

**What you see:** no crash any more. The program now prints `0 children: 0 each`.

**Why:** you have only removed the message. The mistake in the loop is still there, and now nobody reports it.

**How to avoid it:** before each repair, finish this sentence: "The value is wrong *because* ...". If you cannot, you have not found it yet.
:::

Some shorter ones:

- **Forgetting `-g`.** Then GDB says "No symbol table", and shows no lines.
- **Reading the last report first.** As with [compiler messages](01-05-reading-error-messages.md), the first one counts.
- **Debugging the old program.** Compile again after each change, or GDB shows new lines for old machine code.
- **"No report, so there is no mistake."** The tools see only what really happens in *this* run. Another input can still crash.

::: wondering
**Do I need both, sanitizer and GDB?** Begin with the sanitizer. In most cases, it is enough, and it also finds mistakes that do not crash yet. GDB is for the question "how did this value arise?"

**Why "Floating point exception" for whole numbers?** For historical reasons. The signal was named after the floating-point unit, and the name stayed when it was used for whole numbers too. The really strange thing is: `1.0 / 0.0` does not trigger it, as you know from [the chapter on strange values](04-14-strange-floating-point-values.md).

**Can I always leave the sanitizers on?** While you are learning: yes, do it, except when you use GDB. For programs that you pass on, switch them off.
:::

::: tip Explain it to a duck
Many programmers have a rubber duck on their desk. If they are stuck, they explain their program to the duck, line by line, aloud. In the middle of a sentence, they stop: "and here, `children` can never be 0, because... oh." It works, because explaining forces you to look at what is *really* there. A patient friend is also possible.
:::

::: bug-story The farthest debugging session
In May 1999, the spacecraft *Deep Space 1* was more than 100 million kilometres away from Earth. For a test, people on Earth gave the control to a new program, Remote Agent. It was the first program that was allowed to fly a spacecraft on its own. It consisted of several parts that ran at the same time, and each had its own task.

1. The program was supposed to switch off the engine at a certain time. It did not.
2. On Earth, the program had been run about 3000 times, and it had never made this mistake.
3. The team could not touch the spacecraft. But they could ask it by radio to send the values of its variables, and to say which part of the program was running. That is what you do with `print` and `backtrace`.
4. The answer showed that two parts of the program were waiting for each other. Each one wanted the other to go first, so both waited for ever, and nobody switched off the engine. This can happen only if two things happen in a certain, very rare order.

The mistake was now known, but there was not enough time to repair it during the test. So the team stopped the program and gave it a new, shorter task. Three days later, it flew the spacecraft alone for six more hours, and in the end the test reached all its goals.

Two things made that possible: they could *look into* the running program, and they did not guess.
:::

## Watching a variable [Deeper]

Sometimes you know that a variable gets a wrong value, but not where. GDB can stop as soon as it changes. That is a **watchpoint**. The variable must exist at this moment, so first stop in the function with a breakpoint, and then say `watch children`:

```console continue match="Old value = 3[\s\S]*New value = 2"
$ gdb -q -batch -ex "break 12" -ex run -ex "watch children" -ex continue ./sweets
Breakpoint 1 at 0x1173: file sweets.c, line 12.
[Thread debugging using libthread_db enabled]
Using host libthread_db library "/usr/lib/x86_64-linux-gnu/libthread_db.so.1".

Breakpoint 1, main () at sweets.c:12
12	    while (children >= 0) {
Hardware watchpoint 2: children
3 children: 4 each

Hardware watchpoint 2: children

Old value = 3
New value = 2
main () at sweets.c:12
12	    while (children >= 0) {
```

The new value was set by `children--` in line 14. GDB stops directly *after* the change, and shows the line that comes next. That is line 12, because the loop now tests its condition again.

A breakpoint can also have a condition. This one stops only when the interesting case comes, and not a thousand times before:

```console continue match="children=0\) at sweets\.c:5"
$ gdb -q -batch -ex "break share if children == 0" -ex run ./sweets
Breakpoint 1 at 0x1157: file sweets.c, line 5.
[Thread debugging using libthread_db enabled]
Using host libthread_db library "/usr/lib/x86_64-linux-gnu/libthread_db.so.1".
3 children: 4 each
2 children: 6 each
1 children: 12 each

Breakpoint 1, share (sweets=12, children=0) at sweets.c:5
5	    return sweets / children;
```

And if you want to see several values each time it stops, use `display children` in place of `print`.

Another helper is `valgrind`. It runs your program in a kind of simulated processor and watches every access. It needs no special compiling, but it is much slower. It finds one thing that the two sanitizers do not see: reading variables that never got a value. Compile with `-g`, but without the sanitizers, and type `valgrind ./sweets`.

## Core dumps [Expert]

A program can also be examined *after* its death. When it crashes, Linux can write its whole memory into a file, the *core dump*. With `gdb ./sweets core`, you then see the last moment, as if you had been there. On Ubuntu, these files are switched off by default or are taken over by another program. `ulimit -c unlimited` switches them on for the current shell, and the setting in `/proc/sys/kernel/core_pattern` says where they go. This is how crashes at the customer's site are examined.

With `-O2`, the compiler changes the order of lines, and it removes variables. GDB then jumps back and forth, and says `<optimized out>`. For debugging, use `-O0`, which is the default, or `-Og`, which optimises only as far as it does not disturb. If a crash appears only with `-O2`, it is nearly always undefined behaviour. So do not blame the compiler, but use the sanitizers.

The command `rr` records a run, and then GDB can really go *backwards* in it. It has to be installed separately, and it does not work on every computer. The commands for it have not been tried for this book.

## Exercises [Core]

Save your answers in `my-work/05-01/`, and check them from there with
`python3 ../../tools/try.py 05-01 1`.

::: exercise 1 Predict, then change
This program does not crash. In your head, go through the lines as GDB would do with `next`. What is printed?

```c file=ex1-start.c
#include <stdio.h>

int half(int n)
{
    return n / 2;
}

int main(void)
{
    int n = 20;

    while (n > 3) {
        n = half(n);
        printf("%d\n", n);
    }
    return 0;
}
```

```output for=ex1-start.c predict
10
5
2
```

Save it as `ex1.c`, compile it with `gcc -std=c17 -g ex1.c -o ex1`, and start `gdb ./ex1`. Try `break half`, `run`, `backtrace`, and then `continue` until the program ends. How often does it stop? After that, change it so that `half` is called exactly four times.

::: hint
Which condition would let the loop run one more time?
:::

::: hint
After three calls, `n` is 2. So the loop must go on with 2, but not with 1.
:::

::: solution
```c file=ex1.c
#include <stdio.h>

int half(int n)
{
    return n / 2;
}

int main(void)
{
    int n = 20;

    while (n > 1) {
        n = half(n);
        printf("%d\n", n);
    }
    return 0;
}
```

```output for=ex1.c
10
5
2
1
```
:::
:::

::: exercise 2 Complete the guard
`average` should not crash if there are no values. Do two things. In `average`, add an `assert`: to ask for the average of nothing is a mistake of the *caller*. And in `main`, avoid this mistake: for a count of 0, print `no values`, and do not call `average`. Then the `assert` never stops the finished program. Save it as `ex2.c`. It should print `30`, `45`, `90` and `no values`.

```c file=ex2-starter.c starter
#include <assert.h>
#include <stdio.h>

int average(int total, int count)
{
    return total / count;
}

int main(void)
{
    int total = 90;

    for (int count = 3; count >= 0; count--) {
        printf("%d\n", average(total, count));
    }
    return 0;
}
```

::: hint
What must be true about `count` when `average` begins? Write exactly this as an `assert`.
:::

::: hint
`main` knows what to do if there is nothing. So the `if` belongs there, before the call.
:::

::: solution
```c file=ex2.c
#include <assert.h>
#include <stdio.h>

int average(int total, int count)
{
    assert(count > 0);
    return total / count;
}

int main(void)
{
    int total = 90;

    for (int count = 3; count >= 0; count--) {
        if (count > 0) {
            printf("%d\n", average(total, count));
        } else {
            printf("no values\n");
        }
    }
    return 0;
}
```

```output for=ex2.c
30
45
90
no values
```
:::
:::

::: exercise 3 Repair with the recipe
This program should print the numbers from 1 to 5 and the remainder of 60 divided by each. It crashes. Do not look for the mistake by reading. Compile it with `-g -fsanitize=address,undefined`, and read the report. Then compile it with `-g` only, and find out with GDB how the wrong value got there. There is one mistake that makes it crash, and one that only confuses people: the names in the function say something different from what is handed in. Repair both. Save it as `ex3.c`.

```
60 % 1 = 0
60 % 2 = 0
60 % 3 = 0
60 % 4 = 0
60 % 5 = 0
```

```c file=ex3-starter.c starter
#include <stdio.h>

int remainder_of(int number, int divisor)
{
    return divisor % number;
}

int main(void)
{
    for (int i = 0; i < 5; i++) {
        printf("60 %% %d = %d\n", i, remainder_of(i, 60));
    }
    return 0;
}
```

::: hint
The report names a line. Which two values does the function have there? Compare them with the names of the parameters.
:::

::: hint
The crash comes from the range of the loop. For the names: the function should calculate `number % divisor`, and the call must then hand in the 60 *first*.
:::

::: solution
```c file=ex3.c
#include <stdio.h>

int remainder_of(int number, int divisor)
{
    return number % divisor;
}

int main(void)
{
    for (int i = 1; i <= 5; i++) {
        printf("60 %% %d = %d\n", i, remainder_of(60, i));
    }
    return 0;
}
```

```output for=ex3.c
60 % 1 = 0
60 % 2 = 0
60 % 3 = 0
60 % 4 = 0
60 % 5 = 0
```

In the starter, the names in the function were swapped, and so were the arguments in the call. The two mistakes cancelled each other out. If you repair only one of them, the results become wrong. That is why such things are dangerous.
:::
:::

::: exercise 4 From an empty file
Write a program `ex4.c` that nobody can crash. It reads two whole numbers, and prints the first one divided by the second. All cases that would crash are recognised before. Think of 0, and of [the smallest `int` divided by -1](04-07-how-integers-are-stored.md): the result would be one larger than the largest `int`, and on a PC, that also ends with SIGFPE.

```
Two numbers: 17 5
17 / 5 = 3, remainder 2
```

If the division is not possible, print `Not possible.` and return 1. The same goes for a wrong input. Put the check into a function `bool can_divide(int a, int b)`, and test it with `assert`.

::: hint
There are exactly two cases in which `a / b` is undefined for `int`s.
:::

::: hint
`b != 0 && !(a == INT_MIN && b == -1)`. The name `INT_MIN` comes from `limits.h`.
:::

::: solution
```c file=ex4.c input="17 5\n"
#include <assert.h>
#include <limits.h>
#include <stdbool.h>
#include <stdio.h>

bool can_divide(int a, int b)
{
    return b != 0 && !(a == INT_MIN && b == -1);
}

int main(void)
{
    int a = 0;
    int b = 0;

    assert(can_divide(17, 5));
    assert(can_divide(0, 5));
    assert(!can_divide(5, 0));
    assert(!can_divide(INT_MIN, -1));
    assert(can_divide(INT_MIN, 1));

    printf("Two numbers: ");
    if (scanf("%d %d", &a, &b) != 2 || !can_divide(a, b)) {
        printf("Not possible.\n");
        return 1;
    }
    printf("%d / %d = %d, remainder %d\n", a, b, a / b, a % b);
    return 0;
}
```

```output for=ex4.c
Two numbers: 17 5
17 / 5 = 3, remainder 2
```

```output for=ex4.c input="17 0\n" exit=1
Two numbers: 17 0
Not possible.
```

```output for=ex4.c input="-2147483648 -1\n" exit=1
Two numbers: -2147483648 -1
Not possible.
```
:::
:::

::: challenge 5 The detective
This program should work out how many days a supply of food lasts. Each person eats one portion a day, and each day, one person more comes to eat. A day counts only if there is enough for everyone. With 100 portions and 5 people on the first day, it lasts for 10 days, so it should print `10 days`. But it prints a different number, and it does not crash. So no tool will report anything to you.

Find the mistake with GDB *only*: compile with `-g`, set a breakpoint at the line `days++;`, and type `run`. Then type `display portions`, `display people` and `display days`. From now on, GDB shows these three values each time it stops. Go on with `continue`. Compare them with a table that you make on paper for the first three days. There are two mistakes. Save it as `ex5.c`.

```c file=ex5-starter.c starter
#include <stdio.h>

int days_until_empty(int portions, int people)
{
    int days = 0;

    while (portions >= 0) {
        portions -= people;
        people += days;
        days++;
    }
    return days;
}

int main(void)
{
    printf("%d days\n", days_until_empty(100, 5));
    return 0;
}
```

::: hint
Your table: on day 1, 5 people eat, and 95 portions are left. On day 2, 6 people, and 89 are left. On day 3, 7 people, and 82. What does GDB show?
:::

::: hint
The number of people grows in the wrong way. And think about the last day: is there enough for *everyone* on that day? The condition has to ask exactly this.
:::

::: solution
```c file=ex5.c
#include <assert.h>
#include <stdio.h>

int days_until_empty(int portions, int people)
{
    int days = 0;

    assert(people > 0);
    while (portions >= people) {
        portions -= people;
        people++;
        days++;
    }
    return days;
}

int main(void)
{
    assert(days_until_empty(4, 5) == 0);
    assert(days_until_empty(5, 5) == 1);
    assert(days_until_empty(11, 5) == 2);
    printf("%d days\n", days_until_empty(100, 5));
    return 0;
}
```

```output for=ex5.c
10 days
```
:::
:::

## Quiz [Core]

```quiz
Q: What does the option `-g` do?
- [ ] It makes the program faster :: That is what `-O2` is for.
- [ ] It looks for mistakes while the program is running :: That is the job of the sanitizers.
- [x] It stores which line and which name belongs to which piece of machine code :: Yes. The tools need that to show you your own source code.
why: Without `-g`, a debugger knows only addresses.

Q: A program ends with "Segmentation fault". What is the best first step?
- [x] Compile it with `-g -fsanitize=address,undefined` and run it with the same input :: Yes. In most cases, the report names the line.
- [ ] Write a `printf` after each line :: This takes longer, and the last output may be lost in the crash.
- [ ] Change the last thing that you wrote :: That is guessing. Sometimes it only hides the mistake.
why: First see, then think, and only then change.

Q: In GDB, `backtrace` shows `#0 share`, `#1 main`. What does that mean?
- [ ] `share` has called `main` :: The other way round. The newest call is at the top.
- [ ] Both functions have crashed :: There is one crash, at number 0.
- [x] The program was in `share`, and `main` had called it :: Yes.
why: Number 0 is the place where the program stopped.

Q: The crash is in line 5, because a parameter is 0. What do you do?
- [ ] Add `if (x == 0) return 0;` in line 5 :: That hides the mistake, if 0 should never have arrived there.
- [x] Find out why the caller hands in 0 :: Yes. With `frame 1`, you look at the caller.
- [ ] Make the parameter a `double` :: Then you get `inf` in place of a crash, and the mistake goes on travelling.
why: The place of the crash and the place of the mistake are often different.
```

## Summary [Core]

::: summary
- A crash means that the operating system has ended your program with a signal. The exit status is 128 plus its number.
- `-g` connects machine code with your lines. `-fsanitize=address,undefined` reports the place.
- In a report, look for: what, the first line in your own file, and who called whom.
- GDB stops a program and shows its values. `backtrace` shows the calls.
- Do not repair the place of the crash before you know where the wrong value comes from.

| To do this | Write this |
|---|---|
| compile for searching | `gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined x.c -o x` |
| start the debugger | `gdb ./x`, then `run` |
| who called whom? | `backtrace` |
| look at the caller | `frame 1`, then `info locals` |
| stop at line 13 | `break 13` |
| one line further | `next`, or `step` to go into a function |
:::

Now you are equipped. In the next chapter, you get something that you have needed for a long time: one variable that holds a hundred values. And with it, a new kind of mistake, which often does *not* crash.
