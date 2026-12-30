# Unit testing

You have written a function that turns a text such as `1:30` into minutes. You call it with `1:30`, and get 90. It works!

Does it? What about `0:05`? What about `1:5`, and `1:60`, and `:30`? What about an empty text, `1:30x`, and `99999999999:00`? You have tested *one* value, and there are endlessly many. Which ones should you try, and how do you make sure that they still work in half a year, after somebody has "only quickly changed something"?

This is what it looks like when somebody has thought about it:

```console
$ gcc -std=c17 test_duration.c duration.c -o test_duration
$ ./test_duration
duration: 56 checks, 0 failed
```

The program has tried 28 different texts, and has asked two questions about each one, all in a thousandth of a second. From now on, one can ask them after each change.

You know `assert` for tests since Part 4. In this chapter, you build a small test tool that does not stop at the first mistake, and that says *which* value came out. And you learn the more difficult part: which questions are worth asking.

::: goals
- Write a test that names the function, the case, and both values if it fails
- Build a tiny test runner in one header
- Find the cases in which mistakes like to hide
- Write functions in such a way that one can test them, also those that need a sensor or a clock
:::

## What a unit test is [Core]

A **unit test** is a small program that calls one part of your program, a "unit", mostly a single function, and compares the result with the one that is expected. It has always the same three steps:

1. **Prepare**: put the input together.
2. **Act**: call the function, once.
3. **Compare**: is the result what it should be?

A good test is **fast** (thousands per second), so that one really runs it all the time. It is **independent** of others: the order does not matter, and it needs no network and no file that happens to be there. And it is **clear**: if it fails, one knows at once what is broken.

Our example is this function. Its comment is its *contract*, and the tests check whether it is kept:

```c file=duration.h
#ifndef DURATION_H
#define DURATION_H

#include <stdbool.h>

/* Reads "H:MM" or "M", as in "1:30" or "90". At most 24 hours in total.
   false if the text is anything else. Then, *minutes stays as it is. */
bool duration_parse(const char *text, int *minutes);

#endif
```

## A tiny test runner [Core]

`assert` has three weaknesses as a test tool. It stops at the first mistake, so you do not learn about the second. It shows the condition, but not the values. And with `NDEBUG`, it disappears. A tool of our own does better, and fits into one header:

```c file=check.h
#ifndef CHECK_H
#define CHECK_H

#include <stdio.h>
#include <string.h>

static int check_count = 0;
static int check_failures = 0;

static inline void check_report(int ok, const char *file, int line)
{
    check_count++;
    if (!ok) {
        check_failures++;
        printf("%s:%d: FAILED: ", file, line);
    }
}

/* Is the condition true? */
#define CHECK(condition) \
    do { \
        int ok_ = (condition) ? 1 : 0; \
        check_report(ok_, __FILE__, __LINE__); \
        if (!ok_) { \
            printf("%s\n", #condition); \
        } \
    } while (0)

/* Are the two whole numbers equal? Prints both if not. */
#define CHECK_INT(expected, actual) \
    do { \
        long long want_ = (expected); \
        long long got_ = (actual); \
        check_report(want_ == got_, __FILE__, __LINE__); \
        if (want_ != got_) { \
            printf("%s is %lld, expected %lld\n", #actual, got_, want_); \
        } \
    } while (0)

/* At the end of main: return check_result("name"); */
static inline int check_result(const char *name)
{
    printf("%s: %d checks, %d failed\n", name, check_count, check_failures);
    return check_failures == 0 ? 0 : 1;
}

#endif
```

There is nothing in it that you do not know. `#condition` makes a text out of the condition, `__FILE__` and `__LINE__` name the place, and each argument is *evaluated* exactly once. (`#actual` only makes a text out of it.) The most important line is the last one: the result becomes the exit status. So `make`, CTest and `git bisect run` understand it, too.

Now to the tests. First the function itself is only a shell, which always says no:

```c file=empty.c part
#include "duration.h"

bool duration_parse(const char *text, int *minutes)
{
    (void)text;
    (void)minutes;
    return false;
}
```

```c file=first_test.c with="empty.c" broken exit=1
#include "check.h"
#include "duration.h"

int main(void)
{
    int minutes = -1;

    CHECK(duration_parse("1:30", &minutes));
    CHECK_INT(90, minutes);
    CHECK(!duration_parse("hello", &minutes));
    return check_result("duration");
}
```

```output for=first_test.c
first_test.c:8: FAILED: duration_parse("1:30", &minutes)
first_test.c:9: FAILED: minutes is -1, expected 90
duration: 3 checks, 2 failed
```

(It was built with `gcc -std=c17 first_test.c empty.c -o first_test`: always the test file, and the file with the function.) Two of three fail, and that is good news: now we know that the test *can* fail. Look at how much each line says: the place, the expression, the value that came out, and the one that was expected.

Beginning with the test is a method of its own, **test-driven development**. One writes a test that fails, then just enough code so that it passes, then the next test.

```flow alt="Write a test. Does it fail? No: it tests nothing new, or it is wrong. Yes: write just enough code. Do all tests pass? No: repair the code. Yes: tidy up, and write the next test."
Write a test for the next small step -> Does it fail? -yes-> Write just enough code -> Do *all* tests pass? -yes-> Tidy up, and go on with the next step [good]
Does it fail? -no-> It tests nothing new, or it is wrong [bad]
Do *all* tests pass? -no-> Repair the code, and not the test
```

