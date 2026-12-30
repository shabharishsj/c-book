# Coverage and fuzzing

One evening in autumn 1988, a thunderstorm raged over Madison in the state of Wisconsin. Barton Miller, a professor of computer science, was sitting at home, and was connected with the computer in his office by telephone line. The storm disturbed the line. Again and again, characters appeared on the screen that he had not typed. He had to hurry to finish a command before the next flash of lightning spoiled it.

The disturbed line did not surprise him. Something else did: the *programs* crashed. These were ordinary tools of Unix that thousands of people used every day. A few wrong characters were enough, and they were dead.

So he set his students a task: write a program that produces random characters, feed all the usual tools with it, and find out why they fail. The best group tried it on seven versions of Unix. A quarter to a third of all tools crashed or hung. Miller was looking for a name that sounded like noise and chaos, and called the method **fuzz**.

Nobody had thought of testing with nonsense. The tests of these tools contained sensible inputs, because sensible people had written them. This chapter is about two questions that every such test leaves open: which parts of my program has *no* test ever reached? And what happens with inputs that nobody would think of?

::: goals
- Measure with `gcov` which lines and branches your tests carry out
- Read such a report properly, and know what 100 percent does not mean
- Let a program invent inputs, and build a small fuzzer yourself
- Say why a fuzzer that sees the coverage is so much better than pure chance
:::

## The patient [Core]

A device understands commands of the form `set volume=30`. This function reads them, and hands back the number:

```c file=command.h
#ifndef COMMAND_H
#define COMMAND_H

#include <stddef.h>

/* Reads "set NAME=NUMBER". Hands back the number, 0 to 99999, or -1 if
   the text is anything else. It need not end with an end mark. */
int command_parse(const char *text, size_t length);

#endif
```

```c file=command.c part
#include "command.h"

int command_parse(const char *text, size_t length)
{
    char name[8];
    size_t used = 0;
    int number = 0;

    if (length < 4 || text[0] != 's' || text[1] != 'e' || text[2] != 't'
        || text[3] != ' ') {
        return -1;
    }

    size_t i = 4;

    while (i < length && text[i] != '=') {
        name[used] = text[i];
        used++;
        i++;
    }
    if (i == length || used == 0 || name[0] == ' ') {
        return -1;
    }
    for (i++; i < length; i++) {
        if (text[i] < '0' || text[i] > '9' || number > 9999) {
            return -1;
        }
        number = number * 10 + (text[i] - '0');
    }
    return number;
}
```

And these are the tests that somebody has written for it:

```c file=test_command.c with="command.c"
#undef NDEBUG
#include <assert.h>
#include <stdio.h>
#include <string.h>

#include "command.h"

static int parse(const char *text)
{
    return command_parse(text, strlen(text));
}

int main(void)
{
    assert(parse("set volume=30") == 30);
    assert(parse("set light=0") == 0);
    assert(parse("get volume") == -1);
    printf("all tests passed\n");
    return 0;
}
```

```output for=test_command.c
all tests passed
```

All green. There is a serious mistake in the function all the same. Perhaps you have seen it already. If not, wait: the computer will find it.

## Coverage: what was never carried out? [Core]

GCC can build counters into your program, one for each place. When the program ends, it writes them into a file, and the tool **`gcov`** (it belongs to GCC) puts them beside your source text. This is called **code coverage**:

```console
$ gcc -std=c17 -O0 --coverage test_command.c command.c -o test_command
$ ./test_command
all tests passed
$ gcov test_command-command.gcda | head -n 2
File 'command.c'
Lines executed:88.89% of 18
$ sed -n '/return -1/p; /number = number/p; /used++/p' command.c.gcov
        1:   11:        return -1;
       11:   18:        used++;
    #####:   22:        return -1;
    #####:   26:            return -1;
        3:   28:        number = number * 10 + (text[i] - '0');
```

- **`--coverage`** builds in the counters. Always use `-O0` with it. Otherwise, lines are merged, and the numbers no longer fit.
- The program runs as usual, and writes a file with the ending `.gcda` for each source file. Its name consists of the name of the program and that of the source file: `test_command-command.gcda`.
- **`gcov`** makes `command.c.gcov` out of it. In front of each line stands how often it was carried out, then the number of the line. **`#####`** means: *never*.

(`sed` shows only a few of the lines here. Look at the whole file yourself.)

Two of the three `return -1` have never been reached. So nobody has ever tried a command without `=`, nor one with a letter in the number. These are not mistakes. But they are questions that nobody has asked. Now you know which tests to write next: `set volume` and `set volume=3x`.

### Lines are not enough

With the option `-b`, `gcov` also counts **branches**: for each condition, was it true at least once, and false at least once?

