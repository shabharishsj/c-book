# MISRA C

This function limits the speed of a car, in kilometres per hour. Normally, 130 is allowed (mode 0). In front of a school, it is 30 (mode 1), in a town 50 (mode 2), in reverse gear 10 (mode 3), and while being towed 50 (mode 4). The driver wants 100:

```c file=speed.c std=gnu17 broken
/* BROKEN - do not copy */
#include <stdint.h>
#include <stdio.h>

static int16_t limit_speed(int16_t wanted, uint8_t mode)
{
    int16_t limit = 130;

    if (mode == 1)
        limit = 030;                    /* in front of a school */
    if (mode == 2)
        limit = 50;                     /* in a town */
    switch (mode) {
    case 3:                             /* reverse gear */
        limit = 10;
    case 4:                             /* being towed */
        limit = 50;
        break;
    }
    return wanted < limit ? wanted : limit;
}

int main(void)
{
    for (int i = 0; i < 6; i++) {
        printf("mode %d: %d\n", i, limit_speed(100, (uint8_t)i));
    }
    return 0;
}
```

```output for=speed.c predict
mode 0: 100
mode 1: 24
mode 2: 50
mode 3: 50
mode 4: 50
mode 5: 100
```

Mode 1 is the school, and mode 3 the reverse gear. The car drives 24 in front of the school, and *50 backwards*.

There are two reasons, and both are correct C:

- `030` begins with a 0. For C, such a number is octal, so to the base 8. `030` is 3 × 8 = 24. The author wanted to write all numbers nicely below each other with the same width.
- Behind `limit = 10;`, the `break` is missing. So the program runs on into `case 4` and overwrites the 10 with 50.

You know both traps. But could you promise that nobody in a team of fifty people will ever step into one of them, in half a million lines, for ten years? For cars, aircraft and medical devices, one wants more than a promise. One *forbids* the dangerous parts of C, and lets a tool check it. The best known collection of such rules is **MISRA C**.

::: goals
- Say what MISRA C is, and for whom it is made
- Know the most important groups of rules, with an example for each
- Let a free tool check a program against them
- Write a deviation that others can understand
- Judge what such rules can do, and what they cannot
:::

## Less language, fewer mistakes [Core]

C was made for people who know what they are doing. It checks little, and it leaves much open: undefined, unspecified, implementation-defined. For an operating system in 1972, this was right. For the brake of a car, it is a problem.

One could take another language. But for many chips, there is only a C compiler, and there are millions of tested lines. So in the 1990s, British car makers and their suppliers went another way. They worked together in the *Motor Industry Software Reliability Association*, MISRA for short. In 1998, they published a book with guidelines for the use of C in vehicles. The idea: **keep the language, but use only the part of it that is easy to understand and to check.**

The book has been revised several times: 2004, 2012, 2023, and most recently in 2025. It is now used far beyond cars, in trains, aircraft, medical devices and space probes. The edition of 2012 has 143 rules, and in addition 16 *directives*, which are more general.

(The text of the rules is protected and costs a small amount of money. So in this chapter, they are described in our own words. If you work with them, buy the original. It contains reasons and examples for each rule.)

There are three categories:

| Category | Meaning |
|---|---|
| **mandatory** | no exception whatsoever |
| **required** | must be kept. An exception is possible, but must be justified in writing |
| **advisory** | should be kept, as far as it is sensible |

::: mental-model The kitchen of a hospital
At home, you taste with your finger, leave the soup on the stove overnight, and cook the egg until it looks right. Mostly, nothing happens. In the kitchen of a hospital, there is a list: each egg at least 10 minutes, every sample is kept for a week, no finger in the soup. A good cook feels insulted by this. But the list is not made for the good day of a good cook. It is made for the bad day, for the new colleague, and for the 400 people who cannot defend themselves.

**Where this breaks down:** the list guarantees clean food, not tasty food. MISRA is the same. A program can follow all rules and do the wrong thing perfectly.
:::

## The most important groups [Core]

Nobody learns 143 rules by heart. Most of them belong to a few ideas, and you know nearly all of these from this book already:

| Idea | Examples of what is forbidden or demanded |
|---|---|
| **No traps for the eyes** | no octal numbers, braces around *every* body of `if`, `for` and `while`, no assignment in a condition |
| **One way through a function** | each `case` ends with `break`, each `switch` has a `default`, each chain of `else if` ends with an `else`, no recursion |
| **No silent conversions** | do not mix signed and unsigned, do not store a large type in a small one without a cast |
| **Nothing undefined or uncertain** | no use of values without a starting value, no two changes of the same variable in one expression, no reading behind the end |
| **No memory that can run out** | no `malloc` and `free` |
| **No risky parts of the library** | no `setjmp`, no `atoi`, no `<signal.h>`. Also no `printf` and `scanf` in the finished product |
| **Check every result** | a returned error must not be ignored. If one really does not need a result, one says so with `(void)` |
| **Order between the files** | each function has a declaration in a header, everything else is `static` |

