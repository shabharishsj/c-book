# Storage durations

A turnstile at the entrance of a museum calls a function each time somebody goes through. The function should count the visitors:

```c file=turnstile.c broken
#include <stdio.h>

void visitor_enters(void)
{
    int visitors = 0;

    visitors++;
    printf("Visitor number %d\n", visitors);
}

int main(void)
{
    visitor_enters();
    visitor_enters();
    visitor_enters();
    return 0;
}
```

```output for=turnstile.c
Visitor number 1
Visitor number 1
Visitor number 1
```

Each visitor is counted as number 1. You know why: a local variable is created anew with every call, and at the end, it is gone. The function forgets everything.

A global variable would solve this, but then the whole program could change the number. There is something better, and it is one single word. To use it well, you have to know which answers C has to the question: *how long does a variable live?*

::: goals
- Name the four storage durations, and say which variables have which one
- Let a function remember something with `static`, and know what that costs
- Say which variables start at 0, and which ones contain a random value
- Read `extern`, `register` and `auto` when you meet them
:::

## A variable that stays [Core]

The word is `static`. Put it in front of the declaration:

```c file=static-count.c
#include <stdio.h>

void visitor_enters(void)
{
    static int visitors = 0;

    visitors++;
    printf("Visitor number %d\n", visitors);
}

int main(void)
{
    visitor_enters();
    visitor_enters();
    visitor_enters();
    return 0;
}
```

```output for=static-count.c
Visitor number 1
Visitor number 2
Visitor number 3
```

Now there is exactly *one* variable `visitors`. It exists from the start of the program to its end, and all calls use the same one. The value 0 is stored once, before `main` begins. After that, the line `static int visitors = 0;` does nothing any more. It is not an assignment that is repeated.

And the name still counts only inside the function. `main` cannot touch it. That is the whole trick:

| | Scope: where does the name count? | Lifetime: how long does it exist? |
|---|---|---|
| normal local variable | in its block | until the block ends |
| `static` local variable | in its block | the whole program |
| global variable | from its declaration to the end of the file | the whole program |

Step through it, and watch that the value survives between the calls:

```step-through for=static-count.c vars=visitors
7 | The first call. The 0 was stored before the program began. | visitors = 0
8 | One visitor has been counted. | visitors = 1
7 | The second call. It is still 1, and not 0 again. | visitors = 1
8 | Now it is 2. | visitors = 2
7 | The third call goes on from there. | visitors = 2
```

::: mental-model A notebook in the drawer
A normal local variable is a slip of paper. For each call, the function takes a new one, and throws it away at the end. A `static` variable is a notebook in a locked drawer of this function. It writes something into it, closes the drawer, and at the next call, the note is still there. Nobody else has a key.

**Where this breaks down:** there is only *one* notebook, even if the function is called for two different things. Two turnstiles that use the same function share one counter. Two people who count visitors at two doors would simply use two notebooks.
:::

## The four storage durations [Core]

The standard calls the kind of lifetime the **storage duration**. There are four:

| Storage duration | Which ones? | Lives | Starts with |
|---|---|---|---|
| **automatic** | parameters and normal local variables | until its block ends | a random value, if you give none |
| **static** | all global variables (they need no extra word for it), and local ones with `static` | the whole program | 0, if you give no value |
| **allocated** | memory that you ask for while the program runs | until you give it back | see [Part 7](07-02-dynamic-memory.md) |
| **thread** | for programs that do several things at once: one copy for each of these *threads* | as long as its thread | see [Part 13](13-11-threads.md) |

For now, you need only the first two. "Automatic" means: the memory comes and goes by itself.

```timeline alt="The static variable exists during the whole program. A local variable of main exists while main runs. A local variable of the function exists only during each of the three calls."
unit: ms
static variable | 0-14 always the same one
variable in main | 1-13 while main runs
variable in function | 2-4 call 1, 6-8 call 2, 10-12 call 3
```

## What do they start with? [Core]

Look at the last column of the table once more. If you give no value, static variables start at 0:

```c file=start-values.c
#include <stdio.h>

int global_number;

int main(void)
{
    static int remembered;
    static double also_remembered;

    printf("%d %d %.1f\n", global_number, remembered, also_remembered);
    return 0;
}
```

```output for=start-values.c
0 0 0.0
```