Whether you do that always, is a matter of taste. But one advantage is certain: you think about what the function should *do*, before you think about *how*.

Here is the function. The helper `read_number` reads a number, and moves the pointer of its caller behind it. (That is why it gets a pointer to a pointer.) It begins with -1, so that "there was no digit at all" can be told apart from 0. And `text - start != 2` demands exactly two digits behind the colon:

```c file=duration.c part
#include "duration.h"

#include <ctype.h>

enum { LONGEST = 24 * 60 };

/* Reads digits, and moves *text behind them. -1 if there are none,
   or if the number is larger than LONGEST. */
static int read_number(const char **text)
{
    int number = -1;

    while (isdigit((unsigned char)**text)) {
        number = (number < 0 ? 0 : number) * 10 + (**text - '0');
        if (number > LONGEST) {
            return -1;
        }
        (*text)++;
    }
    return number;
}

bool duration_parse(const char *text, int *minutes)
{
    int total = read_number(&text);

    if (total < 0) {
        return false;
    }
    if (*text == ':') {
        text++;

        const char *start = text;
        int rest = read_number(&text);

        if (rest < 0 || rest > 59 || text - start != 2) {
            return false;
        }
        total = total * 60 + rest;
    }
    if (*text != '\0' || total > LONGEST) {
        return false;
    }
    *minutes = total;
    return true;
}
```

## Which cases? [Core]

Nobody can try all inputs. But mistakes are not spread evenly. They like certain places, and one can learn where these are.

**1. Classes.** Divide the inputs into groups that the function treats in the *same* way. `45`, `46` and `47` go the same way through the program. One of them is enough. But `45` (only minutes), `1:30` (hours and minutes) and `hello` (nothing) are three classes. Take at least one of each.

**2. Borders.** Between two classes lies a border, and most mistakes are directly beside it: `<` in place of `<=`, one too many, one too few. So test on *both* sides of each border: 59 and 60 minutes, 24:00 and 24:01.

**3. The special ones.** This list fits nearly every function. Go through it each time:

| Kind of input | Try |
|---|---|
| a number | 0, 1, -1, the smallest and the largest that is allowed, one beyond |
| a text | empty, one character, very long, spaces, only half of what is expected, something behind it |
| a list | empty, one element, two, all equal, already sorted, sorted backwards |
| a pointer | may it be `NULL`? If yes, try it. |
| a file | missing, empty, without a new line at the end, damaged in the middle |
| a time | midnight, 29 February, 31 December, change to summer time |

**4. What once was broken.** Each mistake that you find gets a test, before you repair it.

For our function, this results in quite a list. So that it does not become a hundred lines of the same kind, one writes a **table**. Each line is a case:

```c file=test_duration.c with="duration.c"
#include "check.h"
#include "duration.h"

/* Every good text, with its minutes. */
static void test_good(void)
{
    static const struct {
        const char *text;
        int minutes;
    } cases[] = {
        {"0", 0}, {"45", 45}, {"90", 90}, {"1440", 1440},
        {"0:00", 0}, {"0:05", 5}, {"1:30", 90}, {"1:59", 119},
        {"01:30", 90}, {"24:00", 1440},
    };

    for (size_t i = 0; i < sizeof cases / sizeof cases[0]; i++) {
        int minutes = -1;

        bool accepted = duration_parse(cases[i].text, &minutes);

        if (!accepted || minutes != cases[i].minutes) {
            printf("problem with \"%s\":\n", cases[i].text);
        }
        CHECK(accepted);
        CHECK_INT(cases[i].minutes, minutes);
    }
}

/* Every bad text must be refused, and must not touch the result. */
static void test_bad(void)
{
    static const char *const cases[] = {
        "", ":", ":30", "1:", "1:5", "1:60", "1:300", "24:01", "1441",
        "-5", " 5", "5 ", "1:30x", "1:3a", "1:30:00", "hello",
        "99999999999:00", "0:0000000030",
    };

    for (size_t i = 0; i < sizeof cases / sizeof cases[0]; i++) {
        int minutes = 7;

        bool accepted = duration_parse(cases[i], &minutes);

        if (accepted || minutes != 7) {
            printf("problem with \"%s\":\n", cases[i]);
        }
        CHECK(!accepted);
        CHECK_INT(7, minutes);
    }
}

int main(void)
{
    test_good();
    test_bad();
    return check_result("duration");
}
```

```output for=test_duration.c
duration: 56 checks, 0 failed
```

Look at the trick in `test_bad`: `minutes` begins with 7, and must still be 7 afterwards. So the test also checks the second half of the contract, "then, `*minutes` stays as it is". Such promises are easily forgotten when somebody changes the function.

How good is this test? Put a mistake into the function, and see whether somebody notices it. Here, `59` becomes `60`:

```console match="problem with \"1:60\"[\s\S]*FAILED[\s\S]*2 failed"
$ sed 's/rest > 59/rest > 60/' duration.c > wrong.c
$ gcc -std=c17 test_duration.c wrong.c -o test_wrong && ./test_wrong
problem with "1:60":
test_duration.c:46: FAILED: !accepted
test_duration.c:47: FAILED: minutes is 120, expected 7
duration: 56 checks, 2 failed
```

