# How the build works

This program consists of two files. You type `gcc main.c square.c -o squares`, and after the blink of an eye, there is a finished program:

```c file=main.c with="square.c"
#include <stdio.h>

#define LIMIT 3

int square(int x);

int main(void)
{
    /* the first few squares */
    for (int i = 1; i <= LIMIT; i++) {
        printf("%d ", square(i));
    }
    printf("\n");
    return 0;
}
```

```c file=square.c part
int square(int x)
{
    return x * x;
}
```

```output for=main.c
1 4 9
```

But what has really happened? With the option `-v`, GCC says which other programs it has called, in many long lines. Here, `grep` and `tr` pick out only the names of these programs. (You need not remember this command.)

```console
$ gcc -std=c17 -v main.c square.c -o squares 2>&1 | grep -oE '(cc1|as|collect2) -' | tr -d ' -'
cc1
as
cc1
as
collect2
```

Five calls of three different programs! `cc1` is the actual compiler, and it also contains the preprocessor. `as` is the assembler. Both were called twice, once for each `.c` file. At the end, `collect2` calls the linker, a program with the name `ld`. `gcc` itself translates nothing at all. It is only the boss, who passes on the work.

In this chapter, you do the work of the boss by hand, step by step, and look at the file after each one.

::: goals
- Name the four steps from the source text to the program, and carry out each one by itself
- Say what is in `.i`, `.s`, `.o` and the finished program
- Know why each `.c` file is translated by itself
- Recognise from a message whether the compiler, the linker or the running program has a problem
:::

## The whole way [Core]

```flow alt="main.c goes through the preprocessor to main.i, through the compiler to main.s, and through the assembler to main.o. square.c goes the same way to square.o. The linker makes the program out of both and the library. The loader puts it into memory, and it runs."
`main.c`, your text -> The preprocessor makes `main.i` -> The compiler makes `main.s` -> The assembler makes `main.o` -> The linker puts everything together: the program `squares` -> The loader puts it into memory -> The program runs [good]
`square.c`: the same three steps make `square.o` -> The linker puts everything together: the program `squares`
The C library, ready-made -> The linker puts everything together: the program `squares`
```

| Step | Option that stops after it | Result |
|---|---|---|
| preprocess | `-E` | `.i`, C without `#` commands |
| compile | `-S` | `.s`, assembly |
| assemble | `-c` | `.o`, machine code with gaps |
| link | none | the program |

## Step 1: the preprocessor [Core]

The preprocessor works only with *text*. It knows nothing about C. It removes the comments, and it carries out all lines that begin with `#`:

- `#include <stdio.h>`: put the text of this file here.
- `#define LIMIT 3`: from now on, write `3` in place of `LIMIT`. Such a name is called a **macro**.
- `#if` and its relatives: leave out this part, or not. (See [Conditional compilation](09-12-conditional-compilation.md).)

```console continue
$ gcc -std=c17 -E main.c -o main.i
$ wc -l main.c main.i
   15 main.c
  572 main.i
  587 total
$ tail -n 13 main.i

# 5 "main.c"
int square(int x);

int main(void)
{

    for (int i = 1; i <= 3; i++) {
        printf("%d ", square(i));
    }
    printf("\n");
    return 0;
}
```

(`wc -l` counts the lines, and `tail -n 13` shows the last 13.) From 15 lines, several hundred have become. Nearly all of them come from `stdio.h` and the files that it includes. At the end is your own code. `LIMIT` has disappeared, and there is a 3. The compiler will never find out that there was ever a name. (The lines with `#` and a number tell the compiler which file and which line this comes from, so that its messages name the right place.)

If you ever do not understand a message in connection with `#define`, look into this file. There you see what the compiler really gets.

## Step 2: the compiler [Core]

The compiler takes the text that the preprocessor has made, and writes assembly. (If you give `gcc -S` a `.c` file, as here, it calls the preprocessor first.) You know its inner life from [the last](09-01-how-a-compiler-works.md) [two chapters](09-02-what-the-optimiser-may-do.md).

```console continue
$ gcc -std=c17 -O1 -S -masm=intel -fno-asynchronous-unwind-tables square.c
$ grep -A4 '^square:' square.s
square:
	endbr64
	imul	edi, edi
	mov	eax, edi
	ret
```

