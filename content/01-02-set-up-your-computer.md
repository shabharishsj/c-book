# Set up your computer

Suppose you have a file called `hello.c` on your computer, with a correct program in it. You
double-click it. What happens? Not `Hello!`. At best, a text editor opens and shows you your own
code. The reason is that nobody has compiled it yet. `hello.c` is source code, and your computer has no
compiler. In this chapter, you get one.

::: goals
- Name the three tools you need, and say what each one does
- Install them on Windows, macOS or Linux
- Write, compile and run a program on your own computer
- Choose an editor without worrying about the choice
- Recognise the three problems that stop most beginners on the first day
:::

Installing takes most of the time in this chapter, and much of that is waiting for downloads.
You do it only once.

## What you need [Core]

The website in the last chapter hid three separate tools behind one page. On your own computer
you will use them one by one:

| Tool | What you do with it | In this book |
|---|---|---|
| an **editor** | type source code and save it in a file | Visual Studio Code |
| a compiler | turn that file into a program | GCC |
| a **terminal** | type commands, such as "compile this file" and "run it" | the one inside your editor |

An editor is for plain text. It does not have fonts or page margins like a word processor, but it
colours your code and helps you type it.

A terminal is a window where you type **commands**. A command is one line of text that asks the
computer to do something. You press Enter, the answer appears below, and the terminal waits for
the next command.

::: mental-model A chat with your computer
A terminal is like a chat. You send one line, you get an answer, and then it is your turn again.
Sometimes the answer is empty. That usually means "done, and nothing went wrong".

**Where this breaks down:** a friend works out what you mean when you mistype a word. A terminal
does not. It also may not ask "are you sure?" before it does something.
:::

You need only four or five commands today, and each one is explained. [The next
chapter](01-03-the-terminal.md) teaches the terminal properly.

### Where is the folder of this book?

You will soon need to know where the book lies on your computer. The book is a folder, and it
holds everything that belongs to it: `html` with the pages that you are reading, `my-work` for your own
programs, and `tools` with a few helpers. Look at the address bar of your browser. It shows where this page
is, and the folder that contains `html` is the folder of the book. (If the address begins with `http`, you
are reading a copy on the internet. Then you need the whole folder on your own computer first.)

- **Windows and Linux:** the folder can stay where it is, for example in Documents.
- **Mac:** move it into your *home folder*, and give it the name `c-book`. The home folder is the one with your
  user name, and it contains Documents and Desktop. Step 1 needs it to be there.

### Why this book uses Linux

Your computer runs an **operating system**: the software that starts programs and looks after
files and screens. Windows and macOS are operating systems. So is **Linux**, which is free, and
which runs on many servers, phones and small devices.

This book uses Linux for all its programs. GCC and the tools for finding mistakes work well
there, and every reader then sees the same messages. You do not have to replace anything: on
Windows and macOS, Linux can run in a window beside your other programs.

Here is who does what:

```layers alt="Your normal system, Windows or macOS, runs the editor. Linux runs inside it and holds the terminal, GCC and your compiled programs. Both see the book folder."
Windows or macOS | your normal system | the editor
Ubuntu (Linux) | runs inside it | the terminal, GCC, your programs
The book folder | seen by both | your source code
```

The last row matters: there is only one book folder. You write a file in it with your editor, and the
compiler inside Linux sees the same file.

Different groups of people offer their own Linux. The one used here is **Ubuntu**. If your computer already
runs Ubuntu, everything happens in one system, and step 1 will be very short.

```quiz
Q: You have typed a program and saved it as `hello.c`. Which tool do you need next to make it run?
- [x] The compiler :: Yes. It turns the source code into a program. You ask for it by typing a command in the terminal.
- [ ] The editor :: The editor has done its work. The file is saved, but it is still only text.
- [ ] A word processor :: A word processor is for letters and reports. It adds hidden formatting that a compiler cannot read.
why: Editor, compiler, run: always in that order. The terminal is where you ask for the last two.
```

## Step 1: Get Linux [Core]

Read this first, whichever computer you have:

