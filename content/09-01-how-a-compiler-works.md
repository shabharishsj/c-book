# How a compiler works

This function calculates a price in euros: four for each piece, and six for the delivery.

```c file=price.c part
int price(int count)
{
    int total = count * 4 + 2 * 3;

    return total;
}
```

And this is what the processor gets in the end:

```console
$ gcc -std=c17 -O1 -S -masm=intel -fno-asynchronous-unwind-tables -o - price.c | grep -A3 '^price:'
price:
	endbr64
	lea	eax, 6[0+rdi*4]
	ret
```

(You need not learn this command. `-S` says: stop after the assembly. `-O1` switches on the optimiser at its lowest level, `-O0` switches it off, and `-O2` does more. `-o -` prints the result on the screen. `grep` then picks out the line that begins with `price:` and the three lines after it. The other options only make the output shorter and easier to read.)

`endbr64` is a protection against certain attacks and does no calculation, and `ret` is the return. Where is the multiplication by 4? Where is the variable `total`? Where are the 2 and the 3? One single instruction, `lea`, does everything. It means: take the register `rdi`, in which the argument `count` arrives, times 4, plus 6, and put the result into the register `eax`, in which a function hands back its result. And the 6, you have never written.

Somebody has *understood* your function, and then said it in a completely different way. In this chapter, you follow this one line through the whole compiler, and look at every stage.

::: goals
- Say what a compiler does, and how an interpreter differs from it
- Follow a line of C from the text to the machine instruction
- Recognise from a message which stage of the compiler has produced it
- Know which mistakes no compiler can find
:::

## Why do we need one? [Core]

The processor understands only machine code, as you have seen in [How computers run programs](01-04-how-computers-run-programs.md): numbers that stand for tiny steps. For it, there are no variables, no types, no `for` and no functions with names. We, on the other hand, think in "price" and "for each player".

There are two ways to bridge this gap:

| | Compiler | Interpreter |
|---|---|---|
| works like | somebody who translates a whole book, once | somebody who stands beside a speaker and translates sentence by sentence |
| when | before the start | while the program runs |
| result | a program that runs by itself | no program. The interpreter must always be there. |
| speed | high | lower: every sentence is translated again each time |
| mistakes in line 90 | reported before the start | often only when line 90 is reached |
| typical | C, C++, Rust | shell scripts, Python |

The border is not sharp. Python first translates the text into simpler steps of its own, and then its interpreter carries out these. And the JavaScript in your browser is translated into machine code while it is running, as soon as a part is needed often. C is normally compiled. That is why the finished program needs neither GCC nor your source code any more.

## The stages [Core]

```flow alt="The text of the program is cut into tokens. From them, the parser builds a tree. Then the types are checked. After that, it is turned into intermediate code, improved, and written out as assembly."
The text of your program -> Stage 1: Cut it into words, the *tokens* -> Stage 2: Find the structure: build a *tree* -> Stage 3: Check whether it makes sense: *types* -> Stage 4: Write it as a list of tiny steps, the *intermediate code* -> Stage 5: Improve these steps -> Stage 6: Write instructions of your processor: *assembly*
```

(Before stage 1, the preprocessor does its work with `#include` and `#define`. And after stage 6 come assembler and linker. All that is in [How the build works](09-03-how-the-build-works.md).)

### 1. Cutting into words: tokens

For the computer, your program is at first only one long row of characters. So the first stage, the **lexer**, cuts it into the smallest meaningful pieces, the **tokens**:

`int` `total` `=` `count` `*` `4` `+` `2` `*` `3` `;`

Eleven tokens. Each has a kind: keyword, name, number, operator, punctuation. Spaces and comments disappear here. That is why you can arrange your code as you like: `count*4` and `count  *  4` are the same three tokens.

The lexer has one simple rule: **take as many characters as possible.** So `a+++b` becomes `a` `++` `+` `b`, and never `a` `+` `++` `b`. 

### 2. Finding the structure: the tree

Now comes the **parser**. It knows the grammar of C, and builds a tree from the row of tokens. Such a tree is called a *syntax tree*:

(Read it from the top to the bottom: to get the upper value, one first needs the values below it.)

```flow tree alt="The syntax tree of count times 4 plus 2 times 3. At the top is the variable total, which gets the result of the plus. On its left is a multiplication with count and 4, on its right a multiplication with 2 and 3."
`total` gets this value -> `+` adds its two sides -> `*` multiplies `count` and 4 -> `count`
`*` multiplies `count` and 4 -> `4`
`+` adds its two sides -> `*` multiplies 2 and 3 -> `2`
`*` multiplies 2 and 3 -> `3`
```