One thing is decisive for everything that follows: the compiler only ever sees *one* `.i` file, and never the others. Such a file, with everything that was included, is called a **translation unit**. When the compiler translates `main.c`, it does not know whether `square` exists anywhere at all. It only knows the prototype: "there is such a function, it takes an `int` and returns an `int`." It believes this.

## Step 3: the assembler [Core]

The assembler turns each line of assembly into machine code. The result is an **object file**, `.o`:

```console continue
$ gcc -c square.s
$ gcc -std=c17 -c main.c
$ file main.o
main.o: ELF 64-bit LSB relocatable, x86-64, version 1 (SYSV), not stripped
$ ls main.o square.o
main.o	square.o
```

`square.o` was made from the assembly of the last step. For `main.o`, we have started from the `.c` file. That is allowed as well: `-c` means "do everything up to the object file, and then stop", no matter where you begin.

(`file` says what kind of file something is. *ELF* is the format for programs and object files on Linux. The important word is *relocatable*: its parts have no fixed addresses yet.)

There is real machine code in it, for your processor. But it cannot run yet. For one thing, it does not contain any `printf`. For another, there are gaps in it. In `main.o`, there is a call of `square`, but at which address? The assembler does not know it. So it puts in zeros, and writes a note: "Put in the address of `square` here."

## Step 4: the linker [Core]

The linker gets all object files, and makes *one* program out of them. It has two jobs:

1. **Find a place for everything.** It puts the machine code of all files one behind the other, and then also the data. Now it is clear at which address each function lies.
2. **Fill the gaps.** It goes through all the notes and puts in the right addresses.

```console continue
$ gcc main.o square.o -o squares
$ ./squares
1 4 9 
$ file squares | cut -d, -f1-4
squares: ELF 64-bit LSB pie executable, x86-64, version 1 (SYSV), dynamically linked
```

This file is an *executable*, so a finished program. And it says "dynamically linked". The C library with `printf` is a special case: it is *not* copied into your program. The linker looks into it, sees that there is a `printf`, and writes down in your program: "I need the C library." So this one gap stays open until the program is started. Then the **loader** brings the library into memory and fills in the address. More about it comes in [Loading a program](09-05-loading-a-program.md).

::: mental-model A magazine
A magazine is created by several authors. Everybody writes an article by themselves, without having seen the others. In one of them is written: "for more, see the article about lighthouses on page ___". The author knows that there will be such an article, but not on which page.

Only the layout puts all articles one behind the other. Then the pages are fixed, and all the blanks can be filled in. If the article about lighthouses is missing, it is noticed here, and not earlier. And if there are two of them, too.

The authors are the compiler, article by article. The layout is the linker.

**Where this breaks down:** in a magazine, an editor would also notice if the article is not about lighthouses, but about lightning. The linker compares only the *names*, and never the content.
:::

```quiz
Q: The compiler translates `main.c`. What does it know about `square` in `square.c`?
- [ ] Everything, because both are in the same command :: Each file is translated in a run of its own.
- [x] Only what is in the prototype in `main.c` :: Yes. Whether the function exists is noticed by the linker.
- [ ] Nothing, and that is why it reports an error :: With a prototype, everything is all right for it.
why: One translation unit at a time.
```

## Why so complicated? [Core]

Why does the compiler not simply read everything at once? For three reasons:

- **Time.** A large program has thousands of files. If you change one, only this one has to be translated again, and then everything is linked. This takes seconds in place of an hour.
- **Libraries.** The authors of the C library have translated their files long ago. You need only the finished machine code and the header files, and not their source text.
- **Languages.** The linker does not care where an object file comes from. So C, C++, assembly, Fortran and Rust can be in the same program.

Try the first one. (The command with `sed` changes the file `square.c`: it replaces `x * x` by `x * x * x`. You can do the same in your editor.)

```console continue
$ sed -i 's/x \* x;/x * x * x;/' square.c
$ gcc -std=c17 -c square.c
$ gcc main.o square.o -o squares
$ ./squares
1 8 27 
```

`main.c` was not translated again. Its old object file still fits, because nothing has changed in the *prototype*.

## Three kinds of errors [Core]

Now you can put every message in the right place. This saves a lot of time, because you look for each kind in a different way.

