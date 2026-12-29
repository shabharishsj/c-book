# The terminal

In January 2015, some people who played computer games on Linux lost far more than a game. They had
moved the folder of a program called Steam. When they started it again, a small file of terminal
commands inside Steam tried to clean up its own folder. It no longer knew where that folder was, and
it did not check. So it deleted their personal files instead.

The command that did the damage was a normal one. It was given the wrong place. In a terminal, *where*
matters as much as *what*, and this chapter teaches you both.

::: warm-up
Three quick questions about the first two chapters.

```quiz
Q: You changed `hello.c` and saved it. What must you do before `./hello` shows the change?
- [ ] Close the terminal and open it again :: The terminal is not the problem. The program is still the old one.
- [x] Compile again :: Yes. The program is a separate file, made from the source code.
- [ ] Nothing :: The program does not change when you edit the source code.
why: Edit, save, compile, run. The source file and the program are two files.

Q: What does this print? `printf("Red"); printf("Blue\n");`
- [ ] `Red` and `Blue` on two lines :: Nothing ends the line after `Red`. A new `printf` does not start a new line.
- [x] `RedBlue` on one line :: Right. Only `\n` starts a new line.
- [ ] `Red Blue` on one line :: There is no space between the quotes, so none is printed.
why: `printf` prints exactly what is between the quotes, and the next one carries on from the same spot.

Q: What does `return 0;` at the end of `main` tell the system?
- [x] That everything went well :: Yes. Today you will see that number.
- [ ] That the program printed nothing :: The number has nothing to do with what was printed.
- [ ] That the program should run again :: It ends `main`. Nothing is repeated.
why: `main` hands one whole number to the system that started the program. Zero means success.
```
:::

::: goals
- Read a command: its name, its options and what it works on
- Always know which folder you are in, and move to another one
- Make, copy, rename and delete files, and know what cannot be undone
- See the number that `main` returns, and use it
:::

## The parts of a command [Core]

You have already typed commands such as `ls` and `gcc`. They all have the same shape. Look at this one:

```
ls -F my-work
```

| Part | Here | What it does |
|---|---|---|
| name | `ls` | says which command to run |
| option | `-F` | changes how it works; here, it marks each folder with a `/` |
| argument | `my-work` | says what to work on; here, which folder to list |

An **argument** is a piece of information that you give to a command. Some commands need one, some
take several, and some need none. Spaces separate the parts, so `ls -F` is right and `ls-F` is a
name that Linux does not know.

The program that reads your line, splits it at the spaces and starts the command is called a
**shell**. Yours is `bash`, whose name you saw in an error message in the last chapter. People often
say "terminal" when they mean the shell. The terminal is the window, and the shell is the one who
answers in the chat.

## Where am I? [Core]

A shell is always "in" one folder. This is the **working directory**. When you type `ls` without an
argument, you get a list of that folder. When you type `gcc hello.c`, GCC looks for `hello.c` there.

To see where you are, type `pwd`, short for "print working directory". Your answer depends on your
computer. If a reader called Ada opens a new terminal in VS Code, it may look like one of these:

| Ada's computer | A possible answer to `pwd` |
|---|---|
| Windows, book in Documents | `/mnt/c/Users/Ada/Documents/c-book` |
| Ubuntu | `/home/ada/c-book` |
| Mac, inside Multipass | `/home/ubuntu/c-book` |

Read such a line from left to right. Each `/` means "and inside that". The last line says: start at
the top, go into `home`, then into `ubuntu`, then into `c-book`.

Folders contain files and other folders, so together they form a tree. This is a small part of the
tree on Ada's Ubuntu computer. The top is written as a single `/`:

```
/
|-- home
|   `-- ada                 Ada's own files
|       `-- c-book
|           |-- html
|           |-- tools
|           `-- my-work
|               |-- 01-01
|               `-- 01-02
`-- usr
    `-- bin                 many installed commands, such as gcc
```

