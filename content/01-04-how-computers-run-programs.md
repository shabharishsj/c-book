# How computers run programs

You can read `hello.c` with `cat`. Try the same with the finished program, `cat hello`, and your
terminal fills with strange signs, broken words and perhaps a beep. It looks like damage. Yet you
type `./hello`, and the computer reads that same file without any trouble.

What is in the file, and who can read it? By the end of this chapter you will know what happens
between pressing Enter and seeing `Hello!`.

::: goals
- Name the three parts of a computer that every program needs
- Describe the way from `hello.c` to a running program
- Say what a process is, and how it differs from a program
- Explain how one processor can run many programs
- Know when a program ends, and what happens to code that comes too late
:::

## Three parts of a computer [Core]

A computer has many parts. To understand how a program runs, you need three of them.

| Part | What it does | What happens when the power goes off |
|---|---|---|
| **processor** | carries out instructions, one small step after another | it stops |
| **memory** | holds what is being used right now | everything in it is lost |
| storage | keeps files for later; often called the disk | the files stay |

The **processor** does the work. Each of its steps is tiny: add two numbers, copy a number from one
place to another, compare two numbers. It is useful because it is fast. The processor of an ordinary PC
does billions of such steps in one second. (Today, one processor usually contains several smaller ones. That comes later
in this chapter. Until then, think of one that does one step after the other.)

**Memory**, also called RAM (for "random access memory"), is fast, but it forgets everything when the power goes off. Storage is much
slower, but it remembers. That is why you *save* a file: until then, your latest changes are only in
memory.

::: mental-model A kitchen
You already know a program as a recipe. Now add the kitchen around it. Storage is the shelf with the
cookbooks. Memory is the worktop, where you put the recipe and everything you need while you cook.
The processor is the cook, who does one step at a time. When you have finished, the worktop is
cleared, but the cookbook is still on the shelf.

**Where this breaks down:** a cook understands the dish. The processor understands nothing. It never
sees "print a greeting", only thousands of tiny steps.
:::

```quiz
Q: You type for ten minutes in an editor that does not save by itself. Then the power fails. Where was your new text?
- [x] In memory :: Yes, and memory loses everything without power. Saving copies the text to storage.
- [ ] In storage :: Then it would still be there. Text reaches storage only when you, or the editor, save it.
- [ ] In the processor :: The processor works on tiny pieces for a moment. It does not keep your text.
why: Memory is for now, storage is for later. Saving copies from one to the other.
```

## From source code to a running program [Core]

The strange signs in the file `hello` are not damage. The file holds **machine code**: the processor's
own instructions, stored as numbers. `cat` tries to show those numbers as letters, and that gives
nonsense. The processor could not read `hello.c`, and you cannot read `hello`. Each file has its reader,
and the compiler translates from one to the other.

Here is the whole way, from the text you write to the text you see:

```flow alt="hello.c lies in storage. gcc translates it into the file hello, which lies in storage, too. Linux copies hello into memory, the processor carries out its instructions, and Hello! appears on the screen."
`hello.c` in storage: text for people -> `gcc` translates it -> `hello` in storage: machine code -> Linux copies it into memory -> The processor carries it out -> `Hello!` on the screen
```

The way from the first box to the third one is called **building** the program. You do it when the source code has
changed. The last three boxes happen every time you type `./hello`.

You can see that the two files are different. The command `wc -c` counts the characters, or more exactly
the *bytes*, in a file. A byte is the unit for the size of files and memory, and each ordinary letter in
your source code takes one. [A later chapter](01-06-binary-and-hex.md) explains bytes properly.

```c file=hello.c
#include <stdio.h>

int main(void)
{
    printf("Hello!\n");
    return 0;
}
```

```output for=hello.c
Hello!
```

```console varying-output
$ gcc -std=c17 -Wall -Wextra -Wpedantic hello.c -o hello
$ wc -c hello.c
77 hello.c
$ wc -c hello
15952 hello
```