**1. The compiler complains.** (The first command here is the `printf` of the terminal. It only writes a small file with a mistake in it.) The message names a file and a line of your source code:

```console continue
$ printf 'int main(void)\n{\n    return 5\n}\n' > broken.c
$ gcc -std=c17 broken.c
broken.c: In function ‘main’:
broken.c:3:13: error: expected ‘;’ before ‘}’ token
    3 |     return 5
      |             ^
      |             ;
    4 | }
      | ~            
```

Something is wrong in this one file. Look there.

**2. The linker complains.** The message contains `ld`, names `.o` files, and speaks about the names of functions. (A number such as `.text+0x1b` is a place in the machine code. You need not look at it.)

```console continue
$ gcc main.o -o squares
/usr/bin/x86_64-linux-gnu-ld.bfd: main.o: in function `main':
main.c:(.text+0x1b): undefined reference to `square'
collect2: error: ld returned 1 exit status
```

All files are correct C. But a promise was not kept: somebody uses `square`, and nobody has delivered it. Do not look for a mistake in the *line*, but for a missing *file* in the command, a missing library, or a name with a spelling mistake.

**3. The program has a problem while running.** `Segmentation fault`, `Floating point exception`, or simply a wrong result:

```console continue varying-output
$ printf 'int main(int argc, char *argv[])\n{\n    (void)argv;\n    return 7 / (argc - 1);\n}\n' > crash.c
$ gcc -std=c17 crash.c -o crash
$ ./crash; echo "exit status $?"
bash: line 45: 167996 Floating point exception   ./crash
exit status 136
```

Compiler and linker were satisfied. The mistake depends on values: without any arguments, `argc` is 1, so the program divides by 0. (The message says "floating point" for historical reasons, also for whole numbers. And 136 is the exit status that the terminal shows for this kind of crash.) Now the debugger and the sanitizers are what you need.

| The message contains | It comes from | Look for |
|---|---|---|
| `file.c:12:5: error:` | compiler | a mistake in this line or in front of it |
| `No such file or directory` with `#include` | preprocessor | a spelling mistake in the name of the file, or a library that is not installed |
| `undefined reference to` | linker | a missing `.c` or `.o` file, a missing library, or a spelling mistake |
| `multiple definition of` | linker | the same function in two files |
| `error while loading shared libraries` | loader | a library that the program needs, and that is not installed |
| `Segmentation fault` | the running program | a wrong address |

::: in-firmware One more step
On a small chip, there is no loader and no operating system. So the linker needs a plan there that says: the program goes to address 0x08000000, where the memory lies that keeps its content without power, and the variables to 0x20000000. This plan is called a *linker script*. And after linking comes a fifth step: the finished file is copied into the chip through a cable. All the steps before it are exactly the ones you now know. See [Linker scripts](16-09-linker-scripts.md).
:::

## Mistakes everyone makes [Core]

::: mistake Including a .c file
Somebody gets "undefined reference to `square`", and finds a solution that works:

```c part
#include "square.c"
```

**What you see:** it works. Until a second file does the same. Then the linker reports `multiple definition of 'square'`.

**Why:** `#include` copies the text. So the function is in *both* translation units, and so in both object files.

**Fixed:** put the prototype at the top (better: into a header file of your own, see [Header files](09-07-header-files.md)), and add `square.c` to the command: `gcc main.c square.c`.

**How to avoid it:** only `.h` files are included. `.c` files are *translated*.
:::

::: mistake Searching in the source text for an error of the linker
```console continue
$ printf '#include <math.h>\n#include <stdio.h>\n\nint main(int argc, char *argv[])\n{\n    (void)argv;\n    printf("%%f\\n", cbrt(argc * 27.0));\n    return 0;\n}\n' > root.c
$ gcc -std=c17 root.c -o root
/usr/bin/x86_64-linux-gnu-ld.bfd: /tmp/ccSyjQev.o: in function `main':
root.c:(.text+0x33): undefined reference to `cbrt'
collect2: error: ld returned 1 exit status
$ gcc -std=c17 root.c -o root -lm && ./root
3.000000
```

**What you see:** "undefined reference to `cbrt`" (this function calculates the cube root), although `#include <math.h>` is there.