::: mental-model Standing in a building
Think of each folder as a room, and of the working directory as the room where you are standing. `pwd`
asks "which room is this?", `ls` looks around, and `cd` walks through a door. A command works in
the room you are in, unless you tell it about another one.

**Where this breaks down:** walking takes you through every room on the way. `cd` can jump to any
folder in one step, if you say exactly where it is.
:::

### Moving around

You can try this part right away, because every Ubuntu computer has the folders `/usr` and
`/usr/bin`. These commands only look around, so they cannot break anything.

```console
$ cd /usr
$ pwd
/usr
$ cd bin
$ pwd
/usr/bin
$ cd ..
$ pwd
/usr
```

The first command jumped to `/usr` from wherever you were. The second `cd` said only `bin`, so the
shell looked for `bin` inside the folder where you already were. Then `..`, the folder above, took you
back.

A description of where a file or folder is, such as `/usr/bin` or `bin`, is a **path**. There are two
kinds, and the first character tells you which one you have:

| Kind | Starts | Example | Meaning |
|---|---|---|---|
| **absolute path** | with `/` | `/usr/bin` | begin at the top of the tree; the same from everywhere |
| **relative path** | with a name or a dot | `bin`, `../tools` | begin at the working directory |

Three short names save typing:

| Name | Means |
|---|---|
| `.` | the folder you are in |
| `..` | the folder above it |
| `~` | your **home folder**, the one for your own files, such as `/home/ada` |

Now `./hello` makes sense. It is a relative path: "in this folder, the file `hello`". And
`python3 ../../tools/try.py` names a file two folders up and then down into `tools`.

The shell replaces `~` with the full path of your home folder before the command starts. So
`~/c-book` becomes `/home/ada/c-book`, which is an absolute path and works from everywhere.

If you are lost, type `cd` with nothing after it. It
takes you home.

```quiz
Q: You are in `/home/ada/c-book/my-work/01-02`. You type `cd ../01-01`. Where are you now?
- [ ] `/01-01` :: The path does not start with `/`, so it does not begin at the top of the tree.
- [x] `/home/ada/c-book/my-work/01-01` :: Yes. One folder up is `my-work`, and from there you go into `01-01`.
- [ ] `/home/ada/c-book/01-01` :: That is two folders up and then down. There is only one `..` here.
why: Take a relative path one piece at a time, starting from where you are: `..` goes up to `my-work`, and `01-01` goes down.

Q: You are in `my-work/01-02`, and you type `cd my-work/01-01`. What happens?
- [ ] You go to `my-work/01-01` :: You would, if you were in the book folder. The shell starts looking where you are now.
- [x] You get an error, because there is no `my-work` inside `01-02` :: Right. `cd ../01-01` would work.
- [ ] The shell searches the whole computer for `my-work` :: The shell never searches. It follows the path exactly.
why: A relative path begins at the working directory. The same path can be right in one folder and wrong in another.
```

## Working with files [Core]

You can create and move files with the mouse in VS Code. The terminal is worth learning anyway. It
is often quicker, and some computers that run C have no mouse and no windows at all.

Make a practice folder first. Open a new terminal, so that you are in the book folder, and type:

```console not-tested="the folder exists only in your copy of the book"
$ mkdir my-work/01-03
$ cd my-work/01-03
```

`mkdir` means "make directory". If it says `File exists`, the folder is already there, and you can
go on. Now make a second folder, `practice`, and work inside it:

```console setup="rm -f *"
$ mkdir practice
$ cd practice
$ touch notes.txt
$ mkdir old
$ ls -F
notes.txt  old/
```

`touch` makes an empty file if there is none with that name. The list shows one file and one folder.
You can tell them apart by the `/` that `-F` adds. It is not part of the name. After a program such as
`hello`, `-F` adds a `*` instead.

### Copy, move, rename

Two commands do most of the work. Both take two arguments: first *from*, then *to*.