```console match="Lines executed[\s\S]*Taken at least once"
$ gcc -std=c17 -O0 --coverage test_command.c command.c -o test_command
$ ./test_command
all tests passed
$ gcov -b test_command-command.gcda | head -n 5
File 'command.c'
Lines executed:88.89% of 18
Branches executed:100.00% of 28
Taken at least once:60.71% of 28
No calls
```

A *branch* is one of the two ways behind a condition, "true" or "false". `Branches executed` only says that the conditions were reached. `Taken at least once` is the interesting number: which of the ways were really taken. It is smaller than that for the lines. Look at `if (length < 4 || text[0] != 's' || ...)`: the line was carried out, so it counts as covered. But `length < 4` was never true, and `text[3] != ' '` was not either. One line can contain many ways.

::: mental-model The map with the white areas
Imagine a town map on which your tests draw a line wherever they walk. In the evening, you see: the main street is thick with lines. But the whole quarter behind the station is white. Nobody has ever been there. If there is a hole in the road, you do not know it.

Coverage shows you the white areas. This is its real value.

**Where this breaks down:** a line on the map only says that somebody walked there. It does not say that they looked around. A test without a single comparison can colour the whole map.
:::

### What 100 percent does not mean

With two more tests, `set volume` and `set volume=3x`, every line is reached. Then the report says `100.00%`, and the mistake is still in there. It does not depend on *whether* the line in the loop is carried out, but on *how often*: the name has room for 8 characters, and the loop does not check it.

So use the number in one direction only:

- **Low coverage is bad news.** Large parts were never tried.
- **High coverage is no good news.** It says nothing about whether the results were checked, and nothing about the values that were *not* tried.

If a boss demands "at least 90 percent", people write tests that call everything and check nothing. It is better to look at the *white* lines, and ask for each one: is it all right that nobody has ever tried this?

```quiz
Q: The coverage of a file is 100 percent of the lines. What do you know for certain?
- [ ] The file contains no mistakes :: Our function can reach 100 percent, and it still has its mistake.
- [x] Each line was carried out at least once by some test :: Yes, and nothing more. Not with which values, and not whether anybody looked at the result.
- [ ] All branches were tried :: For this, there is the separate number with `-b`.
why: Coverage finds what was forgotten, and proves nothing.
```

## Fuzzing: let the computer invent [Core]

Now to the second question. A **fuzzer** calls a function again and again with inputs that it has made up. It does not know the right results. It looks for only one thing: does the program *crash*? So that no crash goes unnoticed, one builds with sanitizers. They turn every silent overrun into a loud one.

The simplest fuzzer is Miller's: pure chance. Is that enough for us? A random text begins with `s` only in one of about 95 cases, if we take all printable characters. The `e` behind it is another one in 95, and so on. For `set ` alone, one needs on average 95 × 95 × 95 × 95 attempts, over 80 million. And then the interesting part only begins.

The great idea of modern fuzzers is to use the *coverage*. It turns blind chance into something that learns:

```flow alt="Take an input from the collection. Change it a little. Run the program and watch the coverage. Did it crash? Yes: save the input, a mistake is found. No: did it reach a new place? Yes: add it to the collection. No: throw it away. Go on."
Take an input from the collection -> Change it a little, by chance -> Run the program, and watch the coverage -> Did it crash? -no-> Did it reach something *new*? -yes-> Put it into the collection -> Take an input from the collection
Did it crash? -yes-> Found: save this input [good]
Did it reach something *new*? -no-> Throw it away
```

An input that begins with `s` gets one step further than all others. It is *interesting*, and is kept. From now on, the fuzzer changes *this* one. Sooner or later, `se` comes out, and gets one step further again. So it does not have to guess four characters at once, but one after the other. Four small searches, one after the other, in place of one gigantic one. (They are not as short as 95 attempts each, because the fuzzer also has to pick the right input and the right place by chance. But thousands are something different from millions.)

It works like evolution: small changes by chance, and what is of use is kept.

### A fuzzer in 100 lines

Famous fuzzers are AFL++ and libFuzzer. But one can build a small one with nothing but GCC. The option `-fsanitize-coverage=trace-pc` lets the compiler insert a call of a certain function at every branch, and *we* write this function:

```c file=fuzz.c part
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "command.h"

enum { MAP = 1024, POOL = 500, SIZE = 40, RUNS = 3000000 };

struct input {
    char data[SIZE];
    size_t length;
};

static unsigned char hits[MAP];         /* this run: how often at each place */
static unsigned char known[MAP];        /* all runs: which classes were seen */

static struct input pool[POOL];         /* begins with one empty input */
static int pool_count = 1;

static struct input current;
static long run;

/* The compiler inserts a call of this at each branch of command.c. */
void __sanitizer_cov_trace_pc(void)
{
    uintptr_t place = (uintptr_t)__builtin_return_address(0);
    unsigned char *counter = &hits[place / 4 % MAP];

    if (*counter < 255) {
        (*counter)++;
    }
}

/* AddressSanitizer calls this before its report. */
void __asan_on_error(void)
{
    printf("%7ld  \"%.*s\"  CRASH\n", run, (int)current.length, current.data);
    fflush(stdout);
}

/* 1, 2, 3, 4-7, 8-15, 16-31, more: one bit for each class. */
static unsigned char class_of(unsigned char count)
{
    static const unsigned char borders[] = {1, 2, 3, 4, 8, 16, 32};
    unsigned char bit = 0;

    for (size_t i = 0; i < sizeof borders; i++) {
        if (count >= borders[i]) {
            bit = (unsigned char)(1u << i);
        }
    }
    return bit;
}

static bool found_something_new(void)
{
    bool found = false;

    for (int i = 0; i < MAP; i++) {
        unsigned char bit = class_of(hits[i]);

        if ((bit & ~known[i]) != 0) {
            known[i] |= bit;
            found = true;
        }
    }
    return found;
}

static char any_character(void)
{
    return (char)(' ' + rand() % 95);
}

/* Appends, removes or replaces one to three characters. */
static struct input change(struct input in)
{
    for (int n = 1 + rand() % 3; n > 0; n--) {
        if (in.length < SIZE && (in.length == 0 || rand() % 3 == 0)) {
            in.data[in.length] = any_character();
            in.length++;
        } else if (rand() % 6 == 0) {
            in.length--;
        } else {
            in.data[(size_t)rand() % in.length] = any_character();
        }
    }
    return in;
}

/* Pure chance: a new text with 1 to SIZE characters. */
static struct input invent(void)
{
    struct input in = {.length = (size_t)(1 + rand() % SIZE)};

    for (size_t i = 0; i < in.length; i++) {
        in.data[i] = any_character();
    }
    return in;
}

int main(int argc, char *argv[])
{
    bool blind = argc == 2 && strcmp(argv[1], "blind") == 0;

    srand(1);
    for (run = 1; run <= RUNS; run++) {
        char *exact = NULL;

        current = blind ? invent() : change(pool[rand() % pool_count]);
        exact = malloc(current.length + 1);
        if (exact == NULL) {
            return EXIT_FAILURE;
        }
        memcpy(exact, current.data, current.length);
        memset(hits, 0, sizeof hits);
        command_parse(exact, current.length);
        free(exact);

        if (!blind && found_something_new() && pool_count < POOL) {
            pool[pool_count] = current;
            pool_count++;
            printf("%7ld  \"%.*s\"\n", run, (int)current.length, current.data);
            fflush(stdout);
        }
    }
    printf("nothing found\n");
    return 0;
}
```

The heart of it is `main`: make an input, run the function, and ask whether something new was reached. `hits` counts for this one run how often each branch was passed. From the address of the branch, a place in this table is calculated. (Two branches can share a place by chance. That is rare, and does no harm.) `known` remembers what earlier runs have reached, and `bit & ~known[i]` asks: is there a class in this run that is not known yet? After a crash, AddressSanitizer prints its report, and ends the program.

(`__builtin_return_address(0)` is an extension of GCC: the address to which this function will return, so the place of the branch. The input is copied into a block from `malloc`, so that the sanitizer also notices if the function *reads* too far.)

First blind: in each attempt a completely new random text, without looking at the coverage. Then with it. Only `command.c` gets the counters, and the last command shows only the lines of our fuzzer:

```console match="nothing found[\s\S]*\"set [\s\S]*CRASH" timeout=120
$ gcc -std=c17 -g -fsanitize=address -fsanitize-coverage=trace-pc -c command.c
$ gcc -std=c17 -g -fsanitize=address fuzz.c command.o -o fuzz
$ ./fuzz blind
nothing found
$ ./fuzz 2>&1 | grep -E '^ +[0-9]+  "|^SUMMARY'
      1  "v"
    363  "vl:/"
   1374  "sl:/"
   2495  "se:T"
   3060  "setT"
   5444  "set "
   5457  "set K"
   5495  "set "E"
   5503  "set "Ea"
   5532  "set "zabz"
   5638  "set "zabz!|"
   5682  "set "zabz!|u"
   5722  "set "zabr!|uN"  CRASH
SUMMARY: AddressSanitizer: stack-buffer-overflow ~/12-06-coverage-and-fuzzing/command.c:17 in command_parse
```

Read the second list slowly. Nobody has told the fuzzer what a command looks like. The number in front says in which attempt an input was found. Look at the beginnings, line by line: first there is an `s`, then `se`, then `set`, then the space behind it. The fuzzer has worked all this out by itself. And then it noticed that longer names lead to more rounds in the loop, and tried still longer ones. After less than 6000 attempts, so in the blink of an eye, there is the mistake: the name does not fit into `name[8]`. The blind one had 3 million attempts, and has found nothing at all.