**Why:** the header file contains only the *prototype*. It satisfies the compiler. The machine code is in a library. The normal C library, with `printf`, is always searched. But the mathematical functions are in a separate one with the name `libm`, and this one you have to name: `-lm`, so `-l` and the name without `lib`.

(Why is `argc` in the program? With a fixed number, `cbrt(27.0)`, GCC would calculate the result itself and need no library.)

**Fixed:** `gcc root.c -o root -lm`

**How to avoid it:** ask yourself first who is speaking. If it is `ld`, no `#include` will help.
:::

Some shorter ones:

- **`gcc main.c main.h`.** Header files are not named in the command. They come in with `#include`. If you name one, GCC makes a strange file with the ending `.gch` out of it, which can cause confusion later.
- **Forgetting to translate again.** You change `square.c`, but link the old `square.o`. Then your correction seems to have no effect. The tool `make`, in [Part 11](11-05-make-basics.md), notices which files have changed, and does it for you.
- **`-lm` at the beginning of the command.** The linker goes through the command from left to right. When it comes to a library, it looks only for the names that are missing *at this moment*. So libraries come *after* the files that need them.
- **`-o main.c`.** `-o` names the *result*. This overwrites your source text.

::: wondering
**Where do the intermediate files go when I translate normally?** Into the folder `/tmp`, with strange names, and they are deleted afterwards. With `-save-temps`, GCC leaves them lying in your folder.

**Can one look at an .o file?** Not as text. But `objdump -d` shows the machine code, and `nm` the names in it. This is the topic of [the next chapter](09-04-symbols-and-linking.md).

**Is there a file in which `printf` is written in C?** Yes, the source code of the GNU C library is open. It is a few thousand lines long for `printf` and its relatives.
:::

::: tip Stop at the right place
If something is strange, stop the chain where you suspect the problem. With macros: `-E`. With the question "what does the compiler make of it?": `-S`. With "is the function in there at all?": `-c` and then `nm`. You look at a real file, and need not guess.
:::

::: bug-story The perfect hiding place
In 1983, Ken Thompson received the Turing Award, the most important prize in computer science, together with Dennis Ritchie, for Unix. In his speech, he wanted to show how far trust in a program can go. For that, he told of an experiment.

He had changed the C compiler. If it recognised that it was just translating the program for logging in to Unix, it secretly built in a second password. Everybody could read the source text of the login program: it was clean. But anybody who read the source text of the *compiler* would have noticed this first trick.

So came the second trick. The C compiler is itself a C program, and each new version is translated by the old one. The changed compiler also recognised when it was translating *a compiler*, and then it built both tricks into the new one. After that, he deleted them from the source text. From now on, everything was clean, everywhere. And yet, every new compiler contained the trap, because it had been translated by the old one.

His conclusion: you can trust a program only as much as the people who made it, and its tools as well. In 2023, he gave the original code to the programmer Russ Cox, who published it with explanations. It is surprisingly short.
:::

## The translation phases [Deeper]

The standard divides the work more finely. There are eight phases, and the first four are what one calls the preprocessor:

1. The characters of the file are read in.
2. Lines that end with a **backslash** are joined with the next one. That is why a macro can go over several lines.
3. The text is cut into tokens, and each comment is replaced with *one* space.
4. The commands with `#` are carried out, and macros are replaced. Included files go through the phases 1 to 4 themselves.
5. Escape sequences such as `\n` become characters.
6. String literals that stand next to each other are joined.
7. The actual compiling.
8. Linking.

The order explains a few curious things. Phase 2 comes before phase 3, so this comment swallows the next line:

```c file=swallowed.c broken
#include <stdio.h>

int main(void)
{
    int files = 1;

    // the files are in C:\data\
    files = 2;
    printf("%d\n", files);
    return 0;
}
```

```output for=swallowed.c
1
```

```output for=swallowed.c tool=compiler lines=1-3
swallowed.c: In function ‘main’:
swallowed.c:7:5: warning: multi-line comment [-Wcomment]
    7 |     // the files are in C:\data\
[...]
```

The backslash at the end of the line glues the next line to the comment. And phase 6 explains why you can write long texts like this: `"first part " "second part"`.

## The exact rules [Expert]

