# The C Book

Learn C from your very first program to the software inside a device.
Free, for people who have never written a line of code.

### [Read it online →](https://shabharishsj.github.io/c-book/)

![A page of the book about memory, with a coloured diagram of the stack and the heap](docs/images/memory.png)

## What you get

- **270 short chapters**, each one building only on what came before
- **Programs you can copy and run**, always with their real output
- **Code in slow motion**, diagrams, quizzes, and exercises with hints and solutions
- **True stories** about famous bugs
- **One project that grows with you:** a thermostat, from a few lines to firmware with tasks

You need nothing but a browser to read. To run the programs, you need a C compiler.
[Chapter 2](https://shabharishsj.github.io/c-book/01-02-set-up-your-computer.html) shows how to get one on
Windows, Mac or Linux.

<details>
<summary>More pictures</summary>

![A first C program with the commands to run it and its output](docs/images/first-program.png)
![A program with one line highlighted, and buttons to go to the next step](docs/images/step-through.png)
![The story of a bug in Steam, with a table that shows which command ran](docs/images/real-bug.png)
![A quiz question with three answers](docs/images/quiz.png)

</details>

## What's inside

| Parts | Topics |
|---|---|
| 1 to 4 | First steps, variables, decisions, loops, functions |
| 5 to 8 | Arrays, strings, pointers, memory, your own types |
| 9 to 12 | Larger programs, the standard library, build tools, debugging and testing |
| 13 to 15 | Advanced C, data structures, Linux system programming |
| 16 to 19 | Microcontrollers, drivers, interrupts, real-time firmware |
| 20 and 21 | Good practice, and a complete device as the final project |
| Appendices | Glossary, tables and cheat sheets |

You don't have to read all of it. On the start page, choose the **first read** or the **firmware** route.

## Read it offline

Click **Code**, then **Download ZIP**. Unzip it, and open `html/index.html`. No installation, no account.
Your progress is saved only in your own browser.

## Can you trust it?

A script runs the programs with a real compiler and compares what they print with the book. The few things
that could not be run are marked NOT TESTED. The text is written with the help of AI, and the true stories
are based on public sources. Mistakes can still slip through.

Found one, or something you didn't understand?
[Open an issue](https://github.com/shabharishsj/c-book/issues) and name the chapter.

## In this repository

| Folder | Contents |
|---|---|
| `content/` | the text of the book, the only place to edit |
| `html/` | the finished website, made from `content/` |
| `code/` | the C programs of each chapter, made from `content/` |
| `my-work/` | a place for your own solutions |
| `tools/`, `ui-kit/` | the scripts and the design |

Want to change something? Read [AGENTS.md](AGENTS.md) first.