(The line in front of the messages names the text. Otherwise, one would not know which of the 28 it was, because all of them stand in the same line of the source text.) One single text has seen the mistake, exactly the one on the border. Without `1:60` in the table, all would have been green. This is a good way to examine your own tests, and it even has a name, *mutation testing*.

::: mental-model The net with 28 threads
Your tests are a net that you stretch under the program. Each case is a thread. A mistake that touches a thread is caught. One that fits between two threads falls through.

You cannot make the net so dense that nothing gets through. But you can put the threads where something usually falls: at the borders. And if something has fallen through, you stretch a new thread exactly there.

**Where this breaks down:** a net catches things of which one knows that they should not fall. If you yourself believe that `1:60` is allowed, you write a test that demands the mistake. Tests check the program against your ideas, and not your ideas against the world.
:::

```quiz
Q: A shop gives a discount from 100 euros on. Which three amounts are the best tests?
- [ ] 50, 150, 1000 :: They lie far away from the border. `>` in place of `>=` would stay unnoticed.
- [x] 99.99, 100, 100.01 :: Yes. Directly below, exactly on, and directly above the border.
- [ ] 100, 200, 300 :: All of them get the discount. Nobody checks whether 99.99 gets none.
why: "From 100 on" and "above 100" differ in a single value.
```

::: bug-story The twenty-first field
On 19 July 2024, computers all over the world showed a blue screen, and did not start any more: at airports, in hospitals, in banks. Microsoft counted about 8.5 million of them. More than 5000 flights were cancelled on this day alone. The cause was a protection program against attacks, made by the company CrowdStrike. It runs deep inside of Windows, and gets new rules several times a day.

Later, the company described exactly what had happened:

1. A rule describes what a suspicious event on the computer looks like. Rules of a new kind had 21 fields, one for each property of the event. But for each event, the program collected only 20 properties. Nobody noticed the difference.
2. When something happens, the program compares each field of the rule with the property that belongs to it. A field can contain a text, or a *wildcard*, which means "anything is fine here". With a wildcard, the program does not look at the value at all.
3. In all tests, there was a wildcard in the field number 21. So the missing value was never read, and all tests passed. The first rules that were delivered had a wildcard there, too. For months, everything went well.
4. On 19 July came the first rule with a real text in field 21. Now the program wanted to compare, and read the 21st element of an array with 20 elements.
5. It was an access beyond the end of an array, deep in the operating system. Windows stopped at once. And because the program is loaded at each start, the computer crashed again at each start.

It was the simplest mistake in this whole book. The tests were there. But for one field, they had only the convenient case, and never the other class: "a value that is really looked at". The company promised three things afterwards: a check of the index while running, tests with a real value for *each* field, and new rules first for a few computers, and not for all at once.
:::

## Code that lets itself be tested [Core]

Some functions are easy to test: numbers in, number out. Others seem impossible:

```c
void control_heating(void)
{
    double t = read_sensor();               /* needs the hardware */
    time_t now = time(NULL);                /* different each time */

    if (t < 18.0 && localtime(&now)->tm_hour >= 6) {
        switch_heating(1);                  /* the real heating! */
    }
}
```

How do you test what happens at 5 in the morning at 17 degrees? The problem is not the test. It is the function: it fetches everything itself, and it does everything itself. There are two remedies.

**Separate deciding from doing.** The interesting part is the decision. Put it into a function of its own that gets everything as parameters:

```c
bool heating_wanted(double temperature, int hour);
```

Now it is a one-line test: `CHECK(!heating_wanted(17.0, 5));`. You know this idea from your thermostat. The function that is left, which reads and switches, has hardly any logic. In it, not much can go wrong.

**Make the outside exchangeable.** Sometimes, the conversation with the outside *is* the interesting part: "if the sensor does not answer, try three times." Then one does not call the sensor directly, but through a function pointer. The real program puts in the real sensor, and the test a **fake**, which does what the test wants:

```c file=retry.c
#include <stdbool.h>

#include "check.h"

/* Everything that reads a value looks like this. */
typedef bool read_function(void *context, int *value);

/* Tries it up to three times. */
static bool read_patiently(read_function *read, void *context, int *value)
{
    for (int i = 0; i < 3; i++) {
        if (read(context, value)) {
            return true;
        }
    }
    return false;
}

/* A sensor for the test: fails a certain number of times, and then
   delivers 215, so 21.5 degrees. */
struct fake_sensor {
    int failures_left;
    int calls;
};

static bool fake_read(void *context, int *value)
{
    struct fake_sensor *fake = context;

    fake->calls++;
    if (fake->failures_left > 0) {
        fake->failures_left--;
        return false;
    }
    *value = 215;
    return true;
}

int main(void)
{
    struct fake_sensor good = {.failures_left = 0};
    struct fake_sensor shaky = {.failures_left = 2};
    struct fake_sensor dead = {.failures_left = 99};
    int value = 0;

    CHECK(read_patiently(fake_read, &good, &value));
    CHECK_INT(1, good.calls);

    value = 0;                          /* not still from the last test */
    CHECK(read_patiently(fake_read, &shaky, &value));
    CHECK_INT(3, shaky.calls);
    CHECK_INT(215, value);

    CHECK(!read_patiently(fake_read, &dead, &value));
    CHECK_INT(3, dead.calls);
    return check_result("retry");
}
```