Some of them may surprise you. Why no `printf`? Because its behaviour depends in many places on the implementation, because a wrong format is undefined, and because nobody can say how much time and stack it needs. During development, it is allowed.

And why no recursion? You know it from [Watching task stacks](19-08-watching-task-stacks.md): nobody can calculate how deep the stack will become.

## Let a tool check it [Core]

Nobody checks 143 rules by eye. Most of them are formulated in such a way that a program can decide them. In companies, one uses commercial tools for this, such as Coverity, PC-lint, Polyspace or Helix QAC. But *cppcheck*, which you know from [Static analysis](12-07-static-analysis.md), has an add-on for the edition of 2012. It does not know all rules, but many of them:

```console setup="misra() { cppcheck --quiet --addon=misra --enable=style --suppress=missingIncludeSystem --suppress=checkersReport --inline-suppr --template='line {line}: {id}' $@ 2>&1 | grep -v '^ '; true; }" needs="cppcheck"
$ misra speed.c | sort -V
line 9: misra-c2012-10.4
line 9: misra-c2012-15.6
line 10: misra-c2012-7.1
line 11: misra-c2012-10.4
line 11: misra-c2012-15.6
line 13: misra-c2012-16.4
line 13: misra-c2012-16.6
line 16: misra-c2012-16.3
line 17: redundantAssignInSwitch
line 20: misra-c2012-12.1
line 26: misra-c2012-17.7
line 26: misra-c2012-21.6
```

(`misra` stands for a long command: `cppcheck --addon=misra --enable=style` and some options that make the output short. The tool shows only the numbers of the rules, because the text is protected. One can give it a file with the texts if one has bought the book.)

Here is what the numbers mean, in our own words:

| Line | Rule | What is wrong |
|---|---|---|
| 10 | 7.1 | **octal number.** This is the school |
| 16 | 16.3 | **the part of a `switch` does not end with `break`.** This is the reverse gear |
| 13 | 16.4, 16.6 | the `switch` has no `default`. And it has fewer than two parts that end with `break`, so an `if` would be clearer |
| 9, 11 | 15.6 | no braces around the body of `if` |
| 9, 11 | 10.4 | unsigned `mode` is compared with a signed 1 |
| 20 | 12.1 | the precedence should be made visible with parentheses |
| 26 | 17.7 | the result of `printf` is ignored |
| 26 | 21.6 | `printf` is used at all |

The message `redundantAssignInSwitch` does not come from MISRA. Cppcheck has noticed by itself that the 10 is overwritten at once. So three of these twelve messages lead to the two real, dangerous mistakes. The other nine are "only" order. This is a typical picture. And it is the reason why some people love such rules and others hate them. Whoever sees 3000 messages in an old project easily overlooks the two that matter.

GCC has noticed one of the two as well. It says nothing about the octal number:

```output for=speed.c tool=compiler match="fall through"
speed.c: In function ‘limit_speed’:
speed.c:15:15: warning: this statement may fall through [-Wimplicit-fallthrough=]
   15 |         limit = 10;
      |         ~~~~~~^~~~
speed.c:16:5: note: here
   16 |     case 4:                             /* being towed */
      |     ^~~~
```

### The same function, by the rules

```c file=speed-good.c
#include <stdint.h>
#include <stdio.h>

enum mode { NORMAL, SCHOOL, TOWN, REVERSE, TOWED };

static int32_t limit_speed(int32_t wanted, enum mode mode)
{
    int32_t limit;

    switch (mode) {
    case NORMAL:
        limit = 130;
        break;
    case SCHOOL:
        limit = 30;
        break;
    case TOWN:
        limit = 50;
        break;
    case REVERSE:
        limit = 10;
        break;
    case TOWED:
        limit = 50;
        break;
    default:
        limit = 0;                      /* cannot happen, so be careful */
        break;
    }
    return (wanted < limit) ? wanted : limit;
}

int main(void)
{
    static const enum mode modes[] = {NORMAL, SCHOOL, TOWN, REVERSE, TOWED};

    for (uint32_t i = 0U; i < 5U; i++) {
        (void)printf("mode %u: %d\n", (unsigned int)i, (int)limit_speed(100, modes[i]));
    }
    return 0;
}
```

```output for=speed-good.c
mode 0: 100
mode 1: 30
mode 2: 50
mode 3: 10
mode 4: 50
```