- A translation unit is a source file together with everything that was included, minus what was left out with `#if`.
- The standard knows neither object files nor a linker as a program. It only says that in phase 8, the names that one file uses are connected with their definitions in others.
- If something is used that is defined nowhere, or if two files define a function or variable with the same name (without `static`), then the behaviour is undefined according to the standard. Nearly all linkers report it. But if two files contradict each other in the *type* of a function, normally nobody reports it.
- `gcc` decides by the file extension: `.c` is C before the preprocessor, `.i` after it, `.s` assembly, and `.S` assembly that still goes through the preprocessor.
- `#include` with quotation marks searches first in the folder of the including file, and with angle brackets only in the folders of the system and those that one names with the option `-I`.

## Exercises [Core]

Save your answers in `my-work/09-03/`, and check them from there with
`python3 ../../tools/try.py 09-03 1`.

::: exercise 1 Predict, then change
What does this program print? Do the work of the preprocessor on paper: write down the two lines with `area` and with `printf` as the compiler sees them. (Texts in quotes that stand next to each other are joined into one.)

```c file=ex1-start.c
#include <stdio.h>

#define SIZE 2 + 3
#define GREETING "Hello" " " "there"

int main(void)
{
    int area = SIZE * SIZE;

    printf("%s %d\n", GREETING, area);
    return 0;
}
```

```output for=ex1-start.c predict
Hello there 11
```

Then check with `gcc -E`. Save the program as `ex1.c`, and change only the line `#define SIZE`, so that the area is 25. The `2 + 3` should stay.

::: hint
The preprocessor does not calculate. It puts in text.
:::

::: hint
`2 + 3 * 2 + 3`. Round brackets may be part of the text that is put in.
:::

::: solution
```c file=ex1.c
#include <stdio.h>

#define SIZE (2 + 3)
#define GREETING "Hello" " " "there"

int main(void)
{
    int area = SIZE * SIZE;

    printf("%s %d\n", GREETING, area);
    return 0;
}
```

```output for=ex1.c
Hello there 25
```

This is the best-known trap with macros. You will meet it again in [Macros](09-10-macros.md).
:::
:::

::: exercise 2 Complete phase 2
Complete the function that joins lines: each backslash that stands directly in front of a newline disappears together with it. All other characters stay. It works on the text itself (in place). Save the program as `ex2.c`.

```c file=ex2-starter.c starter
#include <assert.h>
#include <stdio.h>
#include <string.h>

static void join_lines(char *text)
{
    /* your code here */
}

static void test(const char *before, const char *after)
{
    char text[64] = "";

    assert(strlen(before) < sizeof text);
    strcpy(text, before);
    join_lines(text);
    assert(strcmp(text, after) == 0);
}

int main(void)
{
    test("abc", "abc");
    test("ab\\\ncd", "abcd");
    test("a\\b\nc", "a\\b\nc");
    test("x\\\n\\\ny\\", "xy\\");
    test("", "");
    printf("All tests passed.\n");
    return 0;
}
```

::: hint
Two pointers into the same text: one reads, and one writes. The one that writes is never in front of the other.
:::

::: hint
`if (read[0] == '\\' && read[1] == '\n') read += 2; else *write++ = *read++;` And in the end, the end mark.
:::

::: solution
```c file=ex2.c
#include <assert.h>
#include <stdio.h>
#include <string.h>

static void join_lines(char *text)
{
    const char *read = text;
    char *write = text;

    while (*read != '\0') {
        if (read[0] == '\\' && read[1] == '\n') {
            read += 2;
        } else {
            *write = *read;
            write++;
            read++;
        }
    }
    *write = '\0';
}

static void test(const char *before, const char *after)
{
    char text[64] = "";

    assert(strlen(before) < sizeof text);
    strcpy(text, before);
    join_lines(text);
    assert(strcmp(text, after) == 0);
}

int main(void)
{
    test("abc", "abc");
    test("ab\\\ncd", "abcd");
    test("a\\b\nc", "a\\b\nc");
    test("x\\\n\\\ny\\", "xy\\");
    test("", "");
    printf("All tests passed.\n");
    return 0;
}
```

```output for=ex2.c
All tests passed.
```

`read[1]` is always allowed: if `read[0]` is not the end mark, there is at least one more character.
:::
:::

::: exercise 3 Repair the two files
This program consists of two files. It should print `sum 10, largest 4`. There are three mistakes: one that the compiler reports, and two that the linker reports. Make a folder `my-work/09-03/ex3/` with both files in it.