```output for=retry.c
retry: 7 checks, 0 failed
```

With a real sensor, you would have to wait until it fails exactly twice. The fake does it on command. It also counts how often it was called. So the test finds out that the program does not go on asking when it already has an answer.

(`void *context` is the pattern from [void pointers](06-09-void-pointers.md): the function pointer gets a companion with its data.)

::: tip Hard to test means badly divided
If you do not know how to test a function, do not look for a better test tool. Look at the function. Mostly it does three things at once. As soon as you divide it, each part is easy to test, and also easier to read and to use again.
:::

::: in-firmware Most of the firmware is tested without a chip
Professional teams run their tests on the PC, hundreds of times a day. The calculating part is built with the normal GCC and sanitizers. For the hardware, there is a thin layer with functions such as "switch this pin on" and "read this sensor". In the tests, a fake takes its place, and remembers what was switched on and when.

So one can test cases that one would never dare to try with the real device: the sensor breaks while the motor is running, the voltage drops in the middle of saving. What remains for the test on the real chip is only the thin layer itself, and the question whether the timing is right.
:::

## With CTest [Core]

Each test program is a program with an exit status. So it fits directly into what you know from [CMake options, tests and presets](11-09-cmake-options-tests-presets.md):

```cmake file=CMakeLists.txt
cmake_minimum_required(VERSION 3.21)
project(duration LANGUAGES C)

set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

enable_testing()

foreach(name duration)
    add_executable(test_${name} test_${name}.c ${name}.c)
    target_compile_options(test_${name} PRIVATE -Wall -Wextra)
    add_test(NAME ${name} COMMAND test_${name})
endforeach()
```

```console setup="export CLICOLOR=0" match="Test #1: duration \.+ +Passed[\s\S]*100% tests passed"
$ cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug > /dev/null
$ cmake --build build > /dev/null
$ ctest --test-dir build | grep -E 'Test #|tests passed'
1/1 Test #1: duration .........................   Passed    0.00 sec
100% tests passed, 0 tests failed out of 1
```

`foreach` repeats the lines for each name. For the next module, you only add its name to the list. A usual habit is: one test file for each module, with the name `test_` in front.

## Mistakes everyone makes [Core]

::: mistake A test that repeats the calculation
```c
CHECK_INT(hours * 60 + rest, to_minutes(hours, rest));
```

**What you see:** it always passes.

**Why this is worthless:** the test contains the same formula as the function. If you believe that an hour has 6 minutes, the mistake is in both, and they agree with each other.

**Fixed:** write down the result as a *number* that you have worked out in another way: `CHECK_INT(90, to_minutes(1, 30));`

**How to avoid it:** in a test, there should be as few calculations, loops and `if`s as possible. It must be so simple that one sees that it is right.
:::

::: mistake Testing how, and not what
Somebody checks that `list_add` puts the new element at index 3 of the inner array.

**What you see:** the test passes. Later, somebody improves the module, and now uses a linked list. Everything works as before, but forty tests fail.

**Why:** the tests have looked into the inside. But there is no index 3 in the contract.

**Fixed:** test what the header promises: after `list_add(&l, 7)`, `list_contains(&l, 7)` is true, and the count has gone up by one.

**How to avoid it:** a test includes the header, and not the `.c` file. If it needs something that is not in the header, ask whether you are testing the right thing.
:::

Some shorter ones:

- **Only the good cases.** Errors are handled in code, too, and this code is hardly ever carried out. That is why the worst mistakes sit there.
- **Tests that depend on each other.** If test 2 needs the file that test 1 has written, it fails alone.
- **Correcting the test when it fails,** without understanding why. Perhaps it is right, and the program is not.
- **`CHECK_INT(actual, expected)` the wrong way round.** The test still works, but the message says the opposite.
- **Comparing `double` with `==`.** Give a tolerance, as in [How floating point works](04-13-how-floating-point-works.md).

::: wondering
**How many tests are enough?** There is no number. A good question is: "If I change something here now, would I dare to deliver it without trying it by hand?" If not, a test is missing.

**Must I test every tiny function?** No. `static` helpers are tested along with the functions that use them. Test what can break, and what would hurt if it broke.

**Should I take a finished framework?** For your own projects, our `check.h` goes a long way. Larger teams use Unity (small, popular in firmware), Criterion, cmocka or Check. They run each test separately, offer more comparisons, and write reports. The ideas are the same.
:::

## Tests with chance [Deeper]

There is a completely different way of finding cases: let the computer invent them. You do not know the right result for a random input. But you often know a **property** that must *always* hold:

- Write and read again: the same thing must come out.
- After sorting, no element is smaller than the one before it, and all elements are still there.
- A fast function gives the same as a slow, simple one.

```c file=property.c with="duration.c"
#include <stdlib.h>

#include "check.h"
#include "duration.h"

int main(void)
{
    srand(1);                           /* always the same "chance" */
    for (int i = 0; i < 10000; i++) {
        int original = rand() % 1441;
        int back = -1;
        char text[40] = "";

        snprintf(text, sizeof text, "%d:%02d", original / 60, original % 60);
        CHECK(duration_parse(text, &back));
        CHECK_INT(original, back);
    }
    return check_result("there and back");
}
```

```output for=property.c
there and back: 20000 checks, 0 failed
```