Nobody has given them a value, and yet they are 0. For static storage duration, that is guaranteed by the standard. An *automatic* variable without a value, on the other hand, contains whatever was in its memory before. You must not read it.

Why this difference? The memory for static variables is prepared *once*, when the program starts. Filling it with zeros costs hardly anything. Automatic variables arise again with each call, maybe millions of times. C does not want to spend time on a zero that you may not need.

There is a second difference. The start value of a static variable must be known when the program is compiled, because it is set before any of your lines runs:

```c file=not-constant.c should-fail
#include <stdio.h>

int first_value(void)
{
    return 5;
}

int main(void)
{
    static int n = first_value();

    printf("%d\n", n);
    return 0;
}
```

```output for=not-constant.c tool=compiler
not-constant.c: In function ‘main’:
not-constant.c:10:20: error: initializer element is not constant
   10 |     static int n = first_value();
      |                    ^~~~~~~~~~~
```

"initializer element is not constant": the start value is not a [constant expression](04-11-values-and-constants.md). For a normal local variable, a function call at this place is allowed.

```quiz
Q: How often is `static int n = 5;` in a function carried out?
- [ ] With each call :: Then the variable could not remember anything.
- [ ] Never. It is only a remark for the reader :: The value 5 does arrive in the variable.
- [x] Once. The value is there before the program begins :: Yes. After that, only your assignments change it.
why: An initialisation gives a new variable its first value. A static variable is new only once.
```

## Should you use it? [Core]

`static` in a function is practical, but it has a price. A function that remembers something gives *different answers to the same question*. That makes it harder to test, because each test depends on the ones before. And you cannot reset it from the outside.

So use it only if two things are true: no other function needs the value, and there can be only one of it in the whole program. Examples are a counter for messages, "have I already warned?", a number that must be different each time.

```c file=warn-once.c
#include <stdbool.h>
#include <stdio.h>

void warn_battery_low(void)
{
    static bool already_warned = false;

    if (!already_warned) {
        printf("Warning: battery low\n");
        already_warned = true;
    }
}

int main(void)
{
    for (int second = 0; second < 1000; second++) {
        warn_battery_low();
    }
    return 0;
}
```

```output for=warn-once.c
Warning: battery low
```

But suppose that there are two batteries, or that the counting should start again tomorrow. Then let the *caller* keep the number. It hands the old number in and gets the new one back: `count = count_up(count);`. Such a function has no memory of its own, and a test for it is one line: `assert(count_up(4) == 5);`. You will see a whole example under the mistakes below.

## static and extern outside of functions [Core]

In front of a global variable or a function, `static` has *another* meaning. There, the lifetime is the whole program anyway. The word then says: **this name belongs to this file only.**

```c
static int calls = 0;            /* only this file knows it */
static int add_tax(int cents);   /* only this file can call it */
```

As long as your program consists of one file, you notice nothing of it. When it has several, two files can each have a small function of the same name, such as `add_tax`, without getting in each other's way. This property of names is called **linkage**:

| Linkage | Meaning | Which names? |
|---|---|---|
| **external** | the same thing in all files | functions and global variables |
| **internal** | the same thing within one file | the same, with `static` |
| **none** | the name means something only in its block | local variables (also with `static`) and parameters |

And how does one file get at a global variable in another one? With `extern`. It says: "this variable exists, but it is made somewhere else."

```c file=extern.c
#include <stdio.h>

extern int total;    /* a declaration: it exists somewhere */

void add(int amount)
{
    total += amount;
}

int main(void)
{
    add(3);
    add(4);
    printf("%d\n", total);
    return 0;
}

int total = 0;       /* the definition: here it is */
```

```output for=extern.c
7
```

Here, "somewhere else" is only further down in the same file. But it could be another file. The difference is the same as with [functions and their prototypes](04-01-writing-functions.md): the declaration announces something, and the definition creates it. All of this follows properly in [Part 9](09-09-sharing-names-between-files.md), as soon as you have programs with several files.

### The family: storage-class specifiers

`static` and `extern` have a common name. They are called **storage-class specifiers**, because they specify (say exactly) how a thing is stored, and who can see it. In C17, there are six such words. These four are for variables. (`auto` and `register` are explained at the end of this chapter.) The first line shows what happens without any of them:

| Word | In a function | Outside of functions |
|---|---|---|
| none | lives until the block ends, seen only in the block | lives as long as the program, seen by all files |
| `static` | lives as long as the program, seen only in the block | lives as long as the program, seen only by *this file* |
| `extern` | announces something that is defined elsewhere | the same |
| `auto` | the same as none | not allowed |
| `register` | the same as none, but `&` is not allowed for it | not allowed |

The other two are `_Thread_local`, for programs with several threads, and `typedef`. `typedef` makes a new name for a type, and has nothing to do with storing. It only belongs to this family because it is written in the same place: at the very beginning, in front of the type.

There is one rule with one exception: **at most one of these words in a declaration.** `static extern int total;` is an error. The exception is `_Thread_local`, which may stand together with `static` or `extern`. The complete list, with everything that C23 has added, is in [Part 13](13-23-all-types-and-specifiers.md).

::: in-firmware Where the variables end up
On a chip, the storage duration decides *where* in memory something lies. A small chip has only little memory for variables, called *RAM*. Static variables get a fixed place in it, and after compiling, a tool prints how many bytes they need together. So you know before the first run how much is used. Automatic ones share the *stack*, whose size changes while the program runs.

And who sets the static variables to 0? On a PC, the operating system does it. A small chip has no operating system. A small piece of startup code does it before `main`. In Part 16, you will write it yourself.
:::

## Mistakes everyone makes [Core]

::: mistake Assigning in place of initialising
```c file=reset.c broken
#include <stdio.h>

int next_number(void)
{
    static int number;

    number = 0;
    number++;
    return number;
}

int main(void)
{
    next_number();
    next_number();
    printf("%d\n", next_number());
    return 0;
}
```

```output for=reset.c
1
```

**What you see:** always 1, in spite of `static`.

**Why:** `number = 0;` on a line of its own is a normal assignment. It is carried out with each call.

**Fixed:** `static int number = 0;`

**How to avoid it:** always write the start value of a static variable directly into its declaration.
:::

::: mistake One memory for two things
```c file=two-doors.c broken
#include <stdio.h>

int count_door(int door)
{
    static int count = 0;

    count++;
    printf("door %d: %d\n", door, count);
    return count;
}

int main(void)
{
    count_door(1);
    count_door(1);
    count_door(2);
    return 0;
}
```

```output for=two-doors.c
door 1: 1
door 1: 2
door 2: 3
```

**What you see:** the first visitor at door 2 is number 3.

**Why:** there is one variable for the function, and not one for each door.

**Fixed:** the caller keeps the counters, one for each door, and hands them in:

```c file=two-doors-good.c
#include <stdio.h>

int count_up(int door, int count)
{
    count++;
    printf("door %d: %d\n", door, count);
    return count;
}

int main(void)
{
    int door1 = 0;
    int door2 = 0;

    door1 = count_up(1, door1);
    door1 = count_up(1, door1);
    door2 = count_up(2, door2);
    printf("together: %d\n", door1 + door2);
    return 0;
}
```

```output for=two-doors-good.c
door 1: 1
door 1: 2
door 2: 1
together: 3
```

**How to avoid it:** ask "could there ever be two of these?" If yes, no `static`.
:::

Some shorter ones:

- **Forgetting that the old value is still there.** A function remembers the largest measurement of Monday in a static variable. On Tuesday, Monday's value is still in it. If you need a new start, let the caller keep the value.
- **`static` on everything "to be safe".** Then nothing can be called for two things any more, and the memory is used all the time.
- **Relying on a local variable being 0.** In your test, it may be 0 by chance. GCC warns with `-Wall`, but not in every case.
- **`extern int total = 0;`.** With a value, it is a definition after all. GCC warns. To announce a variable of another file, leave out the `= 0`. To create it here, leave out the `extern`.

::: wondering
**Is a static variable slower or faster?** You will not notice any difference. Choose by meaning.

**Why does the same word have two meanings?** Probably because the makers of C did not want to add one more word to the language. It helps to think of both as "it stays here": inside a function, the *value* stays, and outside, the *name* stays in the file.

**Should I write `= 0`, if it is 0 anyway?** Yes, if the 0 is important for understanding. It costs nothing, and the reader sees that it is on purpose.
:::

::: tip Say it aloud with "each" or "one"
"*Each call* has its own sum": automatic. "There is *one* counter for the whole program": static. If the sentence sounds wrong, you have chosen the wrong one.
:::