```c file=ex3-starter.c starter with="ex3-list-starter.c"
#include <stdio.h>

int sum(const int *list, int count);
int largest(const int *list, int count);

int main(void)
{
    const int list[] = {1, 2, 3, 4};

    printf("sum %d, largest %d\n", sum(list, 4), largest(list, 4));
    return 0;
}

int sum(const int *list, int count)
{
    int total = 0;

    for (int i = 0; i < count; i++) {
        total += list[i];
    }
    return total;
}
```

```c file=ex3-list-starter.c part
int sum(const int *list, int count)
{
    int total = 0;

    for (int i = 0; i < count; i++) {
        total += list[i];
    }
    return total
}

int Largest(const int *list, int count)
{
    int best = list[0];

    for (int i = 1; i < count; i++) {
        if (list[i] > best) {
            best = list[i];
        }
    }
    return best;
}
```

Call the first one `main.c` and the second one `list.c`, and translate them with `gcc -std=c17 -Wall -Wextra main.c list.c -o ex3`.

::: hint
First the compiler. As long as it finds errors, the linker is not even called.
:::

::: hint
"multiple definition" says which function is there twice. "undefined reference" says which name is not there at all. Capital letters count.
:::

::: solution
`main.c`:

```c file=ex3.c with="ex3-list.c"
#include <stdio.h>

int sum(const int *list, int count);
int largest(const int *list, int count);

int main(void)
{
    const int list[] = {1, 2, 3, 4};

    printf("sum %d, largest %d\n", sum(list, 4), largest(list, 4));
    return 0;
}
```

`list.c`:

```c file=ex3-list.c part
int sum(const int *list, int count)
{
    int total = 0;

    for (int i = 0; i < count; i++) {
        total += list[i];
    }
    return total;
}

int largest(const int *list, int count)
{
    int best = list[0];

    for (int i = 1; i < count; i++) {
        if (list[i] > best) {
            best = list[i];
        }
    }
    return best;
}
```

```output for=ex3.c
sum 10, largest 4
```
:::
:::

::: exercise 4 From an empty file
Write a program `ex4.c` that removes comments: it copies its input to the output, and replaces each comment, `/* ... */` as well as `// ...`, with *one* space. In string literals and character constants, nothing may be changed.

For the input

```
int a; /* one */ int b; // two
char *s = "/* no */ // comment";
int c = a / b;
char q = '"'; /* over
two lines */ int d;
```

the output is

```
int a;   int b;  
char *s = "/* no */ // comment";
int c = a / b;
char q = '"';   int d;
```

::: hint
Read character by character, and remember with an `enum` where you are: in the code, in a line comment, in a block comment, in a string, or in a character constant.
:::

::: hint
In a string, a backslash means that the next character does not count. For `/`, look at the next character. If it is neither `*` nor `/`, put it back with `ungetc(c, stdin)`: the next `getchar` delivers it again.
:::

::: solution
```c file=ex4.c input="int a; /* one */ int b; // two\nchar *s = \"/* no */ // comment\";\nint c = a / b;\n"
#include <stdio.h>

enum state { STATE_CODE, STATE_LINE, STATE_BLOCK, STATE_STRING, STATE_CHAR };

/* In a string or a character constant: copies, and returns the next state. */
static enum state copy_quoted(int c, enum state state)
{
    int end = state == STATE_STRING ? '"' : '\'';

    putchar(c);
    if (c == '\\') {
        int next = getchar();

        if (next != EOF) {
            putchar(next);
        }
        return state;
    }
    return c == end || c == '\n' ? STATE_CODE : state;
}

static enum state copy_code(int c)
{
    if (c == '/') {
        int next = getchar();

        if (next == '/' || next == '*') {
            putchar(' ');
            return next == '/' ? STATE_LINE : STATE_BLOCK;
        }
        if (next != EOF) {
            ungetc(next, stdin);
        }
    }
    putchar(c);
    return c == '"' ? STATE_STRING : c == '\'' ? STATE_CHAR : STATE_CODE;
}

int main(void)
{
    enum state state = STATE_CODE;
    int previous = 0;           /* only for the end of a block comment */
    int c = getchar();

    while (c != EOF) {
        switch (state) {
        case STATE_CODE:
            state = copy_code(c);
            c = 0;              /* so that the comment does not end with its own star */
            break;
        case STATE_LINE:
            if (c == '\n') {
                putchar(c);
                state = STATE_CODE;
            }
            break;
        case STATE_BLOCK:
            if (previous == '*' && c == '/') {
                state = STATE_CODE;
            }
            break;
        case STATE_STRING:
        case STATE_CHAR:
            state = copy_quoted(c, state);
            break;
        }
        previous = c;
        c = getchar();
    }
    return 0;
}
```