The fixed seed is important. If a case fails, it must fail again at the next run. If you want new cases each night, take the date as the seed, and *print* it.

This does not replace the table with the borders. `24:00` comes up only by luck here. But it finds combinations of which nobody would have thought. The next chapter goes one step further: there, the computer looks for inputs that lead it into new corners of your program.

## The exact rules [Expert]

- Since `check.h` contains `static` variables, each `.c` file that includes it has counters of its own. A test program therefore consists of *one* test file. For several, one would move the counters into a `check.c`.
- The names `ok_`, `want_` and `got_` end with an underscore, so that they do not collide with variables in the arguments. A name that *begins* with an underscore and a capital letter would be reserved for the compiler.
- With `long long` in `CHECK_INT`, values of `unsigned long long` above `LLONG_MAX` are converted in an implementation-defined way. For them, one needs a macro of its own.
- `_Generic` can choose the right comparison by the type of the argument, so that one single `CHECK_EQ` works for numbers and texts (see [Macros](09-10-macros.md)).

## Exercises [Core]

Save your answers in `my-work/12-05/`, and check them from there with
`python3 ../../tools/try.py 12-05 1`.

::: exercise 1 Predict, then change
This function should say whether a year is a leap year. All four tests pass. What does the program print?

```c file=ex1-start.c
#include <stdbool.h>
#include <stdio.h>

static bool is_leap(int year)
{
    return year % 4 == 0;
}

static int failures = 0;

static void check(int year, bool expected)
{
    if (is_leap(year) != expected) {
        printf("%d: wrong\n", year);
        failures++;
    }
}

int main(void)
{
    check(2023, false);
    check(2024, true);
    check(2000, true);
    check(2027, false);
    printf("%d failed\n", failures);
    return failures == 0 ? 0 : 1;
}
```

```output for=ex1-start.c predict
0 failed
```

But the function is wrong. Years that can be divided by 100 are not leap years, unless they can also be divided by 400. Which test is missing? Save the program as `ex1.c`. Let `check` also count how often it was called. First add tests for 1900 and 2100, and see them fail. Then repair the function. At the end, the program should print `6 checks, 0 failed`.

::: hint
1900 and 2100 can be divided by 4 and by 100, but not by 400. `&&` and `||` can express that.
:::

::: solution
```c file=ex1.c flags="-Wshadow -Wconversion"
#include <stdbool.h>
#include <stdio.h>

static bool is_leap(int year)
{
    return (year % 4 == 0 && year % 100 != 0) || year % 400 == 0;
}

static int checks = 0;
static int failures = 0;

static void check(int year, bool expected)
{
    checks++;
    if (is_leap(year) != expected) {
        printf("%d: wrong\n", year);
        failures++;
    }
}

int main(void)
{
    check(2023, false);
    check(2024, true);
    check(2000, true);
    check(2027, false);
    check(1900, false);
    check(2100, false);
    printf("%d checks, %d failed\n", checks, failures);
    return failures == 0 ? 0 : 1;
}
```

```output for=ex1.c
6 checks, 0 failed
```

There are four classes: not divisible by 4, by 4 only, by 100 but not by 400, and by 400. The old tests had left out the third one. 2000 was even a trap: with the simple, wrong rule, it comes out right.
:::
:::

::: exercise 2 Complete the comparison of texts
Our `check.h` can compare numbers, but not texts. Complete the function `check_text`. If both texts are equal, it only counts. Otherwise, it prints the name, both texts and the place of the first difference, counted from 0. Each of the two may also be `NULL`. This is equal only to another `NULL`, is printed as `NULL` without quotes, and has its first difference at place 0. Save the program as `ex2.c`.

```c file=ex2-starter.c starter
#include <stdio.h>
#include <string.h>

static int count = 0;
static int failures = 0;

static void check_text(const char *name, const char *expected, const char *actual)
{
    /* your code here */
}

int main(void)
{
    check_text("greeting", "Hello Ada", "Hello Ada");
    check_text("city", "Kolkata", "Kolkota");
    check_text("short", "abc", "ab");
    check_text("nothing", NULL, NULL);
    check_text("missing", "abc", NULL);
    printf("%d checks, %d failed\n", count, failures);
    return 0;
}
```

It should print:

```
city: expected "Kolkata", got "Kolkota", first difference at 4
short: expected "abc", got "ab", first difference at 2
missing: expected "abc", got NULL, first difference at 0
5 checks, 3 failed
```

::: hint
Two pointers are equal if both are `NULL`. Only if neither is `NULL` may you call `strcmp`.
:::

::: hint
A small function `print_text` that prints either the text with quotes, or `NULL`, saves four cases.
:::

::: solution
```c file=ex2.c flags="-Wshadow -Wconversion"
#include <stdio.h>
#include <string.h>

static int count = 0;
static int failures = 0;

static void print_text(const char *text)
{
    if (text == NULL) {
        printf("NULL");
    } else {
        printf("\"%s\"", text);
    }
}

static void check_text(const char *name, const char *expected, const char *actual)
{
    int place = 0;

    count++;
    if (expected != NULL && actual != NULL) {
        if (strcmp(expected, actual) == 0) {
            return;
        }
        while (expected[place] == actual[place]) {
            place++;
        }
    } else if (expected == actual) {
        return;
    }
    failures++;
    printf("%s: expected ", name);
    print_text(expected);
    printf(", got ");
    print_text(actual);
    printf(", first difference at %d\n", place);
}

int main(void)
{
    check_text("greeting", "Hello Ada", "Hello Ada");
    check_text("city", "Kolkata", "Kolkota");
    check_text("short", "abc", "ab");
    check_text("nothing", NULL, NULL);
    check_text("missing", "abc", NULL);
    printf("%d checks, %d failed\n", count, failures);
    return 0;
}
```