```console continue
$ misra speed-good.c
line 38: misra-c2012-21.6
```

Only `printf` is left, which would not be there in the product. Look at what has changed. The author did not simply add braces to the old code. While looking through the messages, it became clear that all five modes belong into *one* `switch`. The numbers 0 to 4 now have names. (`U` behind a number makes it unsigned, so that signed and unsigned are not mixed.)

And there is a `default` for a value that should never occur, for example because a cable is broken. Somebody has to decide what is sensible then. Here, it is 0: do not accelerate any more. In a real car, one would discuss this for a long time. But without the rule, nobody would even have asked. So the rules have led to a better design, not only to a different look.

::: tip Take the ideas, also without the book
Even if nobody demands MISRA from you, some habits cost nothing and prevent real mistakes: braces always, `default` always, no octal numbers, `static` for everything that is not in a header, check every result. And: `-Wall -Wextra -Wconversion -Wshadow`, and correct every warning at once. This is already a large part of the benefit.
:::

## Deviations: breaking a rule properly [Core]

Firmware must do things that the rules do not like. The address of a register is a number in the manual. To write to it, one must turn a number into a pointer, and an advisory rule (11.4) warns of this. There is no way around it.

For such cases, there is the **deviation**: one breaks the rule on purpose, says so, and gives a reason.

```c file=light.c part
#include <stdint.h>

#define LEDS_ADDRESS 0x40028000UL

void light_on(void);

void light_on(void)
{
    /* Deviation D1: the address of a register is a number from the manual of the
       chip. There is no way to reach it without this cast. */
    /* cppcheck-suppress misra-c2012-11.4 */
    volatile uint32_t *leds = (volatile uint32_t *)LEDS_ADDRESS;

    *leds = 1U;
}
```

```console continue
$ misra light.c
line 7: misra-c2012-8.7
$ grep -v cppcheck-suppress light.c > without.c
$ misra without.c
line 11: misra-c2012-11.4
line 7: misra-c2012-8.7
```

The comment `cppcheck-suppress` tells the tool: "I know. Not here." For the second run, `grep -v` has removed this line. Now the tool reports the cast (one line further up than before). (8.7 says that the function could be `static`. The tool sees only this one file, and does not know that another one calls it.)

A good deviation answers four questions:

1. **Which rule**, and where?
2. **Why** can one not keep it here?
3. **What** could happen, and how is this prevented?
4. **Who** has agreed?

This is too much for a comment. So for things that occur many times, such as registers, one writes the four answers once in a common document, and gives them a name. In the source, one only refers to it, here with D1. The entry could look like this:

```text
D1  Rule 11.4 (advisory): a number is turned into a pointer
Where:     only in files that access registers (light.c, uart.c)
Why:       the manual of the chip gives registers as numbers
Danger:    a wrong number leads to a wrong register, or to a fault
Prevented: all addresses are in one header, compared with the manual by two people
Agreed:    A. Meier, 3 March 2026
``` And best of all, one puts the dangerous place into *one* small function or macro. Then there is only one deviation, not a hundred.

A real example is on your computer. The FreeRTOS kernel follows MISRA C:2012, with exceptions. In `MISRA.md` in the folder of the kernel, you find each of them with its reason. And in the source, there are comments that refer to it:

```console needs="FreeRTOS"
$ grep -h -o 'MISRA Ref [0-9.]*' $FREERTOS/*.c | sort -V | uniq -c
     16 MISRA Ref 4.7.1
      2 MISRA Ref 8.4.1
      1 MISRA Ref 8.4.2
      2 MISRA Ref 11.1.1
     12 MISRA Ref 11.3.1
     14 MISRA Ref 11.5.1
      2 MISRA Ref 11.5.2
     11 MISRA Ref 11.5.3
      2 MISRA Ref 11.5.4
      2 MISRA Ref 11.5.5
      2 MISRA Ref 14.3.1
      1 MISRA Ref 18.1.1
      6 MISRA Ref 21.6.1
```

The first number says how many times the comment occurs. The first two parts of `11.3.1` are the rule 11.3, and the last part is the number of the reason in the document. (4.7 is one of the directives: "check returned errors".)

Take rule 11.3 as an example. It forbids casts between pointers to different types, because of the alignment and of [strict aliasing](13-04-strict-aliasing.md). FreeRTOS has two versions of its structures: a real one inside, and a second one with the same size and alignment for you, whose members have no useful names. So nobody can accidentally change something inside. To get from one to the other, it needs a cast. All of this is explained in the document, and also that a `configASSERT` at the start compares the sizes. This is how a deviation should look.