```output for=ex4.c
int a; /* one */ int b; // two
int a;   int b;
char *s = "/* no */ // comment";
char *s = "/* no */ // comment";
int c = a / b;
int c = a / b;
```

```output for=ex4.c input="char q = '\"'; /* over\ntwo lines */ int d;\nx = a/b; /*/ still in it */ y;\n"
char q = '"'; /* over
char q = '"';  two lines */ int d;
 int d;
x = a/b; /*/ still in it */ y;
x = a/b;   y;
```

```output for=ex4.c input="s = \"a\\\"/*b*/\"; // end"
s = "a\"/*b*/"; // end
s = "a\"/*b*/";
```

The special case `/*/` shows why such programs need careful tests: the star of the beginning must not count for the end as well.
:::
:::

::: challenge 5 A tiny preprocessor
Write a program that handles two commands: `#define NAME text`, and `#undef NAME`, which makes the name unknown again. These two kinds of lines are not printed. In all other lines, it replaces each name that is defined with its text. A name consists of letters, digits and underscores, and does not begin with a digit. Only whole names count: `MAX` is not replaced in `MAXIMUM`. The text goes to the end of the line.

```
#define MAX 10
#define NAME Ada
int a[MAX]; int MAXIMUM = MAX;
#undef MAX
MAX NAME
```

becomes

```
int a[10]; int MAXIMUM = 10;
MAX Ada
```

In addition: the replacement itself is searched through again. So after `#define TWICE MAX MAX`, the line `TWICE` becomes `10 10`. But a name is never replaced within its own replacement: with `#define X X + 1`, `X` becomes `X + 1`, and not an endless loop.

At most 50 names with at most 31 characters each, and lines of at most 200 characters.

::: hint
A table with `struct macro { char name[32]; char text[200]; bool defined; bool active; }`. `active` means: this one is being replaced at the moment.
:::

::: hint
A recursive function `void expand(const char *text)` goes through a text. If it finds a name with a macro that is not active, it sets `active`, calls itself with the text of the macro, and clears `active` again.
:::

::: solution
```c file=ex5.c input="#define MAX 10\n#define NAME Ada\nint a[MAX]; int MAXIMUM = MAX;\n#undef MAX\nMAX NAME\n"
#include <ctype.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

enum { MACROS = 50, NAME_SIZE = 32, LINE_SIZE = 202 };

struct macro {
    char name[NAME_SIZE];
    char text[LINE_SIZE];
    bool defined;
    bool active;                /* is being replaced at the moment */
};

static struct macro macros[MACROS];
static int macro_count;

/* How long is the name at the beginning of the text? 0: there is none. */
static size_t name_length(const char *text)
{
    size_t n = 0;

    if (isdigit((unsigned char)text[0])) {
        return 0;
    }
    while (isalnum((unsigned char)text[n]) || text[n] == '_') {
        n++;
    }
    return n;
}

static struct macro *find(const char *name, size_t length)
{
    for (int i = 0; i < macro_count; i++) {
        if (strlen(macros[i].name) == length && strncmp(macros[i].name, name, length) == 0) {
            return &macros[i];
        }
    }
    return NULL;
}

static bool define(const char *line)
{
    size_t length = name_length(line);

    if (length == 0 || length >= NAME_SIZE) {
        return false;
    }

    struct macro *m = find(line, length);

    if (m == NULL) {
        if (macro_count == MACROS) {
            return false;
        }
        m = &macros[macro_count];
        macro_count++;
        memcpy(m->name, line, length);
        m->name[length] = '\0';
    }
    line += length;
    line += strspn(line, " ");
    snprintf(m->text, sizeof m->text, "%s", line);
    m->defined = true;
    return true;
}

static void expand(const char *text)
{
    while (*text != '\0') {
        size_t length = name_length(text);

        if (length > 0) {
            struct macro *m = find(text, length);

            if (m != NULL && m->defined && !m->active) {
                m->active = true;
                expand(m->text);
                m->active = false;
            } else {
                printf("%.*s", (int)length, text);
            }
            text += length;
        } else if (isdigit((unsigned char)*text)) {
            /* a number such as 10L: the letter in it is not a name */
            while (isalnum((unsigned char)*text) || *text == '_') {
                putchar(*text);
                text++;
            }
        } else {
            putchar(*text);
            text++;
        }
    }
}

int main(void)
{
    char line[LINE_SIZE] = "";

    while (fgets(line, sizeof line, stdin) != NULL) {
        line[strcspn(line, "\n")] = '\0';
        if (strncmp(line, "#define ", 8) == 0) {
            if (!define(line + 8)) {
                fprintf(stderr, "cannot define: %s\n", line);
                return 1;
            }
        } else if (strncmp(line, "#undef ", 7) == 0) {
            struct macro *m = find(line + 7, strlen(line + 7));

            if (m != NULL) {
                m->defined = false;
            }
        } else {
            expand(line);
            printf("\n");
        }
    }
    return 0;
}
```