This is the moment in which "multiplication before addition" becomes reality. Nobody applies this rule later any more: it is built into the *form* of the tree. What is deeper down is calculated first. Round brackets do not appear in the tree either. They have done their job when it is built.

### 3. Does it make sense? Types

A sentence can be correct grammatically and still be nonsense: "The number is eating a cloud." So the next stage goes through the tree and asks: is each name declared? Do the types fit together? Where is a conversion necessary? Here, `const` is checked, and here, the compiler finds out that `count * 4` is a calculation with `int`.

GCC can print what it knows after that:

```console
$ gcc -std=c17 -c -fdump-tree-original=/dev/stdout price.c

;; Function price (null)
;; enabled by -tree-original


{
  int total = count * 4 + 6;

    int total = count * 4 + 6;
  return total;
}
```

(The line with `total` appears twice: once in the list of the variables, and once as a step. Your function still has only one `total`.)

Look: `2 * 3` has already become `6`. Something that never changes can be calculated once by the compiler, and then nobody has to do it any more. This is called **constant folding**. It is so simple that GCC does it along the way, even without optimisation.

### 4. Intermediate code

A tree is good for understanding, but not for optimising. So GCC writes it as a list of tiny steps, each with at most one operation. It calls this form GIMPLE:

```console
$ gcc -std=c17 -c -fdump-tree-gimple=/dev/stdout price.c
int price (int count)
{
  int D.2233;
  int total;

  _1 = count * 4;
  total = _1 + 6;
  D.2233 = total;
  return D.2233;
}
```

(Names such as `_1` and those with `D.` and a number are auxiliary variables that GCC has invented.) It still looks a bit like C, but there is no complicated expression left.

Why this detour, and not straight to machine code? GCC understands several languages, such as C, C++ and Fortran, and writes code for dozens of kinds of processors, for example those in PCs and those in phones. Suppose that there are 5 languages and 20 processors. If each language were translated directly for each processor, one would need 5 times 20, so 100 different translators. With a common language in the middle, one needs only 5 for the way in and 20 for the way out. And everything that is improved in the middle is good for all of them.

### 5. Improving

Now the optimiser goes to work, in more than two hundred steps, and each of them does one small thing: remove what nobody needs, pull calculations out of loops, put the content of a small function directly in the place where it is called. What it may do and what not is the topic of [the next chapter](09-02-what-the-optimiser-may-do.md). Without the option `-O`, hardly any of this happens.

### 6. Writing assembly

At last, the general steps become instructions of *your* processor. The compiler decides which value lies in which register, and which instruction is the best one. Here is once more our function, this time *without* optimisation:

```console
$ gcc -std=c17 -O0 -S -masm=intel -fno-asynchronous-unwind-tables -o - price.c | grep -A11 '^price:'
price:
	endbr64
	push	rbp
	mov	rbp, rsp
	mov	DWORD PTR -20[rbp], edi
	mov	eax, DWORD PTR -20[rbp]
	sal	eax, 2
	add	eax, 6
	mov	DWORD PTR -4[rbp], eax
	mov	eax, DWORD PTR -4[rbp]
	pop	rbp
	ret
```

You need not be able to read this. But compare it with the GIMPLE above: `sal eax, 2` shifts by two bits to the left, so times 4. `add eax, 6` is the `+ 6`. And the many `mov` fetch values from the stack and put them back, exactly as you wrote it, with a real variable `total` on the stack, at the place `-4[rbp]`.

With `-O1`, all this became `lea eax, 6[0+rdi*4]`. This instruction was actually made for calculating addresses. For an array of `int`, the address of `a[i]` is `i` times 4, plus the address of the beginning. Your price is `count` times 4, plus 6. The compiler has noticed that this has the same form. The instruction only calculates, and does not care whether the result is an address.

::: mental-model A translator of instructions for assembly
Imagine somebody who translates the instructions for a cupboard. They read letters and recognise words. From the words, they build sentences. They check whether the sentence makes sense ("Screw the door into the glue" cannot be right). Then they *forget the wording*, keep only the meaning, and write it down in the other language as a native speaker would say it. And if two steps for building the cupboard can be done at once, they combine them.

**Where this breaks down:** a human translator asks back if the author has obviously made a mistake: "Do you really mean 200 screws?" A compiler does not ask. It keeps the meaning of what you have written, even if it is nonsense.
:::