```flow alt="What to do with a message: is it a real mistake? Then correct it. Can the rule be kept without making the code worse? Then keep it. Otherwise, write a deviation with a reason."
Is it a real mistake? -yes-> Correct it [good]
Is it a real mistake? -no-> Can the rule be kept easily?
Can the rule be kept easily? -yes-> Change the code [good]
Can the rule be kept easily? -no-> Is the rule mandatory?
Is the rule mandatory? -yes-> Find another way [bad]
Is the rule mandatory? -no-> Deviation, with a reason
```

## Does it help? [Core]

::: fun-fact Somebody has counted
In 2008, two researchers from Delft, Cathal Boogerd and Leon Moonen, asked a question that surprisingly few had asked before: do the lines that break MISRA rules contain more mistakes than others? They took the software of a real product from industry, with its whole history. They knew which lines had been corrected later because of a mistake, and compared them with the messages for the rules of 2004.

The result was mixed. In this project, 72 of the rules had been broken at least once. For some of them, there was a clear relation to mistakes. For others, there was none: 29 of the 72 did not point to a single real mistake. The authors warned of one more thing. Each change of a program can bring in a new mistake. So whoever "corrects" thousands of harmless messages in old, tested code may in the end have *more* mistakes than before.

Their advice: choose the rules with care, and do not follow all of them blindly.
:::

What can such rules do, and what can they not?

| They help against | They do not help against |
|---|---|
| misunderstandings about the language | a wrong plan: the limit for the school is 40 in place of 30 |
| undefined behaviour | wrong timing, races, too small stacks |
| code that nobody can read | a sensor that is mounted the wrong way round |
| surprises when changing the compiler | requirements that nobody has written down |

So MISRA is *one* part of a larger whole. For cars, the standard ISO 26262 describes the whole way, for medical devices IEC 62304, for aircraft DO-178C: plans, tests, reviews, proofs. They all demand *some* coding rules, and MISRA C is the most frequent answer.

::: mistake All at once
**What you see:** a team switches on all rules for a project of ten years. The tool reports 14,000 violations. For two months, everybody corrects braces and casts. Afterwards, the device has three new mistakes, and nobody wants to hear the word MISRA any more.

**Why:** the messages were treated as the aim. But they are only a hint.

**How to avoid it:** begin with the rules that find real mistakes (octal numbers, `switch`, missing starting values, conversions). Demand all rules only for *new* files. For old code, write down the present number, and allow it only to become smaller. And change old lines only if you touch them anyway, with a test.
:::

More mistakes, in one line each:

- A cast is written only so that the tool is quiet. Then the conversion is still wrong, but nobody sees it any more.
- `// NOLINT` or `cppcheck-suppress` without a reason. After a year, nobody knows whether it is still needed.
- "We are MISRA compliant", although nobody has written down the exceptions. This sentence is worth something only together with the list.
- `default: break;` everywhere. This satisfies the tool, but hides the case that was forgotten. A `default` should do something sensible, at least note it.

::: in-firmware There are others
MISRA is not alone. **CERT C** is a collection of rules with a focus on security, and it can be read on the internet for free. **BARR-C** by Michael Barr is a short list for embedded systems that also says how the code should look. For C++, there is MISRA C++. Many companies have a document of five pages with their own choice. For most projects that need no certificate, this is the best size: short enough for everybody to have read it.
:::

::: wondering
**Does this book follow MISRA?** Only partly. The braces, `static` and checked results: yes. But there are many `printf`, some `malloc`, and several `return` in one function. An advisory rule asks for a single `return` at the end. Many people consider this rule outdated, because early returns for errors make a function easier to read. This shows that even experts do not agree on all rules.

**Does the compiler get faster or the program smaller with it?** Hardly. It is not about speed. In some cases, the program becomes a few bytes larger, because of a `default` that never runs.

**Would another language be better?** Languages such as Ada and Rust forbid many of these things from the beginning, and the compiler checks it. For new projects, this is worth thinking about. But for a long time to come, there will be very much C in devices, and somebody has to understand it. This is you.
:::

## Can a machine decide it? [Deeper]

MISRA marks each rule as **decidable** or **undecidable**. "No octal numbers" is decidable: a tool looks at the text and knows the answer for certain. "No reading behind the end of an array" is undecidable. The index may depend on an input, on a calculation over many functions, or on whether a loop ever ends. No program can answer such questions for *every* other program. Alan Turing proved this in 1936 for the question "will this program ever stop?", and many others follow from it.

For undecidable rules, each tool must therefore choose. It can report only what is certain, and then it overlooks something. Or it reports everything that it cannot exclude, and then it gives false alarms. If you compare two tools, you will find that they agree on the decidable rules, and differ on the others. "No message" for an undecidable rule means only: "I have found nothing".