The program file is many times larger than the source code. Your numbers may differ. Besides your few
instructions, it holds information for Linux, such as where in memory things belong, and the code that
runs before and after `main`.

GCC does more than one job here. It takes several steps, one after the other, and you only see the
result. [Part 9](09-03-how-the-build-works.md) opens the box and looks at each step.

Two things follow from this picture:

- **A finished program does not need its source code.** You could delete `hello.c`, and `./hello` would
  still run. (Do not do it. You could never change the program again.)
- **A finished program does not need the compiler.** Most people who use programs written in C have no
  compiler at all.

::: tip Look after the source code
The `.c` file is the one that matters. You can make the program again at any time, but nobody can turn it
back into the code you wrote. If you make a backup, copy the `.c` files.
:::

A program file fits only one kind of processor and one operating system. The `hello` that you made on
Ubuntu runs only in Ubuntu or another Linux. If you double-click it in Windows, it does not start, and it does not run on a
phone either. The *source code* can travel: you compile it
again for each kind of computer.

## A program that runs is a process [Core]

When you type `./hello` and press Enter, the shell asks Linux to start the program. Linux then does
this:

1. It sets aside some memory for the program and loads the file `hello` into it.
2. It lets the processor begin. A little code that GCC added runs first, and that code starts `main`.
3. Your statements run, from top to bottom.
4. `main` returns its number. Linux takes back the memory, and gives the exit status to the shell.

```flow alt="You type ./hello. The process begins: Linux gives it memory and loads the file. main starts, the statements run, main returns 0. The process ends: Linux takes the memory back. The shell gets the exit status 0."
You type `./hello` -> Process begins: gets memory, file is loaded -> `main` starts -> Statements run -> `main` returns 0 -> Process ends: memory is taken back -> The shell gets the 0
```

From step 1 to step 4, you have a **process**: a program that is running, together with its memory. The
program is the file. The process is what happens when it runs. In the kitchen, the program is the
recipe, and the process is the cooking.

One recipe can be cooked in two kitchens at once. In the same way, one program can run as two processes at
the same time, for example in two terminals. Each has its own memory, and neither one disturbs the
other.

The command `ps` lists the processes that belong to your terminal:

```console varying-output setup="ps() { SHELL=/bin/bash script -qec 'command ps; true' /dev/null; }"
$ ps
    PID TTY          TIME CMD
  51846 pts/6    00:00:00 bash
  51848 pts/6    00:00:00 ps
```

Look at the last column. One process is `bash`, your shell. The shell is a program too, and it has
been running all the time. The other one is `ps` itself, which was running while it made the list. The first
column, `PID`, is the number that Linux gives to each process. You will see other numbers. You can ignore the two
columns in the middle.

### Every run starts from the beginning

A process does not remember anything from an earlier run. Look at this program:

```c file=steps.c
#include <stdio.h>

int main(void)
{
    printf("Start\n");
    printf("Work\n");
    printf("End\n");
    return 0;
}
```

```output for=steps.c
Start
Work
End
```

Save it as `steps.c`, and compile it with `-o steps`. Then run it twice in one line, and you get two processes, one
after the other:

```console setup="gcc steps.c -o steps"
$ ./steps && ./steps
Start
Work
End
Start
Work
End
```

The second run begins at `main` again, with fresh memory. If a program should remember something for
next time, it has to save it in a file. You will do that in [Part 9](09-16-reading-and-writing-files.md).

### When does a process end?

It ends when `main` returns. That sounds harmless, but look at the next program. How many lines does it
print?

```c file=after.c broken
#include <stdio.h>

int main(void)
{
    printf("Lights on.\n");
    return 0;
    printf("Lights off.\n");
}
```

```output for=after.c predict
Lights on.
```

Only one. `return` ends `main` at once, wherever it stands. Then the process is over, and nobody is left to
run the last line. GCC gave no warning here, not even with all three warning options.