```console continue
$ cp notes.txt copy.txt
$ ls -F
copy.txt  notes.txt  old/
$ mv copy.txt plan.txt
$ ls -F
notes.txt  old/	 plan.txt
$ mv plan.txt old
$ ls -F
notes.txt  old/
$ ls -F old
plan.txt
```

`cp` copies: afterwards there are two files. `mv` moves: there is still only one, with a new name or
in a new place. Look at the two uses of `mv`. There was no `plan.txt`, so the first one gave the file
that name. But `old` is a folder, so the second one put the file *into* it.

To see what is inside a text file, type `cat` and its name. Your `notes.txt` is empty, so there is
nothing to see. For a file `hello.c` with the first program of this book, it looks like this (you only
need to read this one):

```c file=hello.c hidden quiet
#include <stdio.h>

int main(void)
{
    printf("Hello!\n");
    return 0;
}
```

```console
$ cat hello.c
#include <stdio.h>

int main(void)
{
    printf("Hello!\n");
    return 0;
}
```

::: tip cp and mv do not ask
If the name after *to* is already used by a file, `cp` and `mv` replace that file, and its old
content is gone. Add the option `-i`, as in `cp -i notes.txt plan.txt`, and they ask you first.
:::

```quiz
Q: A folder contains only `a.txt`. You type `cp a.txt b.txt` and then `mv b.txt c.txt`. Which files are there now?
- [ ] `a.txt`, `b.txt` and `c.txt` :: `mv` does not leave the old name behind.
- [x] `a.txt` and `c.txt` :: Yes. The copy was made and then renamed.
- [ ] `c.txt` :: `cp` leaves the original where it was.
why: `cp` adds a file. `mv` only changes the name or the place of one.
```

## Deleting files [Core]

The command `rm`, short for "remove", deletes files. **It does not put them in a recycle bin, and there
is no undo.** It also says nothing when it succeeds.

```console setup="rm -f *; mkdir practice; cd practice; mkdir old; touch notes.txt old/plan.txt"
$ rm notes.txt
$ ls -F
old/
$ rm old
rm: cannot remove 'old': Is a directory
$ rm -r old
$ ls -F
```

A plain `rm` refuses to delete a folder. With the option `-r` it deletes the folder and everything
inside it, at every level. The last `ls` prints nothing, because nothing is left.

You will also see `rm -rf` on websites. The `f` stands for "force": do not ask, and do not complain
when something is missing. You need it nowhere in this book, so leave it out.

Three habits keep you safe:

1. **Know where you are.** Type `pwd` before you delete anything.
2. **Look first.** Type `ls` with the same names, such as `ls *.txt`. If the list is right, press the
   Up arrow key and change `ls` to `rm`.
3. **Read the line again** before you press Enter, above all when it contains `*`.

::: bug-story An empty name
The commands from the start of this chapter looked roughly like "delete everything in *folder*/". The
name of the folder was meant to be filled in while they ran. After people had moved Steam, the name came out
empty, and what was left was "delete everything in /", the top of the tree. The files of the
system survived, because on Linux you need `sudo` to delete those. Your own files have no such
protection: a command that you start may delete whatever you may delete.

Valve, the company behind Steam, said that it would add checks. The lesson goes beyond the terminal:
before you do something that cannot be undone, check the value you are about to use. You will do the
same in C.
:::

## The number that main returns [Core]

Every program you have written ends with `return 0;`. The number goes to the system that started the
program, and nothing appears on the screen. It is time to look at it.

Go back to `my-work/01-03` first. From `practice`, that is `cd ..`. If you are somewhere else, open a new
terminal, which starts in the book folder, and type `cd my-work/01-03`. Make the two files `ready.c`
and `trouble.c` there.

One of the programs reports that all is well, and the other reports a problem:

```c file=ready.c
#include <stdio.h>

int main(void)
{
    printf("Printer ready.\n");
    return 0;
}
```