## Exercises [Core]

The exercises run on the PC. Save your answers in `my-work/19-13/`.

::: exercise 1 Correct C
This program breaks several rules, and is still correct C. What does it print?

```c file=ex1.c std=gnu17 drop="-Wall -Wextra"
#include <stdio.h>

int main(void)
{
    int a = 010 + 10;
    int b = 5;
    int c = 0;
    unsigned int d = 1;

    if (b = 3)
        c = 1;
        c = c + b;
    printf("%d %d %d\n", a, b, c);
    printf("%d\n", -1 < d);
    return 0;
}
```

::: hint
How many lines belong to the `if`? And what does `=` do in a condition?
:::

::: hint
In `-1 < d`, a signed and an unsigned number are compared. What becomes of -1?
:::

::: solution
```output for=ex1.c
18 3 4
0
```

`010` is 8. `b = 3` stores 3, and the condition is true. Only `c = 1` belongs to the `if`, the third line always runs. (Here, it makes no difference, because the condition is true.) And −1 becomes 4294967295, which is not smaller than 1. With `-Wall -Wextra`, GCC warns about nearly all of this. We have switched the warnings off here for once.
:::
:::

::: exercise 2 One place for the cast
In this program, the same cast stands three times, so three deviations would be needed. Complete `reg_write` and `reg_read`, so that there is only one, in `reg`. (The "chip" is an array here, so `BASE` is its address and not a fixed number. `uintptr_t` is an unsigned type that is large enough for an address. `offset` counts in bytes, as in the manual of a chip, so 0x08 is the third register.)

```c file=ex2-start.c std=gnu17 starter
#include <stdint.h>
#include <stdio.h>

static uint32_t chip[16];

#define BASE ((uintptr_t)chip)

/* Deviation D1: the only place where a number becomes a pointer. */
static volatile uint32_t *reg(uintptr_t offset)
{
    return (volatile uint32_t *)(BASE + offset);
}

static void reg_write(uintptr_t offset, uint32_t value)
{
    /* TODO */
    (void)reg;
    (void)offset;
    (void)value;
}

static uint32_t reg_read(uintptr_t offset)
{
    /* TODO */
    (void)offset;
    return 0U;
}

int main(void)
{
    reg_write(0x08U, 25U);
    reg_write(0x0CU, reg_read(0x08U) + 1U);
    printf("%u %u\n", (unsigned int)chip[2], (unsigned int)reg_read(0x0CU));
    return 0;
}
```

::: hint
`*reg(offset)` is the register itself. One can write to it and read from it.
:::

::: solution
```c file=ex2.c std=gnu17
#include <stdint.h>
#include <stdio.h>

static uint32_t chip[16];

#define BASE ((uintptr_t)chip)

/* Deviation D1: the only place where a number becomes a pointer. */
static volatile uint32_t *reg(uintptr_t offset)
{
    return (volatile uint32_t *)(BASE + offset);
}

static void reg_write(uintptr_t offset, uint32_t value)
{
    *reg(offset) = value;
}

static uint32_t reg_read(uintptr_t offset)
{
    return *reg(offset);
}

int main(void)
{
    reg_write(0x08U, 25U);
    reg_write(0x0CU, reg_read(0x08U) + 1U);
    printf("%u %u\n", (unsigned int)chip[2], (unsigned int)reg_read(0x0CU));
    return 0;
}
```

```output for=ex2.c
25 26
```

And in one place, one can also add something: a check of the offset, or, on the PC, a simulated register. You know this from the [GPIO driver](17-01-gpio.md).
:::
:::

::: exercise 3 The forgotten state
A valve has four states. For `STUCK`, the program finds no text, and neither for 99, a value that should never occur. Correct `action`, so that each `case` returns its text through *one* variable, and an unknown value leads to `close and report`. `STUCK` should give `report`.

```c file=ex3-start.c std=gnu17 drop="-Wextra" starter
#include <stdio.h>

enum valve { CLOSED, OPENING, OPEN, STUCK };

static const char *action(int state)
{
    const char *text = "";

    switch (state) {
    case CLOSED:
        text = "wait";
        break;
    case OPENING:
        text = "count the time";
    case OPEN:
        text = "watch the pressure";
        break;
    }
    return text;
}

int main(void)
{
    const int states[] = {CLOSED, OPENING, OPEN, STUCK, 99};

    for (int i = 0; i < 5; i++) {
        printf("%d: %s\n", states[i], action(states[i]));
    }
    return 0;
}
```

::: hint
There are three things to do: one `break` is missing, one `case` is missing, and there is no `default`.
:::