::: bug-story A note that was too old
In December 1999, a spacecraft called Mars Polar Lander was on its way down to the surface of Mars. Engines slowed it down. In its legs, there were sensors that feel the ground. The program read these sensors many times a second, already high above the ground, and remembered in a variable whether there had been a touchdown. But only in the last 40 metres was it allowed to act on it: if the variable says "touchdown", switch the engines off.

It was never heard from again. Nobody could go to Mars and look. But in tests on Earth, the investigators found what had most probably happened:

```flow alt="High above the ground, the legs folded out. They shook so much that a sensor reported touchdown for a moment. The program stored this in a variable. Nobody set the variable back. The last 40 metres began, and the program looked at the variable: touchdown. It switched the engines off, 40 metres above the ground, and the spacecraft fell and broke."
High above the ground, the legs fold out -> They shake, and a sensor reports "touchdown" for a moment -> The program stores this in a variable -> Nobody sets the variable back -> The last 40 metres begin. The program looks: "touchdown" -> Engines off, 40 metres above the ground. The spacecraft falls and breaks [bad]
```

A program that remembers something needs an answer to two questions: when does the note become valid, and *when is it wiped out?*
:::

## register and auto [Deeper]

Two more words belong to this family. You will hardly ever write them, but you will read them.

**`auto`** in front of a local variable says "automatic storage duration". It has that anyway, so in C17, the word is superfluous. C23 has given it a second meaning: in `auto x = 1.5;`, the compiler chooses the type of `x` from the value. (C++ has had this since 2011.) In C17, our GCC reports an error for it.

**`register`** is a wish: "please keep this variable in the processor itself and not in memory, because I need it often." (A processor has a few very fast places for values. They are called registers, too.) In the 1970s, that made programs faster. Today, compilers decide better themselves, and they ignore the wish. One effect remains: `&` is not allowed in front of such a variable. `&n` means "the place of `n` in memory", its *address*, and a variable in the processor has none. So you cannot use it with `scanf`:

```c file=register.c should-fail
#include <stdio.h>

int main(void)
{
    register int n = 0;

    if (scanf("%d", &n) != 1) {
        return 1;
    }
    printf("%d\n", n);
    return 0;
}
```

```output for=register.c tool=compiler
register.c: In function ‘main’:
register.c:7:5: error: address of register variable ‘n’ requested
    7 |     if (scanf("%d", &n) != 1) {
      |     ^~
```

## Temporary lifetime [Expert]

::: fun-fact Objects without a name
This box is for later, when you know arrays and structures from Parts 5 and 8. Skip it now if you like.

There are values in memory that live even more briefly than automatic variables: only until the end of the expression in which they arise. Suppose that a function hands back a structure that contains an array. In `f().data[0]`, the result of `f()` is stored nowhere by you, but the array must lie somewhere for the moment. The standard calls this a *temporary lifetime*. It is a special case of automatic storage. It ends with the expression. Reading it is allowed, changing it is undefined behaviour, and so is keeping its address for later.
:::

Some precise rules, for looking up:

- The lifetime of an automatic variable begins when its *block* is entered, not at its declaration. But until the declaration is reached, it has no value that you may read. If the program jumps over the declaration, for example in a `switch` with a declaration in front of the first `case`, the variable exists, but without a start value.
- Reading an automatic variable that never got a value is undefined behaviour, if you never use `&` on it. If you do use `&` somewhere, the standard says only that the value is *indeterminate*: it can be anything. In practice, the rule is the same for both: never do it.
- `int total;` outside of functions, without a value, is called a *tentative definition*. If the file contains no definition with a value, it counts as `int total = 0;`. Since version 10, GCC reports an error if two files do that with the same name. Older versions silently made *one* variable out of the two.

## Exercises [Core]

Save your answers in `my-work/04-15/`, and check them from there with
`python3 ../../tools/try.py 04-15 1`.

::: exercise 1 Predict, then change
What does this print? Watch out for which variable is new, and which one stays.

```c file=ex1-start.c
#include <stdio.h>

void step(void)
{
    int a = 10;
    static int b = 10;

    a++;
    b++;
    printf("%d %d\n", a, b);
}

int main(void)
{
    step();
    step();
    step();
    return 0;
}
```

```output for=ex1-start.c predict
11 11
11 12
11 13
```

Save it as `ex1.c`, and move only the word `static`, so that the first number grows and the second one stays the same.