```output for=ready.c
Printer ready.
```

```c file=trouble.c exit=1
#include <stdio.h>

int main(void)
{
    printf("Out of paper.\n");
    return 1;
}
```

```output for=trouble.c
Out of paper.
```

You know every line of both programs. Only the text and the number after `return` differ. Compile
them, and ask for the number after each run:

```console
$ gcc -std=c17 -Wall -Wextra -Wpedantic ready.c -o ready
$ gcc -std=c17 -Wall -Wextra -Wpedantic trouble.c -o trouble
$ ./ready
Printer ready.
$ echo $?
0
$ ./trouble
Out of paper.
$ echo $?
1
```

The number is called the **exit status** of the program. `echo` is a command that prints its
arguments. `$?` is a short name for "the exit status of the last command", and the shell replaces it
with the number before `echo` starts. (This `$` is something you type. It is not the prompt.)

The rule for the number is the same for nearly all commands:

- **0 means success.**
- **Any other number means that something went wrong.** Which number means what is up to each program.

It may seem odd that zero is the good one. But there is only one way to succeed, and there are many
ways to fail. So the failures need the many numbers.

Notice what the number does *not* do. Changing `return 0;` to `return 1;` does not make a program
fail, and it prints no warning. It is a report. You, the programmer, decide what to report.

### Who reads it?

People read the text on the screen. Other programs read the exit status. The shell can use it, too,
to decide what happens next. Put `&&` between two commands, and the second one runs only if the first
one succeeded:

```console
$ gcc -std=c17 -Wall -Wextra -Wpedantic ready.c -o ready && ./ready
Printer ready.
```

```flow alt="GCC finishes. If its exit status is 0, the program runs. If not, the shell stops and the program does not run."
gcc -> Exit status 0? -yes-> ./ready runs
Exit status 0? -no-> ./ready is skipped
```

GCC is a program as well, so it has an exit status: 0 if it made your program, and another number if
there was an error. Suppose that `typo.c` is a copy of `ready.c`, but its line 5 has lost
its semicolon:

```c
    printf("Printer ready.\n")
```

What do you expect after the error message?

```console setup="sed '5s/;$//' ready.c > typo.c"
$ gcc -std=c17 -Wall -Wextra -Wpedantic typo.c -o typo && ./typo
typo.c: In function ‘main’:
typo.c:5:31: error: expected ‘;’ before ‘return’
    5 |     printf("Printer ready.\n")
      |                               ^
      |                               ;
    6 |     return 0;
      |     ~~~~~~                     
$ echo $?
1
```

GCC reported the error and returned 1, so the shell did not try to run `./typo`. This solves a problem
from the last chapter. If you compile and run with one line and `&&`, you cannot run an old program by
accident after a failed compile.

```quiz
Q: You type `./trouble && ./ready`. What appears?
- [ ] `Out of paper.` and then `Printer ready.` :: `&&` starts the second program only if the first one reported success.
- [x] Only `Out of paper.` :: Yes. `trouble` runs and prints its text, but it returns 1, so the shell stops there.
- [ ] Nothing :: The first program always runs. Its exit status is known only when it has finished.
why: `&&` looks at the exit status, not at the text on the screen.
```

## Type less, and get help [Core]

Nobody types long names in full. These keys work in the terminal:

| Key | What it does |
|---|---|
| Tab | completes a name: type `cd pra` and press Tab, and `practice` appears |
| Up arrow | brings back earlier commands |
| Ctrl+C | stops the program that is running and gives you the prompt back |

If Tab does nothing, no name fits, or several do. Press it twice to see the choices. Tab is also a
good spelling check: a name that it completes really exists.

Ctrl+C is your way out whenever a program does not stop by itself. Sometimes the terminal seems to hang
because a command is waiting for you to type something, and Ctrl+C helps there too. In a terminal
this key normally means "stop", not "copy".