::: solution
```c file=ex3.c std=gnu17
#include <stdio.h>

enum valve { CLOSED, OPENING, OPEN, STUCK };

static const char *action(int state)
{
    const char *text = "";

    switch (state) {
    case CLOSED:
        text = "wait";
        break;
    case OPENING:
        text = "count the time";
        break;
    case OPEN:
        text = "watch the pressure";
        break;
    case STUCK:
        text = "report";
        break;
    default:
        text = "close and report";
        break;
    }
    return text;
}

int main(void)
{
    const int states[] = {CLOSED, OPENING, OPEN, STUCK, 99};

    for (int i = 0; i < 5; i++) {
        printf("%d: %s\n", states[i], action(states[i]));
    }
    return 0;
}
```

```output for=ex3.c
0: wait
1: count the time
2: watch the pressure
3: report
99: close and report
```

With an `enum` as the parameter and *without* `default`, GCC would have reported the missing case. With a `default`, it does not any more (only with `-Wswitch-enum`). This is a real conflict between two good ideas. Many teams therefore write the `default` for MISRA and switch on `-Wswitch-enum`.
:::
:::

::: exercise 4 How far are we?
A tool has written a list of violations, one per line: `FILE RULE CATEGORY`, with the category `mandatory`, `required` or `advisory`. Write `ex4.c`, which makes a summary. Lines that begin with `allow` contain a deviation: `allow RULE`. They may stand anywhere in the input, and are valid for all files. For

```text
allow 11.4
speed.c 7.1 required
speed.c 16.3 required
light.c 11.4 advisory
main.c 17.7 required
main.c 15.5 advisory
```

it prints

```text
mandatory 0
required 3
advisory 1
deviations 1
NOT READY
```

Violations with a permitted rule are counted only in `deviations`. But for a mandatory rule, no deviation is possible. It always counts as mandatory. The last line is `READY` if there are neither mandatory nor required ones left, otherwise `NOT READY`. The exit status is 0 for `READY`, otherwise 1.

FILE has at most 31 characters, RULE at most 7. There are at most 100 different deviations and 10,000 violations. A file is never called `allow`. A line with a different form, or one deviation or violation too many: `line N: wrong` on stderr and exit status 2.

::: hint
A deviation may stand *behind* the violation. So store all violations first, and count at the end.
:::

::: solution
```c file=ex4.c std=gnu17 input="allow 11.4\nspeed.c 7.1 required\nspeed.c 16.3 required\nlight.c 11.4 advisory\nmain.c 17.7 required\nmain.c 15.5 advisory\n" exit=1
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

enum { DEVIATIONS = 100, VIOLATIONS = 10000, RULE = 9 };
enum category { MANDATORY, REQUIRED, ADVISORY, CATEGORIES };

static const char *const names[CATEGORIES] = {"mandatory", "required", "advisory"};

struct violation {
    char rule[RULE];
    enum category category;
};

static char allowed[DEVIATIONS][RULE];
static int allowed_count;
static struct violation violations[VIOLATIONS];
static int violation_count;

static bool is_allowed(const char *rule)
{
    for (int i = 0; i < allowed_count; i++) {
        if (strcmp(allowed[i], rule) == 0) {
            return true;
        }
    }
    return false;
}

static bool parse(const char *line)
{
    char file[33] = "";
    char rule[RULE] = "";
    char category[10] = "";
    char rest[2] = "";
    int words = sscanf(line, "%32s %8s %9s %1s", file, rule, category, rest);

    if (words < 2 || strlen(rule) > 7) {
        return false;
    }
    if (strcmp(file, "allow") == 0) {
        if (words != 2 || (!is_allowed(rule) && allowed_count == DEVIATIONS)) {
            return false;
        }
        if (!is_allowed(rule)) {
            snprintf(allowed[allowed_count], RULE, "%s", rule);
            allowed_count++;
        }
        return true;
    }
    if (words != 3 || strlen(file) > 31 || violation_count == VIOLATIONS) {
        return false;
    }
    for (int i = 0; i < CATEGORIES; i++) {
        if (strcmp(category, names[i]) == 0) {
            struct violation *v = &violations[violation_count];

            snprintf(v->rule, RULE, "%s", rule);
            v->category = (enum category)i;
            violation_count++;
            return true;
        }
    }
    return false;
}

int main(void)
{
    char line[200];
    int counts[CATEGORIES] = {0};
    int deviations = 0;

    for (int number = 1; fgets(line, sizeof line, stdin) != NULL; number++) {
        if (!parse(line)) {
            fprintf(stderr, "line %d: wrong\n", number);
            return 2;
        }
    }
    for (int i = 0; i < violation_count; i++) {
        const struct violation *v = &violations[i];

        if (v->category != MANDATORY && is_allowed(v->rule)) {
            deviations++;
        } else {
            counts[v->category]++;
        }
    }

    bool ready = counts[MANDATORY] == 0 && counts[REQUIRED] == 0;

    for (int i = 0; i < CATEGORIES; i++) {
        printf("%s %d\n", names[i], counts[i]);
    }
    printf("deviations %d\n%s\n", deviations, ready ? "READY" : "NOT READY");
    return ready ? 0 : 1;
}
```