The classes in `class_of` were important for that. If the fuzzer only knew "loop reached, yes or no", a name with 7 characters would be nothing new compared with one with 2.

::: tip Every crash becomes a test
Save the input that the fuzzer has found. Make it small, as in [A debugging method](12-01-a-debugging-method.md): here, `set aaaaaaaaa=1` is enough. (With 8 letters, the name just fits. The ninth one is too many.) Then write it into your tests, and only then repair the function. So the mistake can never come back, and the next run of the fuzzer begins with good material.
:::

### What is worth fuzzing?

Everything that reads data *from outside*: file formats, network messages, commands, pictures, settings. There, an attacker chooses the input. This is why the makers of browsers and operating systems let fuzzers run day and night, on thousands of computers. Since 2016, Google does this for important free projects as well, in a service named OSS-Fuzz.

It is of little use for functions that get only checked values from your own program.

A fuzzer can also find more than crashes, if you help it with an `assert`. Remember the properties from the [last chapter](12-05-unit-testing.md): "pack and unpack must give the original". Write that as an assertion into the function that the fuzzer calls, and it will look for an input that violates it.

::: in-firmware Fuzz the message parser on the PC
A device that receives messages by radio or over a cable is exposed to everybody who is near. The function that takes these messages apart is therefore the most important one for fuzzing. It needs no hardware: bytes in, structure out. So it can be built on the PC, with sanitizers and a fuzzer, where 100,000 attempts take a second. On the chip, the same mistake would perhaps show itself as "restarts sometimes" after months.
:::

## Mistakes everyone makes [Core]

::: mistake Coverage from yesterday
You add a test, run everything, and the numbers are strange: lines that nobody calls any more still count as covered.

**What you see:** `gcov` prints impossible numbers, or a message about files that do not fit together (`stamp mismatch`).

**Why:** the `.gcda` files *collect*. Each run adds its numbers to the old ones, also those from an older version of the program.

**Fixed:** `rm -f *.gcda` before each measurement.

**How to avoid it:** a build folder of its own for coverage, with a preset that sets `--coverage`.
:::

::: mistake Fuzzing without sanitizers
```console varying-output
$ gcc -std=c17 -O0 -fno-stack-protector -c command.c -o plain.o
$ printf '#include <stdio.h>\n#include "command.h"\nint main(void) { printf("%%d\\n", command_parse("set 123456789=5", 15)); return 0; }\n' > call.c
$ gcc -std=c17 call.c plain.o -o call && ./call
0
```

**What you see:** a name with nine characters, and no crash at all. (`printf` only writes a small program here that calls the function with this text.) The fuzzer would throw this input away as uninteresting. But look at the result: 0. The number behind the `=` is 5. So something has gone wrong in silence.

**Why:** the bytes beyond the end of the array have hit another variable of the function. The behaviour is undefined. Another time, the result could even be right.

**Fixed:** `-fsanitize=address,undefined`.

**How to avoid it:** a fuzzer only finds what *shows* itself. Sanitizers and assertions are its eyes.
:::

Some shorter ones:

- **Measuring coverage with `-O2`.** Lines disappear or are merged. Use `-O0`.
- **Aiming at 100 percent.** The last lines are often `out of memory`. Look at them, and decide. Do not write senseless tests for them.
- **A function that remembers something.** If the result depends on the previous call, a found input does not crash a second time. Reset the state before each attempt.
- **Fuzzing with files and network.** Each attempt then takes milliseconds in place of microseconds. Fuzz the function that gets the bytes.
- **Stopping the fuzzer after a minute.** The first mistakes come quickly, and the deep ones after hours.

::: wondering
**What does it mean if the fuzzer finds nothing?** That many millions of inputs have not led to a crash. The longer it has run, the less likely it is that a simple input will do it. It is never a proof.

**Does fuzzing replace my tests?** No. It does not know what is right. `set volume=30` could hand back 31, and the fuzzer would be satisfied. Tests check the meaning, and the fuzzer looks for collapses.

**Is this what attackers do?** Yes, exactly this. So it is better if you find the mistakes first.

**How do I get prettier coverage reports?** `lcov` and `gcovr` make web pages from the numbers, with green and red lines. Many editors can show them as well. The content is the same as in the `.gcov` file.
:::

## The real tools [Deeper]

Our fuzzer is a model. The real ones do the same, but better:

- **libFuzzer** belongs to the compiler Clang. You write only one function, `int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)`, and build with `clang -g -fsanitize=fuzzer,address`. (NOT TESTED here, because Clang is not installed on the computer on which this book was made.)
- **AFL++** works with whole programs that read a file or the standard input. It builds them with its own compiler, `afl-cc`, and starts them thousands of times per second.
- Both watch **comparisons**. If the program compares four bytes with `0x47424F4F`, chance would need billions of attempts. But the fuzzer sees the comparison, and simply writes the expected value into the input. GCC can do this, too, with `-fsanitize-coverage=trace-cmp`.
- Both accept a **dictionary** with words of the format, and a **corpus**, a folder with good examples to begin with. A few small, real files save hours.
- They work on many cores at the same time, and exchange what they have found.

**Conditions in detail.** For very critical software, such as that in aircraft, one demands more than branches: for each part of a condition, it must be shown that it alone can change the result. This is called MC/DC. GCC has supported it since version 14 with `-fcondition-coverage`.

## The exact rules [Expert]

- The counters are written when the program ends normally, by a function that is registered like one with `atexit`. After a crash or `_Exit`, they are missing. With `__gcov_dump()`, one can write them at any time.
- `.gcno` files are made when translating, and contain the plan of the program. `.gcda` files are made when running, and contain the numbers. Both must come from the same build.
- For a chip, the counters need memory, and there is no file system. GCC offers `-fprofile-info-section` for that. The numbers are then sent over a cable.
- `__sanitizer_cov_trace_pc` must not be instrumented itself. Otherwise, it would call itself without end. That is why `fuzz.c` was translated *without* the option.
- The names with two underscores at the beginning are reserved for the compiler and the library. We define them only because GCC and AddressSanitizer document them for this purpose.

## Exercises [Core]

Save your answers in `my-work/12-06/`, and check them from there with
`python3 ../../tools/try.py 12-06 1`.

::: exercise 1 Predict, then change
This program counts by hand how often each place is reached. What does it print?

```c file=ex1-start.c
#include <stdio.h>

static int hits[3];

static int sign(int x)
{
    hits[0]++;
    if (x < 0) {
        hits[1]++;
        return -1;
    }
    hits[2]++;
    return x > 0;
}

int main(void)
{
    sign(5);
    sign(7);
    for (int i = 0; i < 3; i++) {
        printf("place %d: %d\n", i, hits[i]);
    }
    return 0;
}
```

```output for=ex1-start.c predict
place 0: 2
place 1: 0
place 2: 2
```

One place was never reached. Save the program as `ex1.c`. Add calls so that every place is reached, *and* so that `x > 0` was once true and once false. If a place was never reached, print `NEVER` in place of the number. (Try it before you add the calls.) At the end, print how many places were covered. With one call for each missing case, the output is:

```
place 0: 4
place 1: 1
place 2: 3
3 of 3 places covered
```

::: hint
Which numbers have not been tried yet? There are three classes: negative, zero, positive.
:::

::: solution
```c file=ex1.c flags="-Wshadow -Wconversion"
#include <stdio.h>

enum { PLACES = 3 };

static int hits[PLACES];

static int sign(int x)
{
    hits[0]++;
    if (x < 0) {
        hits[1]++;
        return -1;
    }
    hits[2]++;
    return x > 0;
}

int main(void)
{
    int covered = 0;

    sign(5);
    sign(7);
    sign(-3);
    sign(0);
    for (int i = 0; i < PLACES; i++) {
        if (hits[i] > 0) {
            printf("place %d: %d\n", i, hits[i]);
            covered++;
        } else {
            printf("place %d: NEVER\n", i);
        }
    }
    printf("%d of %d places covered\n", covered, PLACES);
    return 0;
}
```

```output for=ex1.c
place 0: 4
place 1: 1
place 2: 3
3 of 3 places covered
```

`sign(0)` reaches no new *line*. Only the branch coverage would show that it was missing. And 0 is the most important test of all here.
:::
:::

::: exercise 2 Complete the reader of the report
A line in a `.gcov` file has the form `COUNT:LINE:SOURCE`, with spaces in front. The count is a number (with a `*` behind it if only a part of the line was reached), `-` for a line without code, or `#####` for one that was never carried out. Complete the function `parse_line`. It hands back `LINE_NONE`, `LINE_COVERED` or `LINE_MISSED`, and stores the number of the line. Save the program as `ex2.c`.

```c file=ex2-starter.c starter input="        -:    1:#include <stdio.h>\n        3:    7:    if (x < 0) {\n    #####:    8:        return -1;\n       2*:    9:    }\n"
#include <stdio.h>
#include <string.h>

enum line_kind { LINE_NONE, LINE_COVERED, LINE_MISSED };

static enum line_kind parse_line(const char *text, int *number)
{
    /* your code here */
    return LINE_NONE;
}

int main(void)
{
    char line[500] = "";
    int covered = 0;
    int missed = 0;

    while (fgets(line, sizeof line, stdin) != NULL) {
        int number = 0;
        enum line_kind kind = parse_line(line, &number);

        if (kind == LINE_COVERED) {
            covered++;
        } else if (kind == LINE_MISSED) {
            missed++;
            printf("never: line %d\n", number);
        }
    }
    printf("%d of %d lines\n", covered, covered + missed);
    return 0;
}
```