```output for=ex2.c
city: expected "Kolkata", got "Kolkota", first difference at 4
short: expected "abc", got "ab", first difference at 2
missing: expected "abc", got NULL, first difference at 0
5 checks, 3 failed
```

The loop cannot run beyond the end: it is reached only if the texts differ, so at the latest at the end mark of the shorter one.
:::
:::

::: exercise 3 The tests are right, the function is not
`days_in_month` has three mistakes. The tests are all right, and each mistake lets at least one of them fail. Do not change them. Save the repaired program as `ex3.c`. It should print `11 checks, 0 failed`. For a month or year that does not exist (month from 1 to 12, year from 1583 on), the function hands back 0.

```c file=ex3-starter.c starter
#include <stdio.h>

static int days_in_month(int year, int month)
{
    static const int days[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};

    if (month < 0 || month > 12 || year < 1583) {
        return 0;
    }
    if (month == 2 && year % 4 == 0 && year % 100 != 0) {
        return 29;
    }
    return days[month];
}

int main(void)
{
    static const struct {
        int year;
        int month;
        int expected;
    } cases[] = {
        {2027, 1, 31}, {2027, 4, 30}, {2027, 12, 31}, {2027, 2, 28},
        {2028, 2, 29}, {2100, 2, 28}, {2000, 2, 29}, {2027, 0, 0},
        {2027, 13, 0}, {1582, 5, 0}, {1583, 5, 31},
    };
    int count = (int)(sizeof cases / sizeof cases[0]);
    int failures = 0;

    for (int i = 0; i < count; i++) {
        int got = days_in_month(cases[i].year, cases[i].month);

        if (got != cases[i].expected) {
            printf("%d-%02d: %d, expected %d\n", cases[i].year, cases[i].month,
                   got, cases[i].expected);
            failures++;
        }
    }
    printf("%d checks, %d failed\n", count, failures);
    return failures == 0 ? 0 : 1;
}
```

::: hint
Repair one, start the tests, and look at which lines have disappeared. Then the next one.
:::

::: hint
At which index does January stand? And what must therefore happen with month 0?
:::

::: solution
```c file=ex3.c flags="-Wshadow -Wconversion"
#include <stdbool.h>
#include <stdio.h>

static bool is_leap(int year)
{
    return (year % 4 == 0 && year % 100 != 0) || year % 400 == 0;
}

static int days_in_month(int year, int month)
{
    static const int days[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};

    if (month < 1 || month > 12 || year < 1583) {
        return 0;
    }
    if (month == 2 && is_leap(year)) {
        return 29;
    }
    return days[month - 1];
}

int main(void)
{
    static const struct {
        int year;
        int month;
        int expected;
    } cases[] = {
        {2027, 1, 31}, {2027, 4, 30}, {2027, 12, 31}, {2027, 2, 28},
        {2028, 2, 29}, {2100, 2, 28}, {2000, 2, 29}, {2027, 0, 0},
        {2027, 13, 0}, {1582, 5, 0}, {1583, 5, 31},
    };
    int count = (int)(sizeof cases / sizeof cases[0]);
    int failures = 0;

    for (int i = 0; i < count; i++) {
        int got = days_in_month(cases[i].year, cases[i].month);

        if (got != cases[i].expected) {
            printf("%d-%02d: %d, expected %d\n", cases[i].year, cases[i].month,
                   got, cases[i].expected);
            failures++;
        }
    }
    printf("%d checks, %d failed\n", count, failures);
    return failures == 0 ? 0 : 1;
}
```

```output for=ex3.c
11 checks, 0 failed
```

Look at the cases: nearly all of them lie on a border. 1582 and 1583, month 0, 1, 12 and 13, and the three kinds of leap years. With December, the old function even read behind the end of the array.
:::
:::

::: exercise 4 Who finds the wrong ones?
Now you write the *tests*. Here are five versions of a function that should hand back the middle one of three numbers, so the one that stands in the middle when they are sorted. For 5, 5 and 7, this is 5. Only one version is right. Write `static bool accepts(middle_function *middle)`. It tries the function with cases that you choose, and hands back `true` only if all results are right. Take over the five functions exactly as they are. Your program `ex4.c` should print:

```
a: refused
b: refused
c: accepted
d: refused
e: refused
```

```c
typedef int middle_function(int x, int y, int z);

static int a(int x, int y, int z)
{
    (void)x;
    (void)z;
    return y;
}

static int b(int x, int y, int z)
{
    return (x + y + z) / 3;
}

static int c(int x, int y, int z)
{
    if ((x <= y && y <= z) || (z <= y && y <= x)) {
        return y;
    }
    if ((y <= x && x <= z) || (z <= x && x <= y)) {
        return x;
    }
    return z;
}

static int d(int x, int y, int z)
{
    if (x < y) {
        return y < z ? y : (x < z ? z : x);
    }
    return x < z ? x : y;
}

static int e(int x, int y, int z)
{
    if ((x < y && y < z) || (z < y && y < x)) {
        return y;
    }
    if ((y < x && x < z) || (z < x && x < y)) {
        return x;
    }
    return z;
}
```