```output for=ex4.c stream=stdout
mandatory 0
required 3
advisory 1
deviations 1
NOT READY
```

```output for=ex4.c stream=stdout input="a.c 9.1 mandatory\na.c 8.7 advisory\nallow 9.1\nallow 8.7\n" exit=1
mandatory 1
required 0
advisory 0
deviations 1
NOT READY
```

```output for=ex4.c stream=stdout input="" exit=0
mandatory 0
required 0
advisory 0
deviations 0
READY
```

```output for=ex4.c input="a.c 9.1 important\n" exit=2
a.c 9.1 important
line 1: wrong
```

Such a program belongs into the automatic build. Then nobody has to look at the list by hand, and a new violation is noticed on the same day.
:::
:::

::: challenge 5 Your own checker
Write `ex5.c`. It reads C source code from standard input and reports four things, one line each, in the order in which they appear:

- `line N: octal 010` for an octal number, with its text. (A single `0` is allowed, and so are `0x10`, `0.5` and `08.5`.)
- `line N: goto` for the word `goto`
- `line N: malloc` for each of the words `malloc`, `calloc`, `realloc` and `free`, with this word
- `line N: atoi` for each of the words `atoi`, `atol` and `atof`

At the end, it prints `N violations`. The exit status is 0 if there are none, otherwise 1. For

```text
int a = 010; // goto the next line
char *s = "free 007";
/* malloc
   goto */ int b = 0x10 + 0;
goto end;
int c = 'a' + '\'' + 077u;
int malloc_count = atoi(s);
```

it prints

```text
line 1: octal 010
line 5: goto
line 6: octal 077u
line 7: atoi
4 violations
```

So nothing in comments (both kinds), texts and character constants counts, and only whole words do. A number is everything that begins with a digit, followed by letters, digits, `_` and `.`. It is octal if it begins with 0, is longer than one character, does not begin with `0x`, `0X`, `0b` or `0B` (binary numbers, which GCC also allows before C23), and contains no `.` and no `e` or `E`. If it consists of `0` and only the letters `u`, `U`, `l`, `L`, it is allowed. If the input has more than 100,000 characters, print `too long` on stderr, and end with exit status 2.

::: hint
Read everything into an array first. Then go through it with one pointer, and look at what begins at this place: a comment, a text, a word, a number, or something else.
:::

::: hint
Write a function for each thing that skips over it and returns the address behind it. Count the lines in a single place, for example by counting all `\n` that were skipped.
:::

::: solution
```c file=ex5.c std=gnu17 input="int a = 010; // goto the next line\nchar *s = \"free 007\";\n/* malloc\n   goto */ int b = 0x10 + 0;\ngoto end;\nint c = 'a' + '\\'' + 077u;\nint malloc_count = atoi(s);\n" exit=1
#include <ctype.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

enum { MOST = 100000 };

static bool is_word(char c)
{
    return isalnum((unsigned char)c) || c == '_';
}

/* Behind a comment, a text or a character constant that begins at p. If none
   begins there, p itself. */
static const char *skip(const char *p)
{
    if (p[0] == '/' && p[1] == '/') {
        return p + strcspn(p, "\n");
    }
    if (p[0] == '/' && p[1] == '*') {
        const char *end = strstr(p + 2, "*/");

        return end == NULL ? p + strlen(p) : end + 2;
    }
    if (*p == '"' || *p == '\'') {
        char quote = *p;

        for (p++; *p != '\0' && *p != quote; p++) {
            if (*p == '\\' && p[1] != '\0') {
                p++;                            /* the next character does not count */
            }
        }
        return *p == '\0' ? p : p + 1;
    }
    return p;
}

static bool is_forbidden(const char *word, size_t length)
{
    static const char *const words[] = {"goto", "malloc", "calloc", "realloc", "free",
                                        "atoi", "atol", "atof"};

    for (size_t i = 0; i < sizeof words / sizeof words[0]; i++) {
        if (strlen(words[i]) == length && strncmp(words[i], word, length) == 0) {
            return true;
        }
    }
    return false;
}

static bool is_octal(const char *number, size_t length)
{
    if (length < 2 || number[0] != '0' || strchr("xXbB", number[1]) != NULL) {
        return false;
    }
    for (size_t i = 1; i < length; i++) {
        if (strchr(".eE", number[i]) != NULL) {
            return false;
        }
    }
    return isdigit((unsigned char)number[1]);
}

int main(void)
{
    static char source[MOST + 2];
    size_t size = fread(source, 1, MOST + 1, stdin);
    const char *p = source;
    int line = 1;
    int violations = 0;

    if (size > MOST) {
        fprintf(stderr, "too long\n");
        return 2;
    }
    source[size] = '\0';
    while (*p != '\0') {
        const char *next = skip(p);

        if (next == p && is_word(*p)) {
            bool number = isdigit((unsigned char)*p);
            size_t length = 0;

            while (is_word(p[length]) || (number && p[length] == '.')) {
                length++;
            }
            if (number && is_octal(p, length)) {
                printf("line %d: octal %.*s\n", line, (int)length, p);
                violations++;
            } else if (!number && is_forbidden(p, length)) {
                printf("line %d: %.*s\n", line, (int)length, p);
                violations++;
            }
            next = p + length;
        } else if (next == p) {
            next++;
        }
        for (; p < next; p++) {
            line += *p == '\n';
        }
    }
    printf("%d violations\n", violations);
    return violations > 0;
}
```