```quiz
Q: What is the difference between a program and a process?
- [x] A program is a file, and a process is that program while it runs :: Yes. One program can have no process, one, or many.
- [ ] There is none :: The words are often mixed up in daily speech. But a program can lie on the disk for years without running.
- [ ] A program is source code, and a process is machine code :: Both the file `hello` and the running process contain machine code.
why: The recipe can stay on the shelf. The process exists only from the start to the end of the cooking.
```

## Many processes, few processors [Core]

Your computer runs hundreds of processes: the browser, the editor, the clock in the corner. A PC
processor contains several smaller processors, called **cores**. Often there are between 4 and 16 of them,
so there is not one for each process. How can everything run at once?

It does not, quite. The operating system lets a process use a core for a very short time, often a few
thousandths of a second. Then it stops that process, remembers exactly where it was, and lets another
one continue. This picture shows one core and three processes. "On" means that the process has the core. In
the gaps, it has to wait. The times are made up:

```timeline alt="One core switches between three processes: the browser runs, then hello, then the browser, then the clock, then the browser again"
unit: thousandths of a second
browser | 0-4 on, 6-9 on, 10-14 on
hello | 4-6 on
clock | 9-10 on
```

At any moment only one of the three has the core. The turns are so short that you do not see them, and it
looks as if everything happens together. Most processes need very little time anyway. They mostly wait: for
a key, for the mouse, for a message.

A process also cannot normally look into the memory of another one. Linux and the processor prevent it
together. So a mistake in your program does not damage the others. If your process tries to use memory that
is not its own, Linux ends it at once, and the shell prints a short message such as
`Segmentation fault`. You will meet that message, and its causes, in later parts.

On your PC, then, the operating system does two jobs: it shares out the time, and it stops a process that does something
forbidden. The small computer in a washing machine often has no operating system. There is only one program, it starts when the power
comes on, and nobody stops it when it makes a mistake. That is one reason why firmware needs so much
care.

::: bug-story An alarm on the way to the Moon
On 20 July 1969, two astronauts of Apollo 11 were flying down to the Moon. A computer helped them to steer.
It had one core, and a list of jobs that had to be done again and again, such as "find out where we are" and "steer the
engine". The jobs took turns.

1. A few minutes before the landing, the computer showed an alarm with the number 1202. It meant: "I
   have more jobs than I can finish in time."
2. The reason was a radar, an instrument that measures distances. It was only needed later, for the flight back. But it was
   already switched on, as the astronauts' instructions said. Because of a fault in its connection to the computer,
   meaningless signals kept arriving. The computer spent time on each of them, and this time was missing for the real jobs.
3. The programmers had planned for the case that there is too much to do. Their software then dropped
   all jobs, and at once started the important ones again, such as steering the engine. Less important
   jobs were left out.
4. The radar was still on, so the computer was overloaded again after a short time, and the alarm came back. Each time,
   the software did the same. The computer kept steering, and the crew landed safely.

A processor has only so much time. Somebody has to decide what gets it first. On your PC, that is the
operating system. In firmware, it may one day be you.
:::

## Mistakes everyone makes [Core]

::: mistake Running the source code
```console setup="chmod -x hello.c"
$ ./hello.c
bash: line 3: ./hello.c: Permission denied
```

**What you see:** `Permission denied` means "this is not allowed". (Your message may leave out `line 3`.)

**Why:** `hello.c` is text for the compiler, not machine code. Linux keeps a mark on each file that says
whether it may be run, and a source file does not have that mark. If you use Windows, all files in the book folder may
have the mark. Then the shell tries to read your C code as if it were terminal commands, and you get a
different message, such as `syntax error`.

**Fixed:** compile it, and run the result: `./hello`.

**How to avoid it:** a name that ends in `.c` goes to `gcc`, never after `./`.
:::

::: mistake Code after return
**What you see:** a line is missing from the output, and GCC did not complain. You saw it in `after.c`.

**Why:** `return` ends `main`, and with it the process.