```output for=ex5.c
#define MAX 10
#define NAME Ada
int a[MAX]; int MAXIMUM = MAX;
int a[10]; int MAXIMUM = 10;
#undef MAX
MAX NAME
MAX Ada
```

```output for=ex5.c input="#define MAX 10\n#define TWICE MAX MAX\n#define X X + 1\nTWICE X 5MAX\n"
#define MAX 10
#define TWICE MAX MAX
#define X X + 1
TWICE X 5MAX
10 10 X + 1 5MAX
```

The rule with `active` really is in the C standard, in nearly the same words. Without it, one harmless line could keep the preprocessor busy for ever.
:::
:::

## Quiz [Core]

```quiz
Q: What is in an object file (`.o`)?
- [ ] C code without comments :: This would be the `.i` file.
- [ ] A finished program :: It cannot run yet. Other functions are missing.
- [x] Machine code, with gaps for addresses that are not known yet :: Yes. The linker fills them.
why: The article is written, but the page numbers are missing.

Q: "undefined reference to `draw`". What do you do?
- [x] Check whether the file or library with `draw` is in the command, and whether the name is right :: Yes.
- [ ] Look for a syntax error in the line with `draw` :: The compiler was satisfied. It is the linker that is speaking.
- [ ] `#include` one more header file :: A header contains only the prototype, and the compiler already had it.
why: Somebody uses the name, and nobody delivers it.

Q: What does the preprocessor know about C?
- [ ] It checks the types of the macros :: Macros have no types.
- [x] Practically nothing, it only replaces text :: Yes. It knows no types and no functions.
- [ ] It calculates constant expressions such as `2 + 3` :: This is done by the compiler (except in `#if`).
why: That is why `#define SIZE 2 + 3` can surprise you.

Q: You have changed only `square.c`. What must at least be done?
- [ ] Translate all files again :: This is not necessary, and takes long in large projects.
- [x] Translate `square.c` again, and then link everything :: Yes.
- [ ] Only link again :: Then the old `square.o` would be used.
why: Each translation unit stands by itself.
```

## Summary [Core]

::: summary
- `gcc` calls four tools one after the other: preprocessor, compiler, assembler, linker.
- The preprocessor works with text. The compiler sees one translation unit at a time.
- Object files contain machine code with gaps. The linker puts them together and fills in the addresses.
- When the program is started, the loader brings it and its libraries into memory.
- First ask *who* is complaining: compiler, linker, or the running program. Only then search.

| To do this | Write this |
|---|---|
| only preprocess | `gcc -E main.c -o main.i` |
| up to the assembly | `gcc -S main.c` |
| up to the object file | `gcc -c main.c` |
| link | `gcc main.o square.o -o squares` |
| keep all intermediate files | `gcc -save-temps main.c` |
| see what happens | `gcc -v main.c` |
| with the mathematical library | `gcc main.c -lm` |
:::

"Put in the address of `square` here": where exactly is this note, and what does it look like? How does the linker know which names a file offers and which ones it needs? In the next chapter, you look into the object files.