```quiz
Q: In which stage does "multiplication before addition" take effect?
- [ ] When cutting into tokens :: There, it is only decided what is one word.
- [ ] When the program runs :: By then, only a row of instructions is left.
- [x] When building the tree :: Yes. The multiplication gets a place deeper in the tree.
why: Precedence is grammar. After the parser, there is only the form of the tree.
```

## Where the messages come from [Core]

Each stage can find only what it understands. Whoever knows this reads messages differently. Three small programs with one mistake each:

```c file=lexer-error.c should-fail
int main(void)
{
    int x = 3 @ 4;

    return x;
}
```

```output for=lexer-error.c tool=compiler lines=1-4
lexer-error.c: In function ‘main’:
lexer-error.c:3:15: error: stray ‘@’ in program
    3 |     int x = 3 @ 4;
      |               ^
[...]
```

```c file=parser-error.c should-fail
int main(void)
{
    int x = (3 + 4;

    return x;
}
```

```output for=parser-error.c tool=compiler lines=1-5
parser-error.c: In function ‘main’:
parser-error.c:3:19: error: expected ‘)’ before ‘;’ token
    3 |     int x = (3 + 4;
      |             ~     ^
      |                   )
[...]
```

```c file=type-error.c should-fail
int main(void)
{
    int x = "three" * 2;

    return x;
}
```

```output for=type-error.c tool=compiler
type-error.c: In function ‘main’:
type-error.c:3:21: error: invalid operands to binary * (have ‘char *’ and ‘int’)
    3 |     int x = "three" * 2;
      |             ~~~~~~~ ^
      |             |
      |             char *
```

| Stage | It reports | Typical words in the message |
|---|---|---|
| lexer | a character or a word that does not exist | "missing terminating", "invalid suffix", "stray" |
| parser | a sentence that is not C | "expected ... before ..." |
| types | a sentence without meaning | "undeclared", "incompatible", "invalid operands" |
| improving | something strange on the way through the program (it follows the values from step to step, and so notices such things) | "may be used uninitialized", "used after free" |

(Why does even the message of the lexer say "In function 'main'"? In reality, the first stages work hand in hand: whenever the parser needs the next token, it asks the lexer for one.)

There are two practical rules in this:

**The parser reports the place where it stopped understanding, and not the place of the mistake.** If a semicolon is missing, it notices this only at the next token. So look in front of the place.

**Always repair the *first* error, and then translate again.** After a mistake, the parser tries to find its way back into the text, and sometimes guesses wrong. Many of the following messages are only consequences.

And why are there *warnings*? An **error** means: "this is not C, I cannot translate it." A **warning** means: "this is C, I *can* translate it, but I do not believe that you mean it." `if (x = 5)` is allowed. It is just nearly always a mistake.

Some warnings come from the last row of the table. For them, GCC has to follow the way of the values through the program, and it does this thoroughly only with optimisation. So it is worthwhile to translate your program with `-O2` once in a while, only to see new warnings.

## What no compiler can find [Core]

```c file=average.c broken
#include <stdio.h>

int main(void)
{
    int ada = 7;
    int bob = 8;
    int average = ada + bob / 2;

    printf("average: %d\n", average);
    return 0;
}
```

```output for=average.c
average: 11
```

No error, no warning. For the compiler, `ada + bob / 2` is a perfectly good sentence. But the average of 7 and 8 is 7.5, or 7 as an `int`, and not 11. Here, `bob / 2` is calculated first, and round brackets are missing: `(ada + bob) / 2`. The compiler cannot know this. You have never told it what `average` *means*. For it, this is only a name.

A compiler cannot find:

- **Mistakes in thinking.** It checks whether what you have written is allowed, and not whether it is what you wanted.
- **Mistakes that depend on values.** `a[i]` is right for `i = 3` and wrong for `i = 30`. If `i` comes from the keyboard, nobody can know this beforehand.
- **Everything in general, even in principle.** Alan Turing proved in 1936 that there can be no method that says for *every* program whether it will ever come to an end. That is important here. Suppose that a mistake stands behind a loop. Is it ever reached? To know this, the compiler would have to know whether the loop ends. So there will always be programs for which it cannot be sure. Then it must either overlook a mistake, or warn although everything is right. GCC does a bit of both.

Therefore, you need the other tools as well: `assert`, tests, sanitizers, Valgrind. They look at the *running* program. The compiler is the first net, and not the last one.