```output for=ex5.c stream=stdout
line 1: octal 010
line 5: goto
line 6: octal 077u
line 7: atoi
4 violations
```

```output for=ex5.c stream=stdout input="double x = 0.5 + 08.5 + 0u + 0b11 + 1e010;\nint goto_x;\n" exit=0
0 violations
```

```output for=ex5.c stream=stdout input="" exit=0
0 violations
```

This is the first stage of a real compiler, the *lexer* from [How a compiler works](09-01-how-a-compiler-works.md). For many rules, it is enough. For others, such as "no mixing of signed and unsigned", the tool must know the *types*, and for this, one needs the whole syntax tree. This is why nobody writes such a tool in an afternoon.
:::
:::

## Quiz [Core]

```quiz
Q: What is MISRA C?
- [ ] a safer compiler for C :: It is a set of rules. Any compiler can be used.
- [x] a set of rules that limits C to its less dangerous part :: Yes. Tools check whether it is followed.
- [ ] a newer version of the C standard :: The language stays the same.
why: Less language, fewer mistakes.

Q: What is `030` in C?
- [ ] 30 :: Only in mathematics.
- [ ] an error :: The compiler accepts it without a word.
- [x] 24 :: Yes. A 0 in front means base 8.
why: So one of the rules forbids octal numbers.

Q: A required rule cannot be kept at one place. What do you do?
- [ ] switch the rule off for the whole project :: Then real violations are hidden as well.
- [x] write a deviation: where, why, how it is prevented, who has agreed :: Yes, and limit it to this place.
- [ ] write a cast until the tool is quiet :: This hides the problem in place of explaining it.
why: Breaking a rule properly is allowed, breaking it silently is not.

Q: A program follows all rules. What do you know?
- [ ] It has no mistakes. :: It can do the wrong thing perfectly.
- [ ] It is in time. :: The rules say nothing about time.
- [x] It avoids many traps of the language. :: Yes, no more and no less.
why: Rules are one part, besides tests, reviews and a good plan.

Q: An old, tested project gets 5000 messages. What is sensible?
- [x] begin with the rules that find real mistakes, and demand all of them only for new files :: Yes. Each change can bring in a new mistake.
- [ ] correct everything within a month :: This is how new mistakes come into tested code.
- [ ] never use the tool again :: Among the 5000, there are perhaps two real ones.
why: The aim is a better program, not an empty list.
```

::: summary
- MISRA C: rules for C in devices on which lives depend. Since 1998, first for cars.
- Mandatory, required, advisory. For the last two, there can be deviations, with a reason.
- Main ideas: no traps for the eyes, one clear way, no silent conversions, nothing undefined, no `malloc`, no recursion, check results.
- Tools: `cppcheck --addon=misra`, and commercial ones.
- Not every message is a mistake. Each change can bring in a new one.
- The rules do not check the plan, the timing or the hardware.

| You see | Think of |
|---|---|
| a number with a 0 in front | octal |
| `case` without `break` | falls through |
| a suppressed message without a reason | ask why |
| "MISRA compliant" | where is the list of deviations? |
:::

With this, you have seen everything that belongs to production firmware: tasks and their deadlines, queues and locks, updates, signatures, tools and rules. What is still missing is the device that puts it all together. In the wrap-up of this part, the thermostat gets its tasks.