For the four lines

```
        -:    1:#include <stdio.h>
        3:    7:    if (x < 0) {
    #####:    8:        return -1;
       2*:    9:    }
```

it should print `never: line 8` and `2 of 3 lines`.

::: hint
`sscanf(text, " %19[^:]:%d:", count, number)` reads both parts.
:::

::: solution
```c file=ex2.c flags="-Wshadow -Wconversion" input="        -:    1:#include <stdio.h>\n        3:    7:    if (x < 0) {\n    #####:    8:        return -1;\n       2*:    9:    }\n"
#include <stdio.h>
#include <string.h>

enum line_kind { LINE_NONE, LINE_COVERED, LINE_MISSED };

static enum line_kind parse_line(const char *text, int *number)
{
    char count[20] = "";

    if (sscanf(text, " %19[^:]:%d:", count, number) != 2
        || strcmp(count, "-") == 0) {
        return LINE_NONE;
    }
    return count[0] == '#' ? LINE_MISSED : LINE_COVERED;
}

int main(void)
{
    char line[500] = "";
    int covered = 0;
    int missed = 0;

    while (fgets(line, sizeof line, stdin) != NULL) {
        int number = 0;
        enum line_kind kind = parse_line(line, &number);

        if (kind == LINE_COVERED) {
            covered++;
        } else if (kind == LINE_MISSED) {
            missed++;
            printf("never: line %d\n", number);
        }
    }
    printf("%d of %d lines\n", covered, covered + missed);
    return 0;
}
```

```output for=ex2.c
        -:    1:#include <stdio.h>
        3:    7:    if (x < 0) {
    #####:    8:        return -1;
never: line 8
       2*:    9:    }
2 of 3 lines
```

Try it with the real report: `./ex2 < command.c.gcov`.
:::
:::

::: exercise 3 Repair what the fuzzer has found
Repair `command_parse`. The name may have at most 7 characters. A longer one makes the whole command invalid. There is a second mistake that a fuzzer does not find, because nothing crashes: `set volume=`, without a number, gives 0, although the comment demands a number. The tests in `main` stay as they are. Save the program as `ex3.c`. It should print `all tests passed`.

```c file=ex3-starter.c starter
#include <stdio.h>
#include <string.h>

static int command_parse(const char *text, size_t length)
{
    char name[8];
    size_t used = 0;
    int number = 0;

    if (length < 4 || memcmp(text, "set ", 4) != 0) {
        return -1;
    }

    size_t i = 4;

    while (i < length && text[i] != '=') {
        name[used] = text[i];
        used++;
        i++;
    }
    if (i == length || used == 0 || name[0] == ' ') {
        return -1;
    }
    for (i++; i < length; i++) {
        if (text[i] < '0' || text[i] > '9' || number > 9999) {
            return -1;
        }
        number = number * 10 + (text[i] - '0');
    }
    return number;
}

int main(void)
{
    static const struct {
        const char *text;
        int expected;
    } cases[] = {
        {"set volume=30", 30}, {"set a=0", 0}, {"set abcdefg=99999", 99999},
        {"set abcdefgh=1", -1}, {"set aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa=1", -1},
        {"set volume=", -1}, {"set volume", -1}, {"set =5", -1},
        {"set  =5", -1}, {"set a=3x", -1}, {"set a=100000", -1},
        {"set", -1}, {"", -1}, {"get a=1", -1},
    };
    int failures = 0;

    for (size_t i = 0; i < sizeof cases / sizeof cases[0]; i++) {
        int got = command_parse(cases[i].text, strlen(cases[i].text));

        if (got != cases[i].expected) {
            printf("\"%s\": %d\n", cases[i].text, got);
            failures++;
        }
    }
    if (failures == 0) {
        printf("all tests passed\n");
    }
    return failures == 0 ? 0 : 1;
}
```

::: hint
Is the array `name` needed at all? What does the function still use it for?
:::

::: hint
Behind the `=`, there must be at least one character. When can you check that?
:::