**Fixed:** put `return 0;` last:

```c file=after-fixed.c
#include <stdio.h>

int main(void)
{
    printf("Lights on.\n");
    printf("Lights off.\n");
    return 0;
}
```

```output for=after-fixed.c
Lights on.
Lights off.
```

**How to avoid it:** in a new program, write `return 0;` and the closing brace first, and then fill in the lines
above. When you add a line to an old program, check that it stands above `return 0;`.
:::

Some shorter ones:

- **Opening the program file in the editor.** You see strange signs or a warning. Close it without saving.
  Saving could destroy the program, and then you would have to compile again.
- **Taking a program to another system.** If it does not start there, copy the source code and compile
  it on that system.
- **"It worked a minute ago."** Each run is a new process and starts from the beginning. If the result is different now,
  something has changed: you compiled a new version of the program, or you started it in a different way.

::: wondering
**What if a process never ends?** Then you stop it with Ctrl+C, and Linux takes its memory back. If you close
the terminal, that normally stops the programs you started in it as well.

**Does the processor run my C lines one by one?** No. It runs machine code, and one line of C can become
many instructions. The Deeper section below shows them for `hello.c`.

**Is the memory of my computer full of old programs?** No. When a process ends, Linux can give its memory to
others.
:::

## See the machine code [Deeper]

The tool `objdump` came with GCC. It can show the instructions in a program file. The option `-d` asks for the
instructions, and `--disassemble=main` for only the ones that belong to `main`:

```console varying-output setup="gcc hello.c -o hello"
$ objdump -d --disassemble=main hello

hello:     file format elf64-x86-64


Disassembly of section .init:

Disassembly of section .plt:

Disassembly of section .plt.got:

Disassembly of section .plt.sec:

Disassembly of section .text:

0000000000001149 <main>:
    1149:	f3 0f 1e fa          	endbr64
    114d:	55                   	push   %rbp
    114e:	48 89 e5             	mov    %rsp,%rbp
    1151:	48 8d 05 ac 0e 00 00 	lea    0xeac(%rip),%rax        # 2004 <_IO_stdin_used+0x4>
    1158:	48 89 c7             	mov    %rax,%rdi
    115b:	e8 f0 fe ff ff       	call   1050 <puts@plt>
    1160:	b8 00 00 00 00       	mov    $0x0,%eax
    1165:	5d                   	pop    %rbp
    1166:	c3                   	ret

Disassembly of section .fini:
```

A program file is divided into parts, called sections. The headings with nothing below them are the sections that do not
contain `main`. You can ignore them. Look at the lines with three columns, after `<main>:`.

- **Left:** where the instruction stands in the program, counted in bytes.
- **Middle:** the instruction itself, as numbers. This is what the processor reads. The digits go up to
  `f`, because they are written in *hexadecimal*, which is the topic of [a later
  chapter](01-06-binary-and-hex.md).
- **Right:** the same instruction with a short name for people, such as `mov` for copying a value. This
  form is called **assembly**.

You do not have to understand the instructions. But find two things. The word `call` is the place where your
`printf` line starts a function from the standard library. It may say `puts` instead of `printf`. `puts` is a simpler
function, which prints a text and a new line. That is all your `printf` line does, so GCC took the simpler one. And near the end,
`mov` puts a zero, written as `$0x0`, into `%eax`. This is a small storage place inside the processor, and the code that started
`main` will look there for the exit status. So this is the 0 of `return 0;`.

If your computer has an Arm processor, such as a newer Mac, the names and numbers are completely
different. The C code is the same.

## Where a process waits [Deeper]

`ps` can also show what your processes are doing. The command `sleep 60` does nothing for 60 seconds, and an
`&` at the end of the line lets it run in the background, so that you get the prompt back at once:

```console varying-output match="sleep"
$ sleep 60 &
$ ps -C sleep -o pid,stat,comm
    PID STAT COMMAND
  51869 S    sleep
```