::: hint
Which of the two variables is created anew with each call?
:::

::: hint
`static` belongs in front of the variable that should remember its value.
:::

::: solution
```c file=ex1.c
#include <stdio.h>

void step(void)
{
    static int a = 10;
    int b = 10;

    a++;
    b++;
    printf("%d %d\n", a, b);
}

int main(void)
{
    step();
    step();
    step();
    return 0;
}
```

```output for=ex1.c
11 11
12 11
13 11
```
:::
:::

::: exercise 2 Complete the ticket machine
`next_ticket` should give out the numbers 1, 2, 3 and so on. After 99, it begins again with 1. Save the program as `ex2.c` and complete the function.

```c file=ex2-starter.c starter
#include <assert.h>
#include <stdio.h>

int next_ticket(void)
{
    return 0;
}

int main(void)
{
    assert(next_ticket() == 1);
    assert(next_ticket() == 2);
    for (int i = 3; i <= 99; i++) {
        assert(next_ticket() == i);
    }
    assert(next_ticket() == 1);
    printf("All tests passed.\n");
    return 0;
}
```

::: hint
Remember the *last* number that was given out. What must it be before the first call?
:::

::: hint
Add one, and if the result is larger than 99, set it to 1. Then hand it back.
:::

::: solution
```c file=ex2.c
#include <assert.h>
#include <stdio.h>

int next_ticket(void)
{
    static int last = 0;

    last++;
    if (last > 99) {
        last = 1;
    }
    return last;
}

int main(void)
{
    assert(next_ticket() == 1);
    assert(next_ticket() == 2);
    for (int i = 3; i <= 99; i++) {
        assert(next_ticket() == i);
    }
    assert(next_ticket() == 1);
    printf("All tests passed.\n");
    return 0;
}
```

```output for=ex2.c
All tests passed.
```

Notice how the tests depend on each other. If you leave one out, the following ones fail. That is the price of memory.
:::
:::

::: exercise 3 Repair the average
`add_and_average` gets one value with each call, and hands back the average of all values so far. It should print:

```
20.0
21.0
22.0
```

There are two mistakes in it. Save it as `ex3.c`.

```c file=ex3-starter.c starter
#include <stdio.h>

double add_and_average(double value)
{
    static double total;
    int count = 0;

    total = 0.0;
    total += value;
    count++;
    return total / count;
}

int main(void)
{
    printf("%.1f\n", add_and_average(20.0));
    printf("%.1f\n", add_and_average(22.0));
    printf("%.1f\n", add_and_average(24.0));
    return 0;
}
```

::: hint
What must the function remember, so that it can calculate the average? Two things.
:::

::: hint
One of them has no `static`. The other one has it, but it is wiped out each time.
:::

::: solution
```c file=ex3.c
#include <stdio.h>

double add_and_average(double value)
{
    static double total = 0.0;
    static int count = 0;

    total += value;
    count++;
    return total / count;
}

int main(void)
{
    printf("%.1f\n", add_and_average(20.0));
    printf("%.1f\n", add_and_average(22.0));
    printf("%.1f\n", add_and_average(24.0));
    return 0;
}
```

```output for=ex3.c
20.0
21.0
22.0
```
:::
:::

::: exercise 4 From an empty file
A button in a device should be reported only when it is *pressed*, and not for as long as it is held down. Write a program `ex4.c` with a function `bool just_pressed(bool down)`. It is called again and again with the present state: `true` if the button is down at this moment. It hands back `true` only if the button is down now and was not down at the last call. Before the first call, the button counts as not down.

Test it in `main` with `assert` and the series: not down, down, down, not down, down. The right answers are: no, yes, no, no, yes. Then print `All tests passed.`

::: hint
The function must remember one thing: how the button was at the last call.
:::

::: hint
Work out the answer *before* you store the new state. Otherwise the old one is lost.
:::

::: solution
```c file=ex4.c
#include <assert.h>
#include <stdbool.h>
#include <stdio.h>

bool just_pressed(bool down)
{
    static bool was_down = false;
    bool result = down && !was_down;

    was_down = down;
    return result;
}

int main(void)
{
    assert(!just_pressed(false));
    assert(just_pressed(true));
    assert(!just_pressed(true));
    assert(!just_pressed(false));
    assert(just_pressed(true));
    printf("All tests passed.\n");
    return 0;
}
```