Most commands explain themselves if you add the option `--help`. Type `mkdir --help`, for example. The
answer is long, but one line near the top tells you how to use the command:

```
Usage: mkdir [OPTION]... DIRECTORY...
```

Square brackets mean "you may leave this out", and three dots mean "you may give several".
So `mkdir` needs at least one name, and `mkdir a b c` makes three folders. The answer also lists
the options. Look up the one you need and ignore the rest.

There is also a manual. `man ls` shows the page about `ls`. Move with the arrow keys, and press `q` to
leave.

::: fun-fact Two letters since 1971
The commands `ls`, `cp`, `mv` and `rm` are more than fifty years old. They come from Unix, the system
that Linux is modelled on, and the system that C was created for. Their names are short because
people typed them on slow, heavy machines that printed on paper.
:::

## Mistakes everyone makes [Core]

::: mistake A space in the wrong place
You want to delete all C files in a folder and keep your notes. The names must end in `.c`, so you
mean `rm *.c`. But a space slips in. **BROKEN - do not copy:**

```console setup="rm -f *; mkdir practice; cd practice; touch a.c b.c notes.txt"
$ ls
a.c  b.c  notes.txt
$ rm * .c
rm: cannot remove '.c': No such file or directory
$ ls
```

**What you see:** a message about a file `.c`, and an empty folder. The notes are gone as well.

**Why:** the space makes two arguments. The first one, `*`, stands for every file in the folder. The
second one, `.c`, is a file that does not exist, and that is the only thing `rm` complains about.

**Fixed:** `rm *.c`, without the space.

**How to avoid it:** look first. `ls * .c` would have shown you `notes.txt` in the list.
:::

::: mistake A name with a space in it
```console setup="rm -f *; mkdir 'my notes'"
$ cd my notes
bash: line 3: cd: too many arguments
```

**Why:** the shell splits the line at every space, so `cd` received two arguments, `my` and `notes`.

**Fixed:** put the name in quotes, so that it stays in one piece:

```console continue
$ cd "my notes"
```

**How to avoid it:** use no spaces in the names you choose, for example `my-notes`. If a folder on the way to
your book has a space in its name, use the quotes, or let Tab complete the name.
:::

::: mistake Asking for the exit status too late
```console setup="gcc trouble.c -o trouble"
$ ./trouble
Out of paper.
$ ls -F ready.c
ready.c
$ echo $?
0
```

**What you see:** 0, although `trouble` returns 1.

**Why:** `$?` belongs to the *last* command. That was `ls`, and it succeeded.

**Fixed:** type `echo $?` directly after the program.

**How to avoid it:** do nothing in between. Even a second `echo $?` prints 0, because it reports on
the first `echo`.
:::

Some shorter ones:

- **`No such file or directory`.** The path is wrong from where you are. Check with `pwd` and `ls`.
- **`Is a directory`.** You gave a folder to a command that wants a file, such as `cat`.
- **Capital letters.** `Notes.txt` and `notes.txt` are two different files in Linux.
- **`\` instead of `/`.** Windows writes paths with `\`. In a Linux terminal, always use `/`.

::: wondering
**Can `rm` destroy Linux itself?** Not without `sudo`. The system's files belong to the
administrator, so a plain `rm` is refused there. Your own files are the ones at risk, and that is one
more reason to use `sudo` only for installing software.

**Where is my C: drive?** In WSL it is the folder `/mnt/c`. A Windows path such as
`C:\Users\Ada` becomes `/mnt/c/Users/Ada`.

**What happens to the working directory when I close the terminal?** The shell forgets it. A new
terminal in VS Code starts in the book folder again. Your files stay as they are.

**Can I use other numbers than 0 and 1?** Yes, small ones up to 125 are safe on Linux. The Deeper
section below shows what happens to large ones.
:::

## More that ls can show [Deeper]

Files whose names begin with a dot are hidden: `ls` leaves them out. Programs keep their settings in
such files. The option `-a`, for "all", shows them:

```console setup="rm -f *; touch .settings notes.txt"
$ ls
notes.txt
$ ls -a
.  ..  .settings  notes.txt
```

You know the first two names in that list. They are `.`, this folder, and `..`, the one above.

`ls -l` gives a long list, with one line for each file. A line looks different on every computer,
because it holds an owner and a date. Here the owner's real name has been replaced by `ada`:

```console varying-output setup="gcc ready.c -o ready; ls() { command ls $@ | sed s/$(id -un)/ada/g; }"
$ ls -l ready ready.c
-rwxr-xr-x 1 ada ada 15952 Dec 29 23:32 ready
-rw-r--r-- 1 ada ada    85 Dec 29 23:32 ready.c
```

The parts that you can use now are the size (the number before the date), the time of the last change,
and the first column. It says what may be done with the file: `r` means read, `w` means
write, which is another word for change, and `x` means run it as a program. A dash means "no".
GCC sets the `x` on the programs that it makes. The very first character is different: it is `d` for a
folder and a dash for an ordinary file.

Why does `rwx` come three times? Linux is made for computers with many users. The first three
characters are for the owner of the file, the next three for a group of users, and the last three for
everybody else. The two names in the middle are that owner and that group. (On Windows, files under
`/mnt/c` may all show an `x`.)

## Save the output in a file [Deeper]

The sign `>` sends the output of a command into a file instead of the screen:

```console setup="gcc ready.c -o ready"
$ ./ready > log.txt
$ cat log.txt
Printer ready.
$ ./ready >> log.txt
$ cat log.txt
Printer ready.
Printer ready.
```

`>` starts the file afresh each time and deletes what was in it. `>>` adds to the end. Your program
does not notice the difference. It prints as always, and the shell decides where the text goes.

Be careful with names here. `./ready > ready.c` would replace your source code with one line of output.

## Exit statuses that go wrong [Deeper]

On Linux the shell sees only a number from 0 to 255. If `main` returns something larger, only the
remainder after dividing by 256 arrives. So the number 256, meant to report a failure, turns into this:

```c file=wrap.c
#include <stdio.h>

int main(void)
{
    printf("Something failed.\n");
    return 256;
}
```

```output for=wrap.c
Something failed.
```

```console
$ gcc -std=c17 -Wall -Wextra -Wpedantic wrap.c -o wrap
$ ./wrap
Something failed.
$ echo $?
0
```

That is a failure reported as a success. The compiler gives no warning.

The shell itself also uses some numbers. If it finds no command with the name you typed, the status
is 127:

```console match="127"
$ helo
bash: line 1: helo: command not found
$ echo $?
127
```

That is why small numbers, up to 125, are the safe choice for your own programs.

## What the standard promises [Expert]

The C standard gives a fixed meaning only to 0, which reports success, and to two names,
`EXIT_SUCCESS` and `EXIT_FAILURE`. The names come from another part of the standard library,
`stdlib.h`:

```c file=portable.c exit=1
#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    printf("Out of paper.\n");
    return EXIT_FAILURE;
}
```

```output for=portable.c
Out of paper.
```

What any other number means is **implementation-defined**: each system decides, and has to say so in its
documentation. On Linux, `EXIT_FAILURE` is 1, and the numbers from 0 to 255 arrive unchanged. This book
writes `return 1;` in short programs, because they run on Linux.

## Exercises [Core]

Save your answers in `my-work/01-03/`. To check exercise 1, go to that folder and type
`python3 ../../tools/try.py 01-03 1`. The script also checks the exit status. If the text is right and
the number is wrong, it tells you.

::: exercise 1 Predict, then change
Save this program as `ex1.c` and compile it.

```c file=ex1-start.c
#include <stdio.h>