::: solution
```c file=ex3.c flags="-Wshadow -Wconversion"
#include <stdio.h>
#include <string.h>

enum { LONGEST_NAME = 7 };

static int command_parse(const char *text, size_t length)
{
    int number = 0;

    if (length < 4 || memcmp(text, "set ", 4) != 0) {
        return -1;
    }

    size_t i = 4;

    while (i < length && text[i] != '=') {
        i++;
    }

    size_t name_length = i - 4;

    if (i == length || name_length == 0 || name_length > LONGEST_NAME
        || text[4] == ' ' || i + 1 == length) {
        return -1;
    }
    for (i++; i < length; i++) {
        if (text[i] < '0' || text[i] > '9' || number > 9999) {
            return -1;
        }
        number = number * 10 + (text[i] - '0');
    }
    return number;
}

int main(void)
{
    static const struct {
        const char *text;
        int expected;
    } cases[] = {
        {"set volume=30", 30}, {"set a=0", 0}, {"set abcdefg=99999", 99999},
        {"set abcdefgh=1", -1}, {"set aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa=1", -1},
        {"set volume=", -1}, {"set volume", -1}, {"set =5", -1},
        {"set  =5", -1}, {"set a=3x", -1}, {"set a=100000", -1},
        {"set", -1}, {"", -1}, {"get a=1", -1},
    };
    int failures = 0;

    for (size_t i = 0; i < sizeof cases / sizeof cases[0]; i++) {
        int got = command_parse(cases[i].text, strlen(cases[i].text));

        if (got != cases[i].expected) {
            printf("\"%s\": %d\n", cases[i].text, got);
            failures++;
        }
    }
    if (failures == 0) {
        printf("all tests passed\n");
    }
    return failures == 0 ? 0 : 1;
}
```

```output for=ex3.c
all tests passed
```

The best repair is often the one that *removes* something: without the copy, there is no array that could overflow. The second mistake shows the limits of fuzzing. Only somebody who has read the comment can find it.
:::
:::

::: exercise 4 From an empty file
Write a blind fuzzer, `ex4.c`. It looks for an input for which this function hands back `false`, although it should always hand back `true`. The function doubles a number and halves it again, in a strange way:

```c
static bool survives(unsigned char x)
{
    unsigned char doubled = (unsigned char)(x * 2);

    return doubled / 2 == x;
}
```

- First, try chance: with `srand(1)`, call `survives` with `rand() % 256`, until it hands back `false`. Print `found something`.
- Then make the input *small*: look for the smallest number for which it fails, and print `smallest: N`.
- Then try all 256 values, and print `N of 256 fail`.

::: hint
For the second part, you need no trick. Begin at 0.
:::

::: hint
With `unsigned char`, a loop `for (unsigned char x = 0; x < 256; x++)` never ends. Take an `int`.
:::

::: solution
```c file=ex4.c flags="-Wshadow -Wconversion"
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

enum { VALUES = 256 };

static bool survives(unsigned char x)
{
    unsigned char doubled = (unsigned char)(x * 2);

    return doubled / 2 == x;
}

int main(void)
{
    int failures = 0;
    int smallest = 0;

    srand(1);
    while (survives((unsigned char)(rand() % VALUES))) {
        /* go on until one fails */
    }
    printf("found something\n");

    while (survives((unsigned char)smallest)) {
        smallest++;
    }
    printf("smallest: %d\n", smallest);

    for (int x = 0; x < VALUES; x++) {
        if (!survives((unsigned char)x)) {
            failures++;
        }
    }
    printf("%d of %d fail\n", failures, VALUES);
    return 0;
}
```

```output for=ex4.c
found something
smallest: 128
128 of 256 fail
```

128 is the first value whose double no longer fits into 8 bits. With only 256 possible inputs, one does not need chance at all: try *all* of them. For functions with one byte, that is the best test there is.
:::
:::

::: challenge 5 A fuzzer that climbs
Here is a lock. It opens only for one word, but tells you how far you have come:

```c
/* How many characters are right, from the beginning? */
static int steps(const char *word)
{
    static const char secret[] = "sesame";
    int n = 0;

    while (secret[n] != '\0' && word[n] == secret[n]) {
        n++;
    }
    return n;
}
```

This is what the coverage tells a fuzzer. Write `ex5.c`, which opens the lock twice, both times with small letters and words of 6 characters:

1. **Climbing**: begin with `aaaaaa`. In each attempt, replace *one* randomly chosen character by a random letter. If the new word gets further than the old one, or just as far, keep it. Otherwise, take the old one again.
2. **Blind**: in each attempt, 6 new random letters. Give up after a million attempts.

Do not use the secret word in your program, only `steps(word) == 6`. Since the number of attempts depends on chance, print only these lines, and take `srand(1)`:

```
climbing: sesame, fewer than 10000 attempts
blind: gave up
```

::: hint
Two arrays: the best word so far, and the attempt. Copy the first into the second, and change one character.
:::

::: hint
How many different words with 6 letters are there? 26 to the power of 6 are more than 300 million.
:::