::: in-firmware Two compilers in one
The compiler for a small chip is mostly the same GCC. It runs on your PC, but its last stage writes instructions for a *different* processor. This is called a *cross compiler*. All the stages in front of it are identical. That is why the messages, the warnings and the optimisation are the same as the ones you already know. You will install one in [Part 16](16-07-cross-compiling.md).
:::

## Mistakes everyone makes [Core]

::: mistake Repairing the line that is named
```c file=wrong-line.c should-fail
#include <stdio.h>

int main(void)
{
    int apples = 3
    int pears = 4;

    printf("%d\n", apples + pears);
    return 0;
}
```

```output for=wrong-line.c tool=compiler
wrong-line.c: In function ‘main’:
wrong-line.c:6:5: error: expected ‘,’ or ‘;’ before ‘int’
    6 |     int pears = 4;
      |     ^~~
wrong-line.c:8:29: error: ‘pears’ undeclared (first use in this function)
    8 |     printf("%d\n", apples + pears);
      |                             ^~~~~
wrong-line.c:8:29: note: each undeclared identifier is reported only once for each function it appears in
```

**What you see:** two errors. But the mistake is only one missing character at the end of line 5.

**Why:** after `3`, the parser finds the word `int`. Only there does it notice that something is missing. Then it looks for its way back, and skips everything up to the next semicolon. That was the whole declaration of `pears`. So later on, it does not know this name.

**Fixed:** a semicolon behind the 3. Both errors are gone.

**How to avoid it:** begin at the top, and look *in front of* the place. Then translate again, before you think about the second message.
:::

::: mistake "It compiles, so it is right"
```c file=compiles.c broken
#include <stdio.h>

static int days_in(int year)
{
    if (year % 4 == 0 || year % 100 != 0 || year % 400 == 0) {
        return 366;
    }
    return 365;
}

int main(void)
{
    printf("%d %d\n", days_in(2023), days_in(2024));
    return 0;
}
```

```output for=compiles.c
366 366
```

**What you see:** no warning at all, but 2023 was not a leap year. (A year is a leap year if it can be divided by 4. The full centuries are an exception, such as 1900, but not if they can be divided by 400, such as 2000.)

**Why:** the first `||` should be a `&&`. As it is written, every year that cannot be divided by 100 counts as a leap year, and so 2023 does, too. For the compiler, both are good C.

**Fixed:** `(year % 4 == 0 && year % 100 != 0) || year % 400 == 0`

**How to avoid it:** a successful translation only says: "this is C". For everything else, you need a test with values whose result you know.
:::

Some shorter ones:

- **Ignoring warnings because the program runs.** Each one names a place that experience has shown to be suspicious. Repair them all. If there are zero, you notice every new one at once.
- **Reading only the last message.** With many errors, the first one is at the top. `gcc ... 2>&1 | head` shows only the beginning. (`2>&1` sends the messages the same way as normal output, so that `|` can hand them to `head`, which shows the first ten lines.)
- **`a+++b` and similar puzzles.** The lexer decides, and it does not guess what you mean. Separate the parts with spaces: `a++ + b`.
- **Blaming the compiler.** Bugs in compilers exist, but they are rare. As long as the sanitizers find something, it is your program.

::: wondering
**Is GCC written in C itself?** Yes, for a long time in C, and today in C++. So a compiler translates the next version of itself. How the first one came about is described in [the story of C](01-08-the-story-of-c.md).

**Does every compiler have exactly these stages?** All large ones have something similar. Clang, the other well-known compiler for C, calls its intermediate code LLVM IR. Small compilers leave out the middle.

**How long does this all take?** For a small file, some hundredths of a second. For large programs with thousands of files, minutes to hours. That is why one translates only what has changed. See [Part 11](11-05-make-basics.md).
:::

::: tip Look at the assembly in the browser
On the website Compiler Explorer (godbolt.org), you write C on the left and see the assembly on the right, with matching colours for each line. It knows hundreds of compilers and processors. If you want to know whether two ways of writing something make any difference, the answer is there within five seconds. Mostly, it is: none.
:::

::: bug-story Six months
At the beginning of the 1950s, programs were written in machine code or something very near to it. In 1954, John Backus and a small team at IBM planned something that hardly anybody believed in: one would write down a *formula*, and a program would turn it into machine code that is as good as that of an experienced person. The language was called FORTRAN.