int main(void)
{
    printf("Battery low.\n");
    return 0;
}
```

```output for=ex1-start.c predict
Battery low.
```

First predict what this line shows. Then run it:

```
./ex1 && echo "Safe to fly"
```

The result would be a dangerous one for a drone. Change the program so that it still prints `Battery low.`, but
reports a failure with the number 1. Then run the line again.

::: hint
`&&` does not read the text. What does it look at?
:::

::: hint
Only one character in the program has to change.
:::

::: solution
```c file=ex1.c exit=1
#include <stdio.h>

int main(void)
{
    printf("Battery low.\n");
    return 1;
}
```

```output for=ex1.c
Battery low.
```

Before the change, the shell saw a 0 and started `echo`:

```console setup="gcc ex1-start.c -o ex1"
$ ./ex1 && echo "Safe to fly"
Battery low.
Safe to fly
```

Now it sees a 1 and does not:

```console setup="gcc ex1.c -o ex1"
$ ./ex1 && echo "Safe to fly"
Battery low.
```
:::
:::

::: exercise 2 Follow the commands
A folder contains two files, `notes.txt` and `plan.txt`. Somebody types these commands there:

```
mkdir box
cp notes.txt old.txt
mv plan.txt box
rm notes.txt
```

Which names does `ls -F` show now? Work it out on paper first. Then complete this program so that it
prints the names, one on each line, in alphabetical order, with a `/` after a folder. Save it as `ex2.c`.

```c file=ex2-starter.c starter
#include <stdio.h>

int main(void)
{
    printf("box/\n");

    return 0;
}
```

::: hint
Write down the list of names and change it after each command. Which commands remove a name from
this folder?
:::

::: hint
`cp` adds one name. `mv` and `rm` each take one away.
:::

::: solution
```c file=ex2.c
#include <stdio.h>

int main(void)
{
    printf("box/\n");
    printf("old.txt\n");
    return 0;
}
```

```output for=ex2.c
box/
old.txt
```

Here are the real commands. The file `plan.txt` still exists, but inside `box`:

```console setup="rm -f *; touch notes.txt plan.txt"
$ mkdir box
$ cp notes.txt old.txt
$ mv plan.txt box
$ rm notes.txt
$ ls -F
box/  old.txt
$ ls box
plan.txt
```
:::
:::

::: exercise 3 Repair the program
This program should print `Disk full.` and report a failure with the number 1. It has two mistakes.
GCC finds one of them. Save it as `ex3.c`.

```c file=ex3-starter.c starter
#include <stdio.h>