- **The `$` is not part of a command.** In this book it stands for "the terminal is ready", so type
  only what comes after it. Your terminal shows something else in that place, such as `PS C:\>` or
  your name. This text is called the **prompt**. When it appears again, the command has finished.
- **Passwords stay hidden.** While you type a password in a terminal, you may see stars, or nothing
  at all. Both are normal: the keys work. Press Enter at the end.

Then follow the part for your computer and skip the others.

Some blocks in this chapter are marked NOT TESTED. You can use them. The mark only means that the
automatic check of this book could not run them, because it cannot install software or use a Mac. In December
2026, the commands for WSL and Multipass were compared with the official instructions instead. The Docker
command near the end was not compared with anything official.

### Windows 10 or 11

Windows can run Linux through a feature called **WSL**, short for "Windows Subsystem for
Linux". It needs Windows 11, or Windows 10 version 2004 or later. To see which one you have, press
the Windows key and R together, type `winver` and press Enter.

1. Open the Start menu and type `PowerShell`. Right-click **Windows PowerShell** and choose **Run
   as administrator**. Windows asks whether you want to allow this. Choose **Yes**.
2. A blue or black window opens. Type this command and press Enter. It downloads Ubuntu, and that can take
   several minutes:

```console not-tested="it installs Linux on a Windows computer"
$ wsl --install -d Ubuntu-26.04
```

3. When the prompt appears again, the installation is finished. Restart your computer.
4. Open the Start menu, type `Ubuntu` and open it, unless it has already opened by itself.
5. Ubuntu asks for a user name and a password. They are new and belong only to Ubuntu. Use a
   short name in small letters.

Remember this password, because you will need it in step 2.

If the installation stops with error `0x80370102`, a setting called *virtualization* may be turned off
in your computer. Search for the name of your computer together with "enable
virtualization". The setting is usually in a menu that you can open while the computer starts.

### macOS

A Mac already understands a command called `gcc`. But it starts a different compiler, and some tools that
you will need later do not work well on newer Macs. So use a **virtual machine**: a program that behaves
like a second computer inside your own. Multipass is a free one, made by the people behind Ubuntu. It needs
macOS 14 or later. To see which one you have, open the Apple menu and choose **About This Mac**.