```output for=ex4.c
All tests passed.
```

This is called *edge detection*, and you will find it in the software of nearly every device with a button.
:::
:::

::: challenge 5 The careful lander
Do better than the software of the Mars Polar Lander. Write a function `bool engines_off(int height, bool contact)`. It is called once for each measurement, with the height in metres and the signal of the leg sensor. The rules:

- Above 40 metres, the sensor is ignored, and *everything that was remembered about it is wiped out*.
- At 40 metres and below, two contacts *directly one after the other* are needed. Then the result is `true`.
- Once the engines are off, they stay off.

Test it with `assert` for this descent: at 1500 with contact, 1000 with contact, 41 with contact, 40 with contact, 30 without, 1 with contact, 0 with contact, 0 without. Then print `Landed safely.` Write down first what the right answers are.

::: hint
Two things have to be remembered: how many contacts have come in a row, and whether the engines are already off.
:::

::: hint
A measurement above 40 metres and one without contact have the same effect on the counter: it goes back to 0.
:::

::: solution
```c file=ex5.c
#include <assert.h>
#include <stdbool.h>
#include <stdio.h>

enum { SENSOR_HEIGHT = 40, CONTACTS_NEEDED = 2 };

bool engines_off(int height, bool contact)
{
    static int contacts = 0;
    static bool off = false;

    if (height > SENSOR_HEIGHT || !contact) {
        contacts = 0;
    } else {
        contacts++;
    }
    if (contacts >= CONTACTS_NEEDED) {
        off = true;
    }
    return off;
}

int main(void)
{
    assert(!engines_off(1500, true));
    assert(!engines_off(1000, true));
    assert(!engines_off(41, true));
    assert(!engines_off(40, true));    /* the first valid contact */
    assert(!engines_off(30, false));
    assert(!engines_off(1, true));
    assert(engines_off(0, true));
    assert(engines_off(0, false));     /* it stays off */
    printf("Landed safely.\n");
    return 0;
}
```

```output for=ex5.c
Landed safely.
```
:::
:::

## Quiz [Core]

```quiz
Q: What does `static` do in front of a local variable?
- [ ] The value can no longer change :: That is `const`.
- [x] It lives for the whole program, but the name still counts only in its block :: Yes. Long lifetime, small scope.
- [ ] Other functions can use it as well :: The scope stays the same.
why: Scope and lifetime are two different questions, and `static` changes only the second one here.

Q: Which of these variables is certainly 0, although you gave it no value?
- [x] a global variable :: Yes. It has static storage duration.
- [ ] a normal local variable :: It contains anything at all. Reading it is not allowed.
- [ ] a parameter :: It gets its value from the caller.
why: Static variables are set to 0 once, before the program begins.

Q: A function has a static variable. What is the disadvantage?
- [ ] It works only once per program :: It can be called as often as you like.
- [x] The same call can give different results, so it is harder to test :: Yes. It depends on what has happened before.
- [ ] It uses new memory with each call :: The opposite: there is only one variable.
why: Memory inside of a function is something that the caller cannot see.

Q: What does `extern int total;` say?
- [ ] Create a variable that all files can use :: The *definition* does that, without `extern`.
- [x] There is a variable `total`, and it is defined somewhere else :: Yes. It only announces it.
- [ ] `total` comes from outside the program, for example from the keyboard :: Input has nothing to do with it.
why: A declaration announces a name, and a definition creates the thing itself.
```

## Summary [Core]

::: summary
- Storage duration says how long a variable lives. There are four: automatic, static, allocated and thread.
- `static` in a function: one variable for all calls, which keeps its value.
- Static variables start at 0. Automatic ones contain a random value until you give them one.
- `static` outside of functions: the name belongs to this file only. `extern`: it is defined somewhere else.
- Both are storage-class specifiers. At most one of these words may stand in a declaration.
- A function with a memory is harder to test. Ask when the memory must be wiped out.

| To do this | Write this |
|---|---|
| remember something between calls | `static int count = 0;` |
| do something only once | `static bool done = false;` |
| hide a function in its file | `static int add_tax(int cents)` |
| announce a variable of another file | `extern int total;` |
| find most missing start values | compile with `-Wall` |
:::

That was the last piece of Part 4. You can now split a program into functions, you know the insides of all number types, and you know how long everything lives. In the wrap-up, you use all of it at once: the thermostat gets a new shape.