At that time, writing machine code by hand was slow and expensive work. The team travelled round and told IBM's customers about the plan. The listeners, Backus wrote later, were mostly sceptical. They had heard too many such promises. When would it be finished, people asked. In six months. And this, he admits with an exclamation mark, stayed the answer until it really was finished: in April 1957, more than two years later.

But it was worth it. When the compiler had translated the first small programs, the team studied the machine code at night and was astonished at its own creation. The compiler had rearranged calculations in a way that made the programs fast, and that they, as programmers, would not have thought of themselves.

You have just experienced the same thing, with `lea`.
:::

## The lexer, the parser and a strange C [Deeper]

Normally, the stages are neatly separate. In C, there is a famous exception. What is this?

```c part
a * b;
```

A multiplication whose result nobody uses? Or the declaration of a pointer `b` to the type `a`? It depends on whether `a` is a variable or was created with `typedef`. The grammar alone cannot decide this. So the parser has to look up in the list of known names while it is still building the tree. Among people who write compilers, this is known as the "typedef problem". It is the reason why the names from `typedef` must be known *before* they are used.

So C has the rule that everything must be declared before its use. This also had a practical reason: the first compilers read the source text only once, from top to bottom, because the computers had too little memory to keep it all. The rule has remained to this day.

## The exact rules [Expert]

- The standard does not describe any compiler. It only says in which order certain things take effect (it calls this the *translation phases*, and there are eight of them), and what a program has to do. How an implementation does it is its business.
- It demands a **diagnostic** (a message) for every violation of a syntax rule or a *constraint* (a rule that the standard lists under this heading, for example "both operands must be numbers"). Whether it is called an error or a warning is up to the compiler. It may even translate the program after the message. GCC does this with some rules that very old programs often break, unless you write `-pedantic-errors`.
- For undefined behaviour, *no* message is demanded.
- "Take as many characters as possible" is known as *maximal munch*. That is why `x = y/*p;` does not divide by `*p`. The lexer takes the characters `/*` together, and they begin a comment.
- Constant expressions *must* be evaluated by the compiler where the standard demands them: array sizes, `case`, `_Static_assert`, start values of static variables. Everywhere else, it may.

## Exercises [Core]

Save your answers in `my-work/09-01/`, and check them from there with
`python3 ../../tools/try.py 09-01 1`.

::: exercise 1 Predict, then change
What does this program print? Cut the two calculations into tokens on paper first.

```c file=ex1-start.c
#include <stdio.h>

int main(void)
{
    int a = 5;
    int b = 2;
    int c = a+++b;
    int d = 10 - 4 - 3;

    printf("%d %d %d %d\n", a, b, c, d);
    return 0;
}
```

```output for=ex1-start.c predict
6 2 7 3
```

Save it as `ex1.c`. Change the line with `c` by inserting only spaces, so that `b` becomes 3 and `a` stays 5.

::: hint
The lexer takes as many characters as possible: `++` first, then `+`.
:::

::: hint
What should `++` belong to? It must not touch the `a`.
:::

::: solution
```c file=ex1.c
#include <stdio.h>

int main(void)
{
    int a = 5;
    int b = 2;
    int c = a + ++b;
    int d = 10 - 4 - 3;

    printf("%d %d %d %d\n", a, b, c, d);
    return 0;
}
```

```output for=ex1.c
5 3 8 3
```

And `10 - 4 - 3` is 3 and not 9, because the parser builds the tree from the left: `(10 - 4) - 3`.
:::
:::

::: exercise 2 Complete the lexer
This program cuts an expression into tokens. Complete `next_token`: it skips spaces, and copies the next token to `token`. A token is either a row of letters and digits, such as `13`, `total` or `x2`, or a single other character. (A real lexer would report `2x` as a mistake. Here, it may be one token.) At most 31 characters of a token are stored. It returns the place behind the token, or `NULL` at the end of the text. Save it as `ex2.c`.

```c file=ex2-starter.c starter
#include <ctype.h>
#include <stddef.h>
#include <stdio.h>

enum { LONGEST = 32 };

static const char *next_token(const char *text, char token[LONGEST])
{
    /* your code here */
    return NULL;
}

int main(void)
{
    const char *text = "total=count * 4+ (x2 -13);";
    char token[LONGEST] = "";

    while ((text = next_token(text, token)) != NULL) {
        printf("[%s] ", token);
    }
    printf("\n");
    return 0;
}
```

The output should be:

```
[total] [=] [count] [*] [4] [+] [(] [x2] [-] [13] [)] [;]
```