After the first line, your terminal also shows something like `[1] 51869`. That is the number of the new process. Later, it
says `Done` when the process has ended.

The option `-C sleep` picks the processes with that name. After `-o` you list the columns you want: `pid` is the
number of the process, `stat` its state, and `comm` the name of its command. The state starts
with `R` for one that is running, or would like to run and only waits for a free core. It starts with `S` for a process
that has nothing to do at the moment, because it waits for something else, such as a key. `sleep` waits for the
time to pass, so it has an `S`. A waiting process uses almost no processor time.

Ctrl+C does not stop a process in the background. You can leave this one alone, because it ends by itself after a
minute.

## Exercises [Core]

Save your answers in the folder `my-work/01-04`. Make it first, if you do not have it: open a new terminal in VS Code, type
`mkdir my-work/01-04`, and then `cd my-work/01-04`. From there, check exercise 1 with
`python3 ../../tools/try.py 01-04 1`.

::: exercise 1 Predict, then change
Save this program as `ex1.c` and compile it.

```c file=ex1-start.c
#include <stdio.h>

int main(void)
{
    printf("One process.\n");
    return 0;
}
```

```output for=ex1-start.c
One process.
```

How many lines does `./ex1 && ./ex1 && ./ex1` print? Decide first, and then try it. Now change one character
in the program so that the same command prints only one line. Compile it again before you try. The script checks this changed
program.

::: hint
How many processes does the command start? What does `&&` check before it starts the next one?
:::

::: hint
The first process has to report a failure.
:::

::: solution
```c file=ex1.c exit=1
#include <stdio.h>

int main(void)
{
    printf("One process.\n");
    return 1;
}
```

```output for=ex1.c
One process.
```

The first version printed three lines, one from each process. Now the first process returns 1, so the shell
does not start the second one.
:::
:::

::: exercise 2 Complete the life of a process
This program describes what happens after you type `./hello`, but steps 2 and 4 are missing. Save it as
`ex2.c`. Add two `printf` lines in the right places, so that it also prints `2. main starts.` and
`4. The exit status goes to the shell.`

```c file=ex2-starter.c starter
#include <stdio.h>

int main(void)
{
    printf("1. The program is loaded into memory.\n");
    printf("3. The statements run.\n");
    return 0;
}
```

::: hint
The statements run from top to bottom, so the place in the code decides the place in the output.
:::

::: hint
Step 4 is the last thing to print, but `return 0;` still has to come after it.
:::

::: solution
```c file=ex2.c
#include <stdio.h>

int main(void)
{
    printf("1. The program is loaded into memory.\n");
    printf("2. main starts.\n");
    printf("3. The statements run.\n");
    printf("4. The exit status goes to the shell.\n");
    return 0;
}
```

```output for=ex2.c
1. The program is loaded into memory.
2. main starts.
3. The statements run.
4. The exit status goes to the shell.
```
:::
:::

::: exercise 3 Repair the program
This program should print `Saving...` and then `Saved.` on two lines, and report success. It
has two mistakes, and GCC finds neither of them. Save it as `ex3.c` and run it. Your prompt will appear on the
same line as the output, and that is a clue.

```c file=ex3-starter.c starter
#include <stdio.h>

int main(void)
{
    printf("Saving...");
    return 0;
    printf("Saved.\n");
}
```

::: hint
One line never runs. Why?
:::

::: hint
When both lines run, check whether they stand on lines of their own.
:::

::: solution
```c file=ex3.c
#include <stdio.h>

int main(void)
{
    printf("Saving...\n");
    printf("Saved.\n");
    return 0;
}
```

```output for=ex3.c
Saving...
Saved.
```

`return 0;` stood too early, so the process ended before the second `printf`. The `\n` after `Saving...` was
missing as well.
:::
:::

::: exercise 4 From an empty file
Without looking back, write a program `ex4.c` that prints these three lines, each with the right word in
place of the dots. The words are `storage`, `memory` and `processor`.