::: hint
Three different numbers can stand in six orders. Try all of them.
:::

::: hint
One version is right for all six orders. What have you not tried yet? Look at `<` and `<=`.
:::

::: solution
```c file=ex4.c flags="-Wshadow -Wconversion"
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>

typedef int middle_function(int x, int y, int z);

static int a(int x, int y, int z)
{
    (void)x;
    (void)z;
    return y;
}

static int b(int x, int y, int z)
{
    return (x + y + z) / 3;
}

static int c(int x, int y, int z)
{
    if ((x <= y && y <= z) || (z <= y && y <= x)) {
        return y;
    }
    if ((y <= x && x <= z) || (z <= x && x <= y)) {
        return x;
    }
    return z;
}

static int d(int x, int y, int z)
{
    if (x < y) {
        return y < z ? y : (x < z ? z : x);
    }
    return x < z ? x : y;
}

static int e(int x, int y, int z)
{
    if ((x < y && y < z) || (z < y && y < x)) {
        return y;
    }
    if ((y < x && x < z) || (z < x && x < y)) {
        return x;
    }
    return z;
}

static bool accepts(middle_function *middle)
{
    static const struct {
        int x;
        int y;
        int z;
        int expected;
    } cases[] = {
        /* all six orders of three different numbers */
        {1, 5, 100, 5}, {1, 100, 5, 5}, {5, 1, 100, 5},
        {5, 100, 1, 5}, {100, 1, 5, 5}, {100, 5, 1, 5},
        /* two are equal: the small ones, then the large ones */
        {2, 2, 9, 2}, {2, 9, 2, 2}, {9, 2, 2, 2},
        {2, 9, 9, 9}, {9, 2, 9, 9}, {9, 9, 2, 9},
        /* all equal, and negative numbers */
        {4, 4, 4, 4}, {-3, -1, -2, -2},
    };

    for (size_t i = 0; i < sizeof cases / sizeof cases[0]; i++) {
        if (middle(cases[i].x, cases[i].y, cases[i].z) != cases[i].expected) {
            return false;
        }
    }
    return true;
}

int main(void)
{
    static const struct {
        const char *name;
        middle_function *function;
    } versions[] = {{"a", a}, {"b", b}, {"c", c}, {"d", d}, {"e", e}};

    for (size_t i = 0; i < sizeof versions / sizeof versions[0]; i++) {
        printf("%s: %s\n", versions[i].name,
               accepts(versions[i].function) ? "accepted" : "refused");
    }
    return 0;
}
```

```output for=ex4.c
a: refused
b: refused
c: accepted
d: refused
e: refused
```

`d` fails for `{100, 5, 1}` and its like: if `x` is the largest, it always takes `y` or `x`, and never `z`. `e` is right for all six orders, and wrong as soon as two numbers are equal, for example `{2, 2, 9}`. This is why "all different" and "some equal" are two classes.
:::
:::

::: challenge 5 There and back, a thousand times
Write two functions, and a test with chance for them. `bool pack(const char *text, char *out, size_t size)` shortens repetitions: each run of 2 to 9 equal characters becomes the character and the digit. A single character stays without a digit. Longer runs are divided. `aaabccccccccccc` (with eleven `c`) becomes `a3bc9c2`. The text may contain only the letters `a` to `z`. Otherwise, `pack` hands back `false`. `bool unpack(const char *packed, char *out, size_t size)` does the opposite. Both hand back `false` if `out` is too small, and `unpack` also if the input is not a packed text (it begins with a digit, contains `0`, `1`, two digits side by side or other characters).

Then write `ex5.c`, which does this:

1. Pack the argument, print it, unpack it again, and print the result.
2. With `srand(1)`, make 1000 random texts with 0 to 30 characters from `a`, `b` and `c`, and check for each one that it comes back, and that the packed text is not longer than the original.

```
./ex5 aaabccccccccccc
a3bc9c2
aaabccccccccccc
1000 texts, 0 failed
```

200 characters are enough for all arrays. Without exactly one argument, or if `pack` refuses it, for example because of a capital letter, print `Usage: ex5 TEXT` on `stderr`, and hand back 2.

::: hint
Only three different letters, so that repetitions are frequent. With 26 letters, chance would hardly ever make a run of three.
:::

::: hint
When unpacking, look at the character *behind* the letter: is it a digit from 2 to 9? Then it says how often.
:::