::: hint
First the spaces: `while (isspace((unsigned char)*text)) text++;`. Then look at the first character. There are three cases: the end mark, a letter or digit, or something else.
:::

::: hint
Names and numbers can be read by the same loop: as long as `isalnum` says yes, and there is room.
:::

::: solution
```c file=ex2.c
#include <ctype.h>
#include <stddef.h>
#include <stdio.h>

enum { LONGEST = 32 };

static const char *next_token(const char *text, char token[LONGEST])
{
    size_t length = 0;

    while (isspace((unsigned char)*text)) {
        text++;
    }
    if (*text == '\0') {
        return NULL;
    }
    if (isalnum((unsigned char)*text)) {
        while (isalnum((unsigned char)*text) && length < LONGEST - 1) {
            token[length] = *text;
            length++;
            text++;
        }
    } else {
        token[length] = *text;
        length++;
        text++;
    }
    token[length] = '\0';
    return text;
}

int main(void)
{
    const char *text = "total=count * 4+ (x2 -13);";
    char token[LONGEST] = "";

    while ((text = next_token(text, token)) != NULL) {
        printf("[%s] ", token);
    }
    printf("\n");
    return 0;
}
```

```output for=ex2.c
[total] [=] [count] [*] [4] [+] [(] [x2] [-] [13] [)] [;]
```

A name that is too long would be cut into two tokens here. A real lexer remembers only where the token begins and how long it is.
:::
:::

::: exercise 3 Repair it, the first error first
The program should print `area 12, border 14`. Translate it, repair only the *first* error, and translate it again. Write down after each step how many messages are left. There are four mistakes, and the compiler does not find the last one. Save it as `ex3.c`.

```c file=ex3-starter.c starter
#include <stdio.h>

struct box {
    int width;
    int height;
}

static int area(const struct box *b)
{
    return b->width * b->height;
}

static int border(const struct box *b)
{
    return 2 * b->width + b->height;
}

int main(void)
{
    struct box b = {.width = 4, .height = 3);

    printf("area %d, border %d\n", area(&b), border(b));
    return 0;
}
```

::: hint
The message about the first mistake can be puzzling. What is missing in front of the place that it names?
:::

::: hint
For the last one, calculate the border of a box of 4 by 3 on paper. How does the parser understand `2 * b->width + b->height`?
:::

::: solution
```c file=ex3.c
#include <stdio.h>

struct box {
    int width;
    int height;
};

static int area(const struct box *b)
{
    return b->width * b->height;
}

static int border(const struct box *b)
{
    return 2 * (b->width + b->height);
}

int main(void)
{
    struct box b = {.width = 4, .height = 3};

    printf("area %d, border %d\n", area(&b), border(&b));
    return 0;
}
```

```output for=ex3.c
area 12, border 14
```

One from the parser (the semicolon behind the structure), a second one from the parser (`)` in place of `}`), one from the type check (`b` in place of `&b`), and one that only you can find.
:::
:::

::: exercise 4 From an empty file
Write a program `ex4.c` that calculates expressions made of whole numbers, `+`, `-`, `*` and round brackets, one per line, until the end of the input:

```
2+3*4
14
(2+3)*4
20
10 - 4 - 3
3
2*(3
error
```

(The lines with the expressions are typed.) There may be spaces between the parts. A line has at most 200 characters. You may assume that the numbers are small.

How does the program know that `*` comes before `+`? The trick is to describe a calculation in three levels. `2+3*4` is a *sum* of two parts, `2` and `3*4`. Each part of a sum is a *product*. And each part of a product, a *factor*, is either a number or a whole sum in round brackets. Write one function for each level. Each one reads its part of the text and hands back its value:

- `sum`: one or more `product`, with `+` or `-` between them
- `product`: one or more `factor`, with `*` between them
- `factor`: a number, or `(` `sum` `)`

::: hint
All three need to know where in the text they are, and whether an error has occurred. A structure helps: `struct reader { const char *at; bool ok; };`. Each function gets its address and returns the value.
:::

::: hint
`sum`: `long value = product(r);`, then, as long as a `+` or `-` follows, go on, call `product` and calculate. `factor` with a bracket: go on, `value = sum(r);`, and then a `)` must come. At the end, the whole line must have been used up.
:::