int main(void)
{
    printf("Disk full.\n);
    return 0;
}
```

::: hint
Fix what GCC reports first. Then run the program and look at its exit status.
:::

::: hint
Every text in quotes needs a quote at both ends. For the second mistake, type `echo $?` directly
after `./ex3`.
:::

::: solution
```c file=ex3.c exit=1
#include <stdio.h>

int main(void)
{
    printf("Disk full.\n");
    return 1;
}
```

```output for=ex3.c
Disk full.
```

The closing quote was missing, and the program reported success although the disk was full. GCC cannot
find the second mistake, because `return 0;` is correct C.
:::
:::

::: exercise 4 From an empty file, without the mouse
Use only the terminal until you write the code. In `my-work/01-03`, make a folder `ex4`, go into it, and
make an empty file `main.c` there. Then open the file in VS Code and write a program that:

- prints `I know where I am.`
- prints `I can find my way back.`
- returns 3

Compile and run it, and check the 3 yourself. To use the script, go back to `my-work/01-03` first. It
accepts a folder called `ex4` as well as a file called `ex4.c`.

::: hint
You need three commands before you write any code: one makes a folder, one goes into it, and one makes an
empty file.
:::

::: hint
The commands are `mkdir ex4`, `cd ex4` and `touch main.c`. To go back afterwards, type `cd ..`
:::

::: solution
```c file=ex4.c exit=3
#include <stdio.h>

int main(void)
{
    printf("I know where I am.\n");
    printf("I can find my way back.\n");
    return 3;
}
```

```output for=ex4.c
I know where I am.
I can find my way back.
```

In your folder the file is called `main.c`. Compile it with
`gcc -std=c17 -Wall -Wextra -Wpedantic main.c -o main`, run `./main`, and then type `echo $?`.
:::
:::

::: challenge 5 A helpful complaint
When somebody uses a command wrongly, a good program explains itself and reports a failure. Many
programs return 2 for this. Write a program that prints these three lines and returns 2. It uses the
escape sequences from the first chapter.

```
Use: show "file name"
Linux path:   /home/ada/notes.txt
Windows path: C:\Users\Ada\notes.txt
```

::: hint
Two kinds of characters need a backslash in front of them.
:::

::: hint
The Windows path has three backslashes, so you type six.
:::

::: solution
```c file=ex5.c exit=2
#include <stdio.h>

int main(void)
{
    printf("Use: show \"file name\"\n");
    printf("Linux path:   /home/ada/notes.txt\n");
    printf("Windows path: C:\\Users\\Ada\\notes.txt\n");
    return 2;
}
```

```output for=ex5.c
Use: show "file name"
Linux path:   /home/ada/notes.txt
Windows path: C:\Users\Ada\notes.txt
```
:::
:::

## Quiz [Core]

```quiz
Q: Which command goes to the same folder, wherever you are when you type it?
- [ ] `cd practice` :: This looks for `practice` inside the folder you are in now.
- [x] `cd /usr/bin` :: Yes. A path that starts with `/` begins at the top of the tree.
- [ ] `cd ..` :: "One folder up" depends on where you are.
why: Absolute paths start with `/` and always mean the same place. Relative paths start from the working directory.

Q: You are about to type `rm *.txt`. What is the best thing to do first?
- [ ] Add `-f`, so that it cannot fail :: `-f` only makes `rm` quieter. It gives you less protection, not more.
- [x] Type `ls *.txt` and read the list :: Yes. It shows exactly the names that `rm` would delete.
- [ ] Nothing, because deleted files can be brought back :: `rm` does not use a recycle bin.
why: `ls` with the same names shows you the result before it is too late.

Q: A program prints `ERROR!` and ends with `return 0;`. What does the shell think?
- [x] That it succeeded :: Right. The shell looks only at the exit status.
- [ ] That it failed, because of the text :: The shell does not read what a program prints.
- [ ] It cannot tell :: It can. The exit status is 0, and 0 means success.
why: The text is for people and the exit status is for other programs. A good program makes them agree.

Q: What does `mv a.txt b.txt` do if there is already a file `b.txt`?
- [ ] It asks you what to do :: It would ask with the option `-i`. Normally it does not.
- [ ] It keeps both files :: Two files in one folder cannot have the same name.
- [x] It replaces `b.txt`, and the old content is lost :: Yes. `cp` does the same.
why: `cp` and `mv` replace files silently. Add `-i` if you want them to ask.
```

## Summary [Core]

::: summary
- A command is a name, then options, then arguments, with spaces between them.
- The shell is always in one folder, the working directory. Relative paths start there. Absolute
  paths start with `/`.
- `rm` cannot be undone. Look with `ls` first.
- `main` returns the exit status: 0 for success, anything else for a problem.
- `&&` runs the second command only if the first one succeeded.

| To do this | Type this |
|---|---|
| see where you are | `pwd` |
| list files, with folders marked | `ls -F` |
| go into a folder, up, or home | `cd name`, `cd ..`, `cd` |
| make a folder, or an empty file | `mkdir name`, `touch name` |
| copy | `cp from to` |
| move or rename | `mv from to` |
| show a text file | `cat name` |
| delete a file, or a folder and all in it | `rm name`, `rm -r name` |
| see the last exit status | `echo $?` |
| stop a running program | Ctrl+C |
:::

You can now find your way around, and you know what a program says to the system when it ends. In the
next chapter you will look at what happens in between: how a computer runs a program.