::: solution
```c file=ex5.c flags="-Wshadow -Wconversion"
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { LENGTH = 6, LIMIT = 1000000 };

/* How many characters are right, from the beginning? */
static int steps(const char *word)
{
    static const char secret[] = "sesame";
    int n = 0;

    while (secret[n] != '\0' && word[n] == secret[n]) {
        n++;
    }
    return n;
}

static char any_letter(void)
{
    return (char)('a' + rand() % 26);
}

/* Hands back the number of attempts. */
static long climb(char best[LENGTH + 1])
{
    long attempts = 0;

    while (steps(best) < LENGTH) {
        char word[LENGTH + 1] = "";

        strcpy(word, best);
        word[rand() % LENGTH] = any_letter();
        if (steps(word) >= steps(best)) {
            strcpy(best, word);
        }
        attempts++;
    }
    return attempts;
}

static bool guess_blindly(void)
{
    for (long i = 0; i < LIMIT; i++) {
        char word[LENGTH + 1] = "";

        for (int k = 0; k < LENGTH; k++) {
            word[k] = any_letter();
        }
        if (steps(word) == LENGTH) {
            return true;
        }
    }
    return false;
}

int main(void)
{
    char word[LENGTH + 1] = "aaaaaa";

    srand(1);

    long attempts = climb(word);

    printf("climbing: %s, %s\n", word,
           attempts < 10000 ? "fewer than 10000 attempts" : "many attempts");
    printf("blind: %s\n", guess_blindly() ? "opened" : "gave up");
    return 0;
}
```

```output for=ex5.c
climbing: sesame, fewer than 10000 attempts
blind: gave up
```

A little information after each attempt makes the difference between a second and years. This is also the reason why a real password check must never tell how many characters were right, not even by the *time* that it takes. You know such an attack from [Strings by hand](05-06-strings-by-hand.md).
:::
:::

## Quiz [Core]

```quiz
Q: What does `#####` mean in a `.gcov` file?
- [ ] There is a mistake in this line :: `gcov` does not look for mistakes.
- [x] No test has ever carried out this line :: Yes. Ask whether that is all right.
- [ ] This line contains no code :: For that, there is a `-`.
why: The white areas on the map are the interesting ones.

Q: Why does a fuzzer keep inputs that reach a new place?
- [ ] Because they crash the program :: Those that crash are saved separately, as a find.
- [x] So that it can go on from there, and need not guess everything at once :: Yes: first `s`, then `se`, then `set`.
- [ ] So that no input is tried twice :: This can happen, and does not matter.
why: Step by step: 95 + 95 + 95 attempts in place of 95 × 95 × 95.

Q: A fuzzer has been running for a week, and has found nothing. What do you know?
- [ ] The function always gives the right result :: It has not checked any result.
- [ ] Nothing at all :: This would be too little. Many millions of inputs have not led to a crash.
- [x] It is less likely now that a simple input crashes it :: Yes. It is a good sign, and not a proof.
why: Fuzzers look for collapses, and only tests know what is right.

Q: Why does one build with sanitizers for fuzzing?
- [x] Many overruns do not crash by themselves. The sanitizer makes them visible :: Yes. Without it, the fuzzer would overlook them.
- [ ] The program becomes faster :: It becomes slower. This is worth it.
- [ ] The fuzzer needs them for the coverage :: This comes from a different option.
why: What nobody notices, nobody can find.

Q: Which function is the best candidate for a fuzzer?
- [ ] one that calculates the average of a list that was already checked :: Its input comes from your own program.
- [x] one that takes apart a message from the network :: Yes. There, strangers decide what comes in.
- [ ] `main` :: It has too many tasks at once. Fuzz the function that gets the bytes.
why: Wherever data comes from outside, somebody will send nonsense, by accident or on purpose.
```

## Summary [Core]

::: summary
- `--coverage` and `gcov` show which lines and branches no test has reached.
- Low coverage is bad news. High coverage is no proof of anything.
- A fuzzer invents inputs, and looks for crashes. Sanitizers and assertions are its eyes.
- With the coverage as a guide, it learns step by step. Blind chance does not get anywhere.
- Fuzz whatever reads data from strangers.
- Each input that was found becomes a test.

| To do this | Write this |
|---|---|
| build in counters | `gcc -O0 --coverage test.c file.c -o test` |
| report for `file.c` | `gcov test-file.gcda`, then read `file.c.gcov` |
| branches as well | `gcov -b` |
| begin anew | `rm -f *.gcda` |
| never carried out | `grep '#####' file.c.gcov` |
| calls at each branch | `-fsanitize-coverage=trace-pc` |
| with Clang | `clang -g -fsanitize=fuzzer,address` |
:::

All methods up to now had to *run* the program. But some mistakes can be seen without that, only by reading: a forgotten `free` in a rare case, a `NULL` that is followed three functions later. Human readers get tired. In the next chapter, you hire some that do not.