::: solution
```c file=ex4.c input="2+3*4\n(2+3)*4\n10 - 4 - 3\n2*(3\n"
#include <ctype.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

struct reader {
    const char *at;
    bool ok;
};

static long sum(struct reader *r);

/* Skips spaces and shows the next character. */
static char peek(struct reader *r)
{
    while (isspace((unsigned char)*r->at)) {
        r->at++;
    }
    return *r->at;
}

static long factor(struct reader *r)
{
    char c = peek(r);
    long value = 0;

    if (c == '(') {
        r->at++;
        value = sum(r);
        if (peek(r) == ')') {
            r->at++;
        } else {
            r->ok = false;
        }
    } else if (isdigit((unsigned char)c)) {
        char *end = NULL;

        value = strtol(r->at, &end, 10);
        r->at = end;
    } else {
        r->ok = false;
    }
    return value;
}

static long product(struct reader *r)
{
    long value = factor(r);

    while (r->ok && peek(r) == '*') {
        r->at++;
        value *= factor(r);
    }
    return value;
}

static long sum(struct reader *r)
{
    long value = product(r);

    while (r->ok && (peek(r) == '+' || peek(r) == '-')) {
        char operator = *r->at;

        r->at++;
        if (operator == '+') {
            value += product(r);
        } else {
            value -= product(r);
        }
    }
    return value;
}

int main(void)
{
    char line[202] = "";

    while (fgets(line, sizeof line, stdin) != NULL) {
        struct reader r = {.at = line, .ok = true};
        long value = sum(&r);

        if (r.ok && peek(&r) == '\0') {
            printf("%ld\n", value);
        } else {
            printf("error\n");
        }
    }
    return 0;
}
```

```output for=ex4.c
2+3*4
14
(2+3)*4
20
10 - 4 - 3
3
2*(3
error
```

```output for=ex4.c input="7\n1 2\n\n((1))\n"
7
7
1 2
error

error
((1))
1
```

This is a real parser, of the kind called *recursive descent*. The parser of GCC for C works on the same principle, only with a few hundred functions in place of three. The tree does not appear as data here: it is the tree of the function calls.
:::
:::

::: challenge 5 A tiny compiler
Take your parser from exercise 4, and let it *translate* in place of calculating, but only one single line. The target is a very simple processor with a stack, which knows these instructions:

| Instruction | What it does |
|---|---|
| `push 5` | puts a number onto the stack |
| `add`, `sub`, `mul` | takes the last two numbers, and puts the result there. `sub` subtracts the last one from the one before it. |

For the input `2+3*4`, the program prints

```
push 2
push 3
push 4
mul
add
```

After that, build in constant folding: if you call the program with the argument `-O`, it calculates in the compiler, and prints only `push 14`.

For a wrong input, it prints *only* `error`, and returns 1. So you must not print anything before you have read the whole line.

::: hint
Collect the instructions in an array of structures: `struct instruction { enum operation operation; long value; };`. With 200 characters, there can be at most 200 instructions.
:::

::: hint
In `product`, after the second `factor`: add `mul` to the list. For folding: if the last *two* instructions in the list are both `push`, replace them with one `push` of the result. This is a small function `emit`, through which everything goes.
:::

::: solution
```c file=ex5.c input="2+3*4\n"
#include <ctype.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { MAX = 202 };
enum operation { PUSH, ADD, SUB, MUL };

struct instruction {
    enum operation operation;
    long value;                 /* only for PUSH */
};

struct compiler {
    const char *at;
    bool ok;
    bool folding;
    struct instruction code[MAX];
    size_t count;
};

static void sum(struct compiler *c);

static long calculate(enum operation operation, long a, long b)
{
    switch (operation) {
    case ADD:
        return a + b;
    case SUB:
        return a - b;
    case MUL:
        return a * b;
    case PUSH:
        break;
    }
    return 0;
}

static void emit(struct compiler *c, enum operation operation, long value)
{
    if (c->folding && operation != PUSH && c->count >= 2) {
        struct instruction *a = &c->code[c->count - 2];
        const struct instruction *b = &c->code[c->count - 1];

        if (a->operation == PUSH && b->operation == PUSH) {
            a->value = calculate(operation, a->value, b->value);
            c->count--;
            return;
        }
    }
    if (c->count < MAX) {
        c->code[c->count] = (struct instruction){operation, value};
        c->count++;
    }
}

static char peek(struct compiler *c)
{
    while (isspace((unsigned char)*c->at)) {
        c->at++;
    }
    return *c->at;
}

static void factor(struct compiler *c)
{
    char next = peek(c);

    if (next == '(') {
        c->at++;
        sum(c);
        if (peek(c) == ')') {
            c->at++;
        } else {
            c->ok = false;
        }
    } else if (isdigit((unsigned char)next)) {
        char *end = NULL;

        emit(c, PUSH, strtol(c->at, &end, 10));
        c->at = end;
    } else {
        c->ok = false;
    }
}

static void product(struct compiler *c)
{
    factor(c);
    while (c->ok && peek(c) == '*') {
        c->at++;
        factor(c);
        emit(c, MUL, 0);
    }
}

static void sum(struct compiler *c)
{
    product(c);
    while (c->ok && (peek(c) == '+' || peek(c) == '-')) {
        enum operation operation = *c->at == '+' ? ADD : SUB;

        c->at++;
        product(c);
        emit(c, operation, 0);
    }
}

int main(int argc, char *argv[])
{
    static const char *const names[] = {
        [PUSH] = "push", [ADD] = "add", [SUB] = "sub", [MUL] = "mul"
    };
    char line[MAX] = "";
    struct compiler c = {.at = line, .ok = true};

    c.folding = argc == 2 && strcmp(argv[1], "-O") == 0;
    if (fgets(line, sizeof line, stdin) == NULL) {
        return 1;
    }
    sum(&c);
    if (!c.ok || peek(&c) != '\0') {
        printf("error\n");
        return 1;
    }
    for (size_t i = 0; i < c.count; i++) {
        printf("%s", names[c.code[i].operation]);
        if (c.code[i].operation == PUSH) {
            printf(" %ld", c.code[i].value);
        }
        printf("\n");
    }
    return 0;
}
```