1. Download Multipass for macOS from
   [canonical.com/multipass](https://canonical.com/multipass/download/macos), open the file and
   follow the steps.
2. Press Command and Space, type `Terminal` and press Enter.
3. Type these commands, one at a time. The first one downloads Ubuntu and needs a few minutes.
   The sign `~` stands for your home folder, so `~/c-book` is the book folder that you have moved there.
   (In Documents or on the Desktop, macOS would not let Multipass see it.)

```console not-tested="it needs a Mac"
$ multipass launch 26.04 --name cbook --disk 15G --memory 2G
$ multipass mount ~/c-book cbook:/home/ubuntu/c-book
$ multipass shell cbook
```

The first command creates a virtual machine named `cbook`, which may use up to 15 gigabytes of your disk and
2 gigabytes of memory. The second one lets it see your book folder. The third one takes you inside, and
everything that you type from then on goes to Ubuntu. To leave it, type `exit`.

### Linux

You are ready. Open the program called Terminal and go on to step 2. The commands in this book
are for Ubuntu 26.04. Other versions of Ubuntu work too, but their GCC may be older or newer, so some
messages will have different words. If you use another Linux, such as Fedora, step 2 needs the command of
that system for installing software. Look up how to install `gcc`, `make`, `gdb`, `valgrind` and `python3` there.

## Step 2: Install the compiler [Core]

Now everybody is in the same place: an Ubuntu terminal. On Windows you often search the web for a program
and download it. On Ubuntu, a command called `apt` does this for you. It downloads software from Ubuntu's own
collection and installs it.

Type these two commands. The first one fetches the current list of software, and the second one
installs what you need:

```console not-tested="it installs software and asks for your password"
$ sudo apt update
$ sudo apt install build-essential gdb valgrind python3
```

`sudo` means "do this as the administrator", the user who may change everything on the computer.
Installing software changes the whole system, so Ubuntu may ask for your password first. On Windows, it is the
one that you have just chosen for Ubuntu. In Multipass, there is no question. When `apt` asks whether to
continue, type `y` and press Enter.

A lot of text runs through the window, and it takes a few minutes. You need not read it. If the last lines
contain no `Error`, and the prompt is back, it has worked.

| Name | What it brings |
|---|---|
| `build-essential` | GCC and the other basics for building C programs |
| `gdb` and `valgrind` | tools for finding mistakes, used from [Part 5](05-01-find-your-crash.md) on |
| `python3` | runs a small program of this book that checks your exercises |

Now ask GCC for its version. If it answers, it is installed:

```console varying-output
$ gcc --version
gcc (Ubuntu 15.2.0-16ubuntu1) 15.2.0
Copyright (C) 2025 Free Software Foundation, Inc.
This is free software; see the source for copying conditions.  There is NO
warranty; not even for MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.
```

The first line is the important one, and there the number at the end. This is version 15.2.0, or 15 for
short. Yours may be different. Any GCC from version 13 on is
fine for nearly all of this book, and chapters that need a newer one say so.

::: tip Only use sudo when you know why
You need `sudo` to install software. You do not need it to compile or run your own programs. If
a website tells you to paste a command that begins with `sudo`, find out first what it does.
:::

::: bug-story The tools that came with a stranger's code
In September 2015, dozens of popular iPhone apps turned out to contain hidden code. One of them was
WeChat, a messenger with hundreds of millions of users. The hidden code sent information about people's
devices to strangers, and the makers of the apps had not written it. How did it get in?

1. To make an iPhone app, you need Xcode, Apple's free programming tools. The download has a size of
   several gigabytes, and in China it was very slow to get it from Apple.
2. So somebody offered a copy of Xcode on a Chinese file-sharing site, where the download was fast. But
   this person had changed the copy.
3. Some programmers took the fast copy. It worked like the real one, so they noticed nothing.
4. Whenever they built an app, the changed tools quietly added the hidden code to it.
5. The programmers sent their apps to Apple's store, and people installed them.

The source code of these apps was clean. The tools that turned it into a program were not. So you have to
be able to trust your tools. That is why this book sends you to Ubuntu's own collection and to the
official websites, and nowhere else.
:::

## Step 3: Install the editor [Core]

This book uses **Visual Studio Code**, or VS Code for short. It is free and looks the same on
all three systems.

1. Download it from [code.visualstudio.com](https://code.visualstudio.com/). **On Windows and macOS,
   install it in your normal system**, not inside Ubuntu.
   - **Windows:** open the downloaded file and keep the suggested choices.
   - **macOS:** open the downloaded file and drag Visual Studio Code to the Applications folder.
   - **Ubuntu:** download the `.deb` file, which is the kind of file that `apt` can install. In the
     terminal, type `cd ~/Downloads` to go to the folder with the file (`~` stands for your home folder). Then
     type `sudo apt install ./code*.deb`. The `*` stands for the rest of the file's name.
2. Start it. Choose **File**, then **Open Folder**, and open the folder of this book, the one that contains
   `html`, `my-work` and `tools`. This step is important: the terminal will then start in this folder.
3. VS Code may ask whether you trust the authors of the files in this folder. It asks this about
   every new folder. If you say no, some features stay off.

**Only on Windows**, connect the editor to Ubuntu:

4. Click the **Extensions** symbol at the left edge (four small squares). Type `WSL` in the search
   field, click on the result from Microsoft, and then on **Install**. An extension adds a feature to the editor.
5. Press F1 (on some laptops Fn and F1 together). A line opens at the top. Type `WSL: Reopen Folder in WSL`
   there and press Enter. The first time takes a minute. Afterwards the bottom left corner shows `WSL`.

**Everyone:** choose **Terminal**, then **New Terminal**. A terminal opens in the lower part of the
window. On Windows and Linux it is already an Ubuntu terminal in the book folder. On a Mac, take
two more steps to get there:

```console not-tested="it needs a Mac"
$ multipass shell cbook
$ cd c-book
```

`cd` means "change directory", and *directory* is another word for folder. It tells the terminal
which folder to work in.

You now have the editor above and the terminal below, in one window. This is your workplace for
the rest of the book.

## Step 4: Write, compile, run [Core]

First make an empty file. At the left edge of VS Code, the **Explorer** lists the files and folders
of the book. (If you do not see it, choose **View**, then **Explorer**.)

1. Click an empty spot below the list, so that no folder is selected. (No empty spot? Click on a folder that is
   open, and it closes.)
2. Move the mouse over the list and click the **New File** symbol at the top of it, a sheet of paper with a `+`.
3. Type `my-work/01-02/hello.c` and press Enter. Each `/` means "and inside that".

So VS Code makes the folder `01-02` inside `my-work`, puts the file `hello.c` in it and opens it. The ending
`.c` matters: it tells both VS Code and GCC that this is C.

Now type this program. Only the text differs from the first one in the last chapter:

```c file=hello.c
#include <stdio.h>

int main(void)
{
    printf("Hello from my own computer!\n");
    return 0;
}
```

```output for=hello.c
Hello from my own computer!
```

The second block shows what you will see when it runs. You are three small steps away from that.

Now save it: press Ctrl+S, or Command+S on a Mac.

The terminal is still in the book folder. (Not sure? Type `ls` and press Enter. This lists what is in the
folder, and you should see `html`, `my-work` and `tools`. If not, open a new terminal in VS Code.) Take it to
the folder of your file:

```console not-tested="the folder exists only in your copy of the book"
$ cd my-work/01-02
```

This is the moment you have been working towards. Compile the file, and then run the program:

```console
$ gcc -std=c17 -Wall -Wextra -Wpedantic hello.c -o hello
$ ./hello
Hello from my own computer!
```

Look at what appeared after the first command: nothing. That is good news. GCC speaks only when
it has something to report. There are two kinds of reports. After an **error**, there is no program. After a
**warning**, there is one, but something in your code looks wrong. If you get one now, compare your code with
the program above, letter by letter. The chapter on [error messages](01-05-reading-error-messages.md) explains
more. The second command ran your program, and the program printed its text.

Now read the long command one piece at a time:

| Piece | Meaning |
|---|---|
| `gcc` | run the compiler |
| `-std=c17` | use the rules of C17, the version of C from 2017, as this book does |
| `-Wall -Wextra -Wpedantic` | warn me about anything that looks wrong |
| `hello.c` | the file to compile |
| `-o hello` | put the finished program in a file called `hello` |

The pieces that begin with `-` are **options**. They change how a command works. Use these
options every time. A plain `gcc hello.c` also compiles, but then the compiler sees some
mistakes and does not tell you. The `-o` is for "output", and the name after it is your choice.

You do not have to type all this again each time. Press the Up arrow key in the terminal, and
your earlier commands come back, one by one.

And why `./hello` and not `hello`? The dot means "this folder", and `/` means "and inside that". When you
type only a name, Linux looks for it only in the places where installed commands live, and your folder is not one of
them. `./hello` says exactly which program you mean: the one right here.

### The loop you will repeat

Now there are two files in your folder. `hello.c` is the source code, which you can read and
edit. `hello` is the program, which the computer can run. They are separate files, and that has
a consequence. Change the text in `hello.c` to `Hello again!` and save the file. Do not compile
it. What will `./hello` print?

```console continue setup="sed -i 's/Hello from my own computer!/Hello again!/' hello.c"
$ ./hello
Hello from my own computer!
```

It is still the old text. You changed the source code, but the program was made from the source
code as it was earlier. Compile again, and GCC makes a new program:

```console continue
$ gcc -std=c17 -Wall -Wextra -Wpedantic hello.c -o hello
$ ./hello
Hello again!
```

So every change goes round the same loop. After you have looked at the result, you start again at
the top:

```flow alt="Edit hello.c, save the file, compile it, which makes a new program hello, run the program. Then go back to editing."
Edit `hello.c` -> Save the file -> Compile: makes a new `hello` -> Run `./hello` -> Edit `hello.c`
```

```quiz
Q: You fix a spelling mistake in `hello.c`, save it, and run `./hello`. The old spelling is still there. Why?
- [ ] The fix was wrong :: The source code may be perfect. The question is whether the program was made from it.
- [ ] The terminal shows old output :: The terminal shows what the program prints now. It is the program that is old.
- [x] You did not compile after the change :: Yes. `hello` still holds what you compiled last time.
why: Compiling makes a program from the source code at that moment. Later changes do not reach it until you compile again.
```

## Check your exercises with the book's script [Core]

From now on, save your answers in the `my-work` folder of this book. Exercise 1 of this chapter
goes in `my-work/01-02/ex1.c`, exercise 2 in `my-work/01-02/ex2.c`, and so on.

The book has a small program, `try.py`, that compiles your answer, runs it and compares the output with the
expected output. It is a *script*: a program that runs without being compiled first. `python3` runs it. To
check exercise 1 while the terminal is in `my-work/01-02`, type:

```console not-tested="it needs your own answer"
$ python3 ../../tools/try.py 01-02 1
```

The long middle part says where the script lies. `..` means "the folder above this one". So read it from
left to right, beginning in `01-02`:

| Piece | leads to |
|---|---|
| `..` | `my-work` |
| `..` again | the book folder |
| `tools` | the folder `tools` in it |
| `try.py` | the script |

Your terminal stays in `01-02` all the time. The two numbers at the end are the chapter and the exercise.

The script says `PASSED` or `NOT YET`. With `NOT YET` it also shows what it expected and what your
program printed. It only reads your file. It never changes it.

You can also check your answers to the last chapter now. Save them as `my-work/01-01/ex1.c` and so on, and
type `python3 ../../tools/try.py 01-01 1`.

## Editors and IDEs [Core]

VS Code is a suggestion, not a rule. C source code is plain text, so any editor for plain text
can write it. People have strong opinions about this. The choice makes much less difference than
they say.

An **IDE**, or integrated development environment, is an editor with the compiler and other
tools built in. You press one button, and it compiles and runs your program.

| Kind | Examples | Good to know |
|---|---|---|
| editor with extensions | VS Code | starts small, and you add what you want |
| editor in the terminal | nano, Vim, Emacs | works on a distant computer without a mouse; Vim takes time to learn |
| IDE for programs on a PC | CLion, Visual Studio | much is prepared for you; Visual Studio uses Microsoft's own compiler by default |
| IDE from a chip maker | STM32CubeIDE, MPLAB X | made for that company's chips; common for firmware, the software inside devices |

This book asks you to type the commands yourself, for one reason. The button in an IDE runs the
same kind of commands, but hides them. If you know them, you can repair things when the button
fails, and you can work on any computer, with any IDE.

If you would like more help while you type, install the **C/C++** extension from Microsoft in VS
Code. It underlines some mistakes and suggests names. It is optional. When the extension and GCC
disagree, trust GCC, because GCC makes your program.

::: tip Write the code yourself
Extensions that write whole lines of code for you are useful later. Turn them off while you
learn. You cannot learn to write C by reading somebody else's suggestions.
:::

::: fun-fact A program called hello
Ubuntu's collection has a program named `hello`, made by the GNU project, which also makes GCC.
It prints a friendly greeting, and that is all. Its real job is to be an example: it shows programmers how
to prepare a program so that others can install it.
:::

## When it does not work [Core]

Nearly all trouble on the first day comes from three causes. In each one, your C code is fine.

::: mistake Leaving out the ./
```console match="command not found"
$ gcc -std=c17 -Wall -Wextra -Wpedantic hello.c -o hello
$ hello
bash: line 3: hello: command not found
```

**What you see:** this message, or a longer one. The important words are `command not found`. `bash` is the
name of the program that reads your commands in the terminal. Yours may leave out `line 3`. Ubuntu may even offer to install its own
program called `hello`, the one from the fun fact. That is not yours, so do not install it.

**Why:** Linux looked among the installed commands and did not find a `hello` there. It did not
look in your folder.

**Fixed:** type `./hello`.

**How to avoid it:** a program that you made yourself starts with `./`.
:::

::: mistake GCC does not find your file
```console
$ gcc -std=c17 -Wall -Wextra -Wpedantic helo.c -o hello
cc1: fatal error: helo.c: No such file or directory
compilation terminated.
```

**Why:** GCC looked for a file with exactly this name in the folder where the terminal is, and
there is none. Here the name is misspelt. Just as often the name is right, but the terminal is
in another folder. Ignore `cc1`, which is a part of GCC.

**Fixed:** ask for a list of the files in this folder. The command is `ls`, short for "list":

```console setup="rm -f ex*.c"
$ ls *.c
hello.c
```

The `*` stands for "anything", so this lists the files whose names end in `.c`. If your file is
not in the list, the terminal is in the wrong folder. Open a new terminal in VS Code. It starts in the book
folder, and from there `cd my-work/01-02` takes you to the right place. If your file is in the list, copy its
name exactly.

**How to avoid it:** Linux treats `Hello.c` and `hello.c` as two different names. Use small
letters and no spaces in all your file names.
:::

::: mistake Running the old program
**What you see:** you repaired the code, but the program behaves as before, or GCC reports a
mistake that you have already removed.

**Why:** one step of the loop is missing. If the *program* is old, you did not compile. If the
*message* is old, you did not save, so GCC read the old file. VS Code shows a dot on the tab of
a file with unsaved changes.

**Fixed:** save, compile, run, in that order.

**How to avoid it:** choose **File**, then **Auto Save** in VS Code. Then only compiling is left to
remember.
:::

Some shorter ones:

- **Typing the `$`.** You get a message such as `$: command not found`. The `$` is only the prompt.
- **`gcc: command not found`.** Either step 2 did not finish, or this terminal is not an Ubuntu
  terminal. On Windows, look for `WSL` in the bottom left corner of VS Code.
- **A file called `hello.c.txt`.** Some editors add `.txt`, and Windows may hide it. Rename the file.
- **A source file after `-o`,** as in `gcc ex1.c -o ex2.c`. GCC writes the finished program into
  `ex2.c`, and your code in that file is lost. If both names are the same, GCC refuses. After `-o`,
  give a name without `.c`.

::: wondering
**Can I break my computer with a wrong command?** Not with the commands in this chapter. A
mistyped `gcc` command gives an error message. Commands that delete files are different, and you
will meet them, with a warning, in the next chapter.

**How do I make the next file, `ex1.c`?** The same way as `hello.c`: with the New File symbol in the
Explorer. If the folder `01-02` is selected there, the new file goes into it, and you type only
`ex1.c`.

**Do I have to do steps 1 to 3 again tomorrow?** No. Open VS Code, open the book folder and open
a terminal. On a Mac, also type `multipass shell cbook` and `cd c-book`.

**Where are my files, in Windows or in Linux?** In your normal book folder, where Windows or macOS
can see them too. Only the terminal and its tools are in Linux.
:::

## WSL, virtual machine or container? [Deeper]

There are three common ways to have Linux beside another system.

A **virtual machine** imitates a whole computer, with its own memory and disk. WSL is also built
on a virtual machine, but Windows manages it for you, so it starts quickly and shares files.

A **container** is lighter. It is a closed-off box for programs, with its own files, that uses
the Linux already running underneath. Windows and macOS have no Linux underneath, so there a
container needs a small virtual machine as well. Programs such as Docker Desktop set one up.

If you have never used Docker, skip the rest of this section. If you already use it, you can work in a
container instead. Type this in the book folder:

```console not-tested="it needs Docker, and was not compared with the official instructions"
$ docker run -it --name cbook -v "$PWD":/c-book -w /c-book ubuntu:26.04
```

Inside it you are already the administrator, so leave out `sudo` in step 2. To come back another
day, type `docker start -ai cbook`.

## Other compilers on your own system [Deeper]

You can also compile C without Linux.

- **macOS:** `xcode-select --install` installs Apple's tools. The command `gcc` then runs
  **Clang**, a different C compiler. Clang is very good, and most of Parts 1 to 10 would work.
  Its messages have other words.
- **Windows:** MSYS2 offers a version of GCC that makes Windows programs. Visual Studio brings Microsoft's
  own compiler, whose options look different: `/W4` instead of `-Wall`, for example.

A program that GCC makes inside Linux runs only in Linux. You cannot double-click `hello` in Windows. For a
Windows program, you would compile the same source code again, with a compiler for Windows.

The language is the same everywhere. What differs is the messages, the tools for finding
mistakes, and everything that talks to the operating system, such as Part 15. So use Linux for
this book, and try the others when you are curious. [The story of
C](01-08-the-story-of-c.md) compares the compilers.

One difference remains, even in a virtual machine. The processor is the part of a computer that carries out
the program. There are several families of processors, and each understands its own instructions. Newer Macs have one of the family called Arm, and most PCs
have one of the family called x86-64. The outputs in this book were recorded on x86-64. Where the
processor matters, for example when you look at its instructions, the chapter will say so.

## Exercises [Core]

Save each answer in `my-work/01-02/`, compile it yourself, run it, and then use the script.

::: exercise 1 Predict, then change
Save this program as `my-work/01-02/ex1.c`. Compile it with `-o ex1` and run it with `./ex1`.

```c file=ex1-start.c
#include <stdio.h>

int main(void)
{
    printf("Version 1\n");
    return 0;
}
```

```output for=ex1-start.c
Version 1
```

Now change the 1 to a 2 and save, but do not compile. Predict what `./ex1` prints. Try it. Then do
what is needed to see `Version 2`.

::: hint
Which file did you change, and which file does `./ex1` run?
:::

::: hint
Go once round the loop: edit, save, compile, run. You have done the first two.
:::

::: solution
```c file=ex1.c
#include <stdio.h>

int main(void)
{
    printf("Version 2\n");
    return 0;
}
```

```output for=ex1.c
Version 2
```

Before you compiled, `./ex1` still printed `Version 1`. The change was in `ex1.c`, but the
program `ex1` was the old one.
:::
:::

::: exercise 2 Complete the status report
This program should print three lines: `Editor: ready`, `Compiler: ready` and
`Terminal: ready`. Save it as `ex2.c` and complete it. Then write the whole compile command
yourself, without looking.

```c file=ex2-starter.c starter
#include <stdio.h>

int main(void)
{
    printf("Editor: ready\n");

    return 0;
}
```

::: hint
Add two statements on the empty line.
:::

::: hint
The command has these pieces, in this order: `gcc`, the option for C17, the three options that begin with
`-W`, the source file, and `-o` with a name for the program.
:::

::: solution
```c file=ex2.c
#include <stdio.h>

int main(void)
{
    printf("Editor: ready\n");
    printf("Compiler: ready\n");
    printf("Terminal: ready\n");
    return 0;
}
```

```output for=ex2.c
Editor: ready
Compiler: ready
Terminal: ready
```

The command is `gcc -std=c17 -Wall -Wextra -Wpedantic ex2.c -o ex2`, and then `./ex2`.
:::
:::

::: exercise 3 Repair the program
This program should print `Setup finished.` and `Time for a break.` on two lines. Save it as
`ex3.c`. It has two mistakes. Let GCC help you to find the first one.

```c file=ex3-starter.c starter
int main(void)
{
    printf("Setup finished.");
    printf("Time for a break.\n");
    return 0;
}
```

::: hint
GCC complains about `printf`, although the name is spelt correctly. What makes `printf` available?
:::

::: hint
Compare the first line with the first line of any other program in this chapter. When it
compiles, look at the output for the second mistake.
:::

::: solution
```c file=ex3.c
#include <stdio.h>

int main(void)
{
    printf("Setup finished.\n");
    printf("Time for a break.\n");
    return 0;
}
```

```output for=ex3.c
Setup finished.
Time for a break.
```

The line `#include <stdio.h>` was missing, and so was the `\n` after `Setup finished.`
:::
:::

::: exercise 4 From an empty file
Make a new, empty file, `my-work/01-02/ex4.c`. Without looking back, write a program that prints:

- `I wrote this myself.`
- `Nobody gave me the first line.`

Then compile it and run it, also without looking.

::: hint
Begin with the parts that every program has: the `#include` line, `main` and its braces.
:::

::: hint
If GCC says that there is no such file, check that you saved it, and use `ls` to see its name.
:::

::: solution
```c file=ex4.c
#include <stdio.h>

int main(void)
{
    printf("I wrote this myself.\n");
    printf("Nobody gave me the first line.\n");
    return 0;
}
```

```output for=ex4.c
I wrote this myself.
Nobody gave me the first line.
```
:::
:::

::: challenge 5 A note to yourself
Write a program that prints this note, with the quotes and the backslashes. It uses what you
learned about escape sequences in the last chapter.

```
Edit, "save", compile, run.
Windows writes: C:\book\new
Linux writes:   /home/me/book
```

::: hint
Which characters in the text have a special job between quotes? There are two kinds.
:::

::: hint
Write `\"` for each quote and `\\` for each backslash. The `/` is an ordinary character.
:::

::: solution
```c file=ex5.c
#include <stdio.h>

int main(void)
{
    printf("Edit, \"save\", compile, run.\n");
    printf("Windows writes: C:\\book\\new\n");
    printf("Linux writes:   /home/me/book\n");
    return 0;
}
```

```output for=ex5.c
Edit, "save", compile, run.
Windows writes: C:\book\new
Linux writes:   /home/me/book
```

With single backslashes the program would still compile, but `\b` and `\n` are escape sequences.
The `\n` in `\new` would begin a new line in the middle of the text.
:::
:::

## Quiz [Core]

```quiz
Q: GCC prints nothing at all after you compile. What does that mean?
- [x] GCC had nothing to report, and the program is ready to run :: Yes. No message is the good case.
- [ ] The program printed nothing :: The program has not run yet. Compiling and running are separate commands.
- [ ] GCC did not find your file :: Then it would say "No such file or directory".
why: Many commands are silent when all is well. Run the program with `./` and its name to see its output.

Q: In `gcc -std=c17 -Wall -Wextra -Wpedantic game.c -o play`, how do you run the result?
- [ ] `./game` :: The source file is called `game.c`, but the name of the program is what stands after `-o`.
- [ ] `./game.c` :: That is the source code. It is text for people and for the compiler.
- [x] `./play` :: Right. `-o play` named the program.
why: The name after `-o` is the name of the program, and `./` says that it is in this folder.

Q: The terminal says `game: command not found`, but the file `game` is in your folder. What do you type?
- [ ] `sudo game` :: That asks for administrator rights. They do not help to find the file.
- [x] `./game` :: Yes. The dot names this folder.
- [ ] `gcc game` :: GCC would try to use a finished program as its input.
why: For a bare name, Linux looks only where installed commands live.

Q: Why does this book make you type the three `-W` options?
- [x] They make GCC tell you about code that looks wrong :: Yes. Without them it stays silent about many problems.
- [ ] They make the program faster :: They do not change how fast the program is. They only affect the messages.
- [ ] GCC refuses to compile without them :: It compiles without them, and that is why people forget them.
why: Warnings are free help. Later chapters show serious mistakes that only a warning reveals.
```

## Summary [Core]

::: summary
- You need an editor, a compiler and a terminal. The compiler works on the saved file.
- This book uses GCC on Ubuntu Linux: through WSL on Windows, and in a virtual machine on macOS.
- Every change goes round the loop: edit, save, compile, run.
- The source file and the program are two files. A program does not change until you compile.
- When GCC says nothing, it has nothing to complain about.

| To do this | Type this |
|---|---|
| go to a folder | `cd my-work/01-02` |
| list the C files in it | `ls *.c` |
| compile `hello.c` | `gcc -std=c17 -Wall -Wextra -Wpedantic hello.c -o hello` |
| run the program | `./hello` |
| get an earlier command back | the Up arrow key |
| check exercise 1 | `python3 ../../tools/try.py 01-02 1` |
:::

Your computer can now build C programs, and you know what each part of it is for. In the next
chapter you will get comfortable in the terminal, so that you always know where you are and what
is there.