::: solution
```c file=ex5.c flags="-Wshadow -Wconversion" args="aaabccccccccccc"
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { LONGEST_RUN = 9, TEXTS = 1000, SIZE = 200 };

static bool is_letter(char c)
{
    return c >= 'a' && c <= 'z';
}

static bool pack(const char *text, char *out, size_t size)
{
    size_t used = 0;

    while (*text != '\0') {
        int run = 1;

        if (!is_letter(*text)) {
            return false;
        }
        while (run < LONGEST_RUN && text[run] == *text) {
            run++;
        }
        if (used + 3 > size) {          /* letter, digit, end mark */
            return false;
        }
        out[used++] = *text;
        if (run > 1) {
            out[used++] = (char)('0' + run);
        }
        text += run;
    }
    if (used >= size) {
        return false;
    }
    out[used] = '\0';
    return true;
}

static bool unpack(const char *packed, char *out, size_t size)
{
    size_t used = 0;

    while (*packed != '\0') {
        char letter = *packed;
        size_t run = 1;

        if (!is_letter(letter)) {
            return false;
        }
        packed++;
        if (*packed >= '2' && *packed <= '9') {
            run = (size_t)(*packed - '0');
            packed++;
        }
        if (run >= size - used) {
            return false;
        }
        memset(out + used, letter, run);
        used += run;
    }
    if (used >= size) {
        return false;
    }
    out[used] = '\0';
    return true;
}

static bool comes_back(const char *text)
{
    char packed[SIZE] = "";
    char back[SIZE] = "";

    return pack(text, packed, sizeof packed)
        && unpack(packed, back, sizeof back)
        && strcmp(text, back) == 0
        && strlen(packed) <= strlen(text);
}

static int test_with_chance(void)
{
    int failures = 0;

    srand(1);
    for (int i = 0; i < TEXTS; i++) {
        char text[31] = "";
        int length = rand() % 31;

        for (int k = 0; k < length; k++) {
            text[k] = "abc"[rand() % 3];
        }
        if (!comes_back(text)) {
            printf("failed: \"%s\"\n", text);
            failures++;
        }
    }
    return failures;
}

int main(int argc, char *argv[])
{
    char packed[SIZE] = "";
    char back[SIZE] = "";

    if (argc != 2 || !pack(argv[1], packed, sizeof packed)
        || !unpack(packed, back, sizeof back)) {
        fprintf(stderr, "Usage: ex5 TEXT\n");
        return 2;
    }
    printf("%s\n%s\n", packed, back);

    int failures = test_with_chance();

    printf("%d texts, %d failed\n", TEXTS, failures);
    return failures == 0 ? 0 : 1;
}
```

```output for=ex5.c
a3bc9c2
aaabccccccccccc
1000 texts, 0 failed
```

```output for=ex5.c args="abc"
abc
abc
1000 texts, 0 failed
```

```output for=ex5.c args="a1" exit=2
Usage: ex5 TEXT
```

The test with chance does not know a single right result. It only knows two properties. But if you forget, for example, that a run can be longer than 9, it finds it within a few texts. Try it out.
:::
:::

## Quiz [Core]

```quiz
Q: What should happen if one of 30 checks fails?
- [ ] The test program stops at once, so that nobody overlooks it :: Then you do not learn whether others fail, too. Two failures together often show the cause.
- [x] It reports the place and both values, goes on, and ends with an exit status other than 0 :: Yes. A human reads the message, and a script reads the status.
- [ ] It repairs the function :: This is your task.
why: A good report saves the debugger.

Q: A function accepts numbers from 1 to 12. Which inputs belong into the test in any case?
- [ ] 3, 6 and 9 :: They all go the same way.
- [x] 0, 1, 12 and 13 :: Yes. Both borders, from both sides.
- [ ] all numbers from 1 to 12 :: This does no harm, but it does not check that 0 and 13 are refused.
why: Mistakes sit at the borders.

Q: All your tests pass. What do you know now?
- [ ] The program has no mistakes :: Only that none of your questions has found one.
- [x] For the cases that you have tried, the function does what you expect :: Yes, and no more. That is already a lot.
- [ ] The tests are good :: To find out, put a mistake into the function, and see whether they notice it.
why: Tests can show that mistakes are there, but not that there are none.

Q: A function reads the time itself with `time(NULL)`. How do you make it testable?
- [ ] Run the test only at certain times :: Then nobody will ever run it.
- [ ] Set the clock of the computer before each test :: This disturbs all other programs.
- [x] Hand the time over as a parameter, or a function that delivers it :: Yes. The test can then choose any moment.
why: What a function fetches by itself, a test cannot control.

Q: What is a fake good for?
- [x] It takes the place of a part that is slow, expensive or unpredictable, and does what the test wants :: Yes, such as a sensor that fails exactly twice.
- [ ] It makes a failing test pass :: This would be a deception.
- [ ] It replaces the function that is to be tested :: Then one would test the fake.
why: The function under test is always the real one.
```

## Summary [Core]

::: summary
- Prepare, act, compare. Fast, independent, clear.
- A failed check reports the place, the expression and both values. The exit status tells the machine.
- Choose cases by classes and borders: directly below, on, and above.
- Test the refusals just as carefully as the good cases.
- Separate deciding from doing. What a function needs from outside, it gets as a parameter.
- See each test fail once. Each repaired mistake gets a test.

| To do this | Write this |
|---|---|
| compare numbers | `CHECK_INT(90, minutes);` |
| condition | `CHECK(!duration_parse("", &m));` |
| many cases | an array of structures, and a loop |
| "must stay as it was" | a strange start value such as 7, and compare it afterwards |
| part from outside | function pointer with `void *context`, and a fake |
| result for scripts | `return check_result("duration");` |
| one test file per module | `test_NAME.c`, with `add_test` |
:::

One question is still open: which parts of your program have *never* been carried out by any test? You could guess. Or you could let the program count. And after that, let a machine throw millions of strange inputs at it, day and night.