```output for=ex5.c
2+3*4
push 2
push 3
push 4
mul
add
```

```output for=ex5.c args="-O"
2+3*4
push 14
```

```output for=ex5.c input="(1-2)*3\n"
(1-2)*3
push 1
push 2
sub
push 3
mul
```

```output for=ex5.c input="2*(3\n" exit=1
2*(3
error
```

A lexer, a parser, code and an optimisation: in about a hundred lines, you have written a complete compiler for a tiny language. You know the machine for its output, too: it is the calculator with a stack from [Unions](08-05-unions.md).
:::
:::

## Quiz [Core]

```quiz
Q: What is the difference between a compiler and an interpreter?
- [x] A compiler translates everything before the start, and an interpreter works while the program is running :: Yes.
- [ ] A compiler is written in C, and an interpreter is not :: Many interpreters are written in C.
- [ ] An interpreter finds more mistakes :: Often, it finds them only when it reaches the line.
why: Translating a book, or interpreting a speech.

Q: "expected ';' before 'int'": which stage has reported this?
- [ ] The lexer :: All the words were fine.
- [x] The parser :: Yes. It knows which token may come next.
- [ ] The type check :: It has not even been reached.
why: "expected ... before ..." is the language of the grammar.

Q: What is a warning?
- [ ] An error that is not so bad :: With a warning, the program is translated. But the mistake behind it can be as bad as you like.
- [x] A note that the program is allowed, but looks suspicious :: Yes.
- [ ] A message for experts :: It is meant for everybody.
why: The compiler can translate it, but does not believe that you want it.

Q: Which of these mistakes can a compiler never find for certain?
- [ ] A missing bracket :: The parser finds it.
- [ ] A name that is not declared :: The type check finds it.
- [x] An index that comes from the keyboard and is too large :: Yes. Its value is known only while the program is running.
why: What depends on the input can be checked only at run time.
```

## Summary [Core]

::: summary
- A compiler translates the whole program before it starts. An interpreter works along while it runs.
- The stages: tokens, tree, types, intermediate code, improving, assembly.
- The lexer takes as many characters as possible. The parser decides about precedence with the form of the tree.
- Error: this is not C. Warning: this is C, but it looks wrong.
- Repair the first error first, and look in front of the place that is named.
- A program that compiles is allowed C. Whether it does the right thing, only you and your tests can say.

| To see this | Write this |
|---|---|
| assembly | `gcc -S -masm=intel -o - file.c` |
| after the type check | `gcc -c -fdump-tree-original=/dev/stdout file.c` |
| intermediate code | `gcc -c -fdump-tree-gimple=/dev/stdout file.c` |
| only the first messages | `gcc ... 2>&1 \| head` |
| more warnings | also translate with `-O2` |
:::

In this chapter, the optimiser has made one instruction out of your function. The variable was gone, and nobody asked you. How far may it go? May it leave out a whole loop? May it swap two lines? And why do some programs suddenly break with `-O2`, although they ran for years? In the next chapter, you get to know the contract behind it.