- `The ... keeps files without power.`
- `The ... holds what is used right now.`
- `The ... carries out the instructions.`

::: hint
Which of the three forgets everything when the power goes off?
:::

::: hint
In the kitchen, they are the shelf, the worktop and the cook.
:::

::: solution
```c file=ex4.c
#include <stdio.h>

int main(void)
{
    printf("The storage keeps files without power.\n");
    printf("The memory holds what is used right now.\n");
    printf("The processor carries out the instructions.\n");
    return 0;
}
```

```output for=ex4.c
The storage keeps files without power.
The memory holds what is used right now.
The processor carries out the instructions.
```
:::
:::

::: challenge 5 Draw the build
Print this drawing, with exactly the same spaces. The second line begins with 13 spaces, and the third one with a single
space. It uses the escape sequences from [the first chapter](01-01-your-first-program.md). To practise the exit status as
well, let `main` return the number 4.

```
"hello.c" --\
             gcc --> "hello"
 stdio.h  --/
```

::: hint
Count the characters that need a backslash: four quotes and one backslash.
:::

::: hint
The end of the first line is `--\\\n`: one printed backslash, and then a new line.
:::

::: solution
```c file=ex5.c exit=4
#include <stdio.h>

int main(void)
{
    printf("\"hello.c\" --\\\n");
    printf("             gcc --> \"hello\"\n");
    printf(" stdio.h  --/\n");
    return 4;
}
```

```output for=ex5.c
"hello.c" --\
             gcc --> "hello"
 stdio.h  --/
```
:::
:::

## Quiz [Core]

```quiz
Q: What does the file `hello` contain after you compile `hello.c`?
- [x] Machine code, and information for the operating system :: Yes. The compiler translated your text into the processor's instructions.
- [ ] The same text as `hello.c`, but checked :: `cat hello` would then show your code. It shows strange signs instead.
- [ ] The output of the program :: The output appears only when the program runs.
why: Source code is for people, and machine code is for the processor. The compiler makes one from the other.

Q: You start the same program in two terminals at the same time. What do you have?
- [x] One program and two processes :: Right. Each process has its own memory.
- [ ] Two programs and one process :: It is the other way round. There is still only one program file.
- [ ] An error, because the program is already running :: Linux can start the same program many times.
why: A process is one run of a program. Every start makes a new one.

Q: You compiled `hello.c`, and then you deleted it by accident. What does `./hello` do?
- [ ] It fails, because the source code is gone :: The processor never reads the source code.
- [x] It runs as before :: Yes. The program file holds everything it needs. But you can no longer change it.
- [ ] It asks GCC to make the source code again :: GCC translates in one direction only. Your text cannot be recovered from the program.
why: Building needs the source code. Running does not.

Q: One core, fifty processes. How do they all make progress?
- [x] They take very short turns :: Yes. The operating system switches between them many times in a second.
- [ ] The core runs all fifty in the same moment :: In any one moment, a process either has the core or waits for it.
- [ ] Each one runs to its end before the next one starts :: Then your clock would stand still until you closed the browser.
why: The operating system stops one process, remembers where it was, and lets another one go on.
```

## Summary [Core]

::: summary
- The processor carries out tiny instructions. Memory holds what is in use, and storage keeps files.
- `gcc` translates source code into machine code. That is needed once after each change.
- A process is a program that is running, with memory of its own. Every run starts fresh.
- A process ends when `main` returns. Statements after `return` do not run.
- The operating system lets many processes share a few cores by taking turns.

| To do this | Type this |
|---|---|
| build a program | `gcc -std=c17 -Wall -Wextra -Wpedantic hello.c -o hello` |
| start a process from it | `./hello` |
| list the processes of this terminal | `ps` |
| stop the process that is running | Ctrl+C |
| see the size of a file | `wc -c hello` |
:::

You now know what happens when everything goes right. In the next chapter you will learn to read what
GCC tells you when something is wrong.
