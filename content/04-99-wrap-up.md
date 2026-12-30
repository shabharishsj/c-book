# Part 4 wrap-up

At the end of Part 3, `main` was more than 80 lines long, and some of them stood in it twice. Now you know functions, you can test them with `assert`, and you know the insides of the number types. So the thermostat gets a new shape. From the outside, it looks nearly the same. On the inside, everything changes, so that it becomes easier to read, to test and to extend.

::: goals
- Take a long program apart, without changing what it does
- Separate decisions from input and output, and test them without a keyboard
- Decide where the *state* of a program should live: the values that it must remember from one command to the next
- Find out which chapters deserve a second look
:::

## What you can do now [Core]

| Can you ... | If not, look here |
|---|---|
| write a function with two parameters and a result? | [Writing functions](04-01-writing-functions.md) |
| say why a function cannot change the variables of its caller? | [Prototypes and copies](04-02-prototypes-and-copies.md) |
| choose good test cases, and write them with `assert`? | [Small functions and assert](04-04-small-functions-and-assert.md) |
| say which numbers fit into a `uint8_t`? | [Integer types and limits](04-06-integer-types-and-limits.md) |
| explain why `-1 < 1U` is false? | [Integer conversions](04-08-integer-conversions.md) |
| check a value *before* you convert it? | [Safe conversions](04-09-safe-conversions.md) |
| replace a mysterious 48 by a name? | [Values and constants](04-11-values-and-constants.md) |
| set, clear and test one single bit? | [Bitwise basics](04-12-bitwise-basics.md) |
| compare two `double`s sensibly? | [How floating point works](04-13-how-floating-point-works.md) |
| say what `isfinite` is good for? | [Strange floating point values](04-14-strange-floating-point-values.md) |
| let a function remember something? | [Storage durations](04-15-storage-durations.md) |

## Project: thermostat, version 2 [Core]

### What is new for the user

Only two things change. The title is now `THERMOSTAT 2`, and the status also shows for how many minutes the heating has been on in total:

```
THERMOSTAT 2
s = status, t = target, w = wait, q = quit
> w
Minutes (1-600): 30
minute 1: heating on at 18.0
minute 14: heating off at 20.6
minute 26: heating on at 19.4
Room 20.4, target 20.0, heating on, 18 min in total
> q
Goodbye.
```

All rules of [version 1](03-99-wrap-up.md) stay the same: the start values, the limits, the speed at which the room gets warmer and colder, and all messages. The most important ones: the heating goes on *below* target - 5 tenths, and off *above* target + 5 tenths. Exactly at the limits and between them, it stays as it is. Keep that page open next to this one.

### What is new on the inside

Rebuilding a program without changing what it does has a name: **refactoring**. The great danger is that you break something on the way. So do not rewrite it from nothing. Start from the solution of version 1, move *one* piece into a function, compile, test, and only then move the next one.

These are the functions:

| Function | What it does | Kind |
|---|---|---|
| `bool decide(int room, int target, bool heating)` | should the heating be on in this minute? | decision |
| `int next_room(int room, bool heating)` | how warm is it one minute later? | calculation |
| `int to_tenths(double degrees)` | 20.55 becomes 206 | calculation |
| `void print_status(int room, int target, bool heating, int minutes_on)` | one line on the screen | output |
| `int read_target(int old)` | asks, and hands back the new target or the old one | input |
| `int read_minutes(void)` | asks, and hands back 0 if the input is not possible | input |
| `void skip_line(void)` | throws away the rest of the line | input |

The first three are the brain of the program. From here on, they are simply called the *decisions*, although two of them only calculate. They read nothing and print nothing. The same arguments always give the same result. That is why you can test them in a millisecond, without anybody typing.

```layers alt="The program has three layers. At the top, main with the menu and the state. Below it, input and output. At the bottom, the decisions, which know nothing of the others."
main | the menu | room, target, heating, minutes
input and output | read_target | read_minutes | print_status
decisions | decide | next_room | to_tenths
```

::: mental-model The waiter and the kitchen
In a restaurant, the waiter talks to the guests, and the kitchen cooks. The waiter is like the functions for input and output, and the kitchen is like the decisions. The kitchen gets a slip of paper, and it hands out a plate. It does not matter to it whether the order came from table 4 or by telephone. And the kitchen can be tested without any guest.

**Where this breaks down:** a kitchen has a fridge, and remembers what is in it. Your three decision functions remember nothing at all. Everything that they need, they get as arguments.
:::

### Where does the state live?

Room, target, heating and minutes must survive from one command to the next. You know three places for that:

- **Local variables in `main`**, handed over as arguments. The functions stay simple and testable. This is the best choice here.
- **`static` variables in a function.** But the room is needed by several functions, so that does not fit.
- **Global variables.** Then every function could change everything, and a test would have to set them first.

There is one difficulty. In each minute, *two* things change, the room and the heating, and a function can hand back only one value. A function with the whole loop in it could not give both of them back to `main`. That is why the loop over the minutes stays in `main`. This is one round of it:

```flow alt="One minute. main calls decide with room, target and heating and gets the wanted state. Is it different from the state so far? If yes, print the message, heating on or off. Then main stores the new state, and calls next_room, which hands back the new temperature."
`main` calls `decide(room, target, heating)`, and stores the answer in `wanted` -> Is `wanted` different from `heating`? -no-> `heating = wanted;` -> `room = next_room(room, heating);`
Is `wanted` different from `heating`? -yes-> Print the message: "heating on" or "heating off" -> `heating = wanted;`
```
In [Part 6](06-02-the-swap-example.md), you will learn how a function can change several variables of its caller.

### Step by step

1. **Copy version 1**, so your file `my-work/03-99/ex1.c`, to `my-work/04-99/ex1.c`. If yours is not finished, take the solution from [the last wrap-up](03-99-wrap-up.md). Check that it runs.
2. **`skip_line` and `print_status`.** (At first without `minutes_on`.) They are the easiest: cut the lines out, and put a call in their place. The status line now exists only once.
3. **`to_tenths`, `decide` and `next_room`**, each with its tests, in a function `run_tests`. For each of them, first write down the tests, then the function, and then compile.
4. **`read_target` and `read_minutes`.**
5. **Names for the numbers.** 5, 50, 600: what do they mean? (Half a degree of hysteresis, the coldest possible room, the longest waiting time.) Give them names with an `enum`.
6. **The minutes in total** and the new title. Now it is easy. `main` gets one more variable, `minutes_on`. In the loop, directly after `heating = wanted;`, it grows by 1 if the heating is on. And `print_status` gets it as its fourth argument.

::: tip Keep the old one as a judge
Compile version 1 once, under the name `old`: `gcc ../03-99/ex1.c -o old`. Compile the one you are working on under the name `new`: `gcc ex1.c -o new`. Give both the same input, store what they print, and compare after each step:

```console setup="gcc ex1.c -o old; gcc ex1.c -o new"
$ printf 's\nw\n30\nt\n25\nx\nq\n' | ./old > old.txt
$ printf 's\nw\n30\nt\n25\nx\nq\n' | ./new > new.txt
$ diff old.txt new.txt
```

`printf` also exists as a command of the shell. It prints a text, and each `\n` is like pressing Enter. `|` sends the output of the first command to the second one, as if somebody typed it. `>` writes the output into a file in place of the screen. And `diff` prints only the lines that are different. Here it prints nothing, so nothing was broken.

Change the title and the status line only at the very end. From then on, `diff` shows exactly these lines.
:::

::: project 1 The new shape
Rebuild the thermostat as described. Write a function `run_tests` with at least ten `assert`s for the three decision functions, and call it at the start of `main`. Save it as `my-work/04-99/ex1.c`, and check it with `python3 ../../tools/try.py 04-99 1`.

Compile it also with `-Wconversion -Wshadow`. There should be no warning.

::: hint
Which are the interesting cases for `decide`? Exactly at both limits, one tenth beyond them, and in the middle, each time with the heating on and off.
:::

::: hint
`decide` has three possible ways out: `true` if it is too cold, `false` if it is too warm, and otherwise `heating`, so it stays as it is.
:::

::: hint
How does `main` know that the heating was *switched* in this minute, so that it can print the message? Store the result of `decide` in a new variable, and compare it with the old state, before you take it over.
:::

::: hint
`read_minutes` can hand back 0 for "not possible", because 0 is not a valid number of minutes. Then the loop in `main` runs zero times. But the status line after the loop must not be printed in this case. So it needs an `if`.
:::

::: solution
```c file=ex1.c input="s\nw\n30\nq\n"
#include <assert.h>
#include <stdbool.h>
#include <stdio.h>

/* Thermostat, version 2. All temperatures are in tenths of a degree. */
enum {
    START_ROOM = 180,
    START_TARGET = 200,
    HYSTERESIS = 5,       /* this much above and below the target */
    WARMING = 2,          /* per minute, with the heating on */
    COOLING = 1,          /* per minute, with the heating off */
    COLDEST = 50,         /* the room never gets colder */
    MAX_MINUTES = 600
};

/* ---- decisions: no input, no output ---- */

/* Should the heating be on now? Between the limits, nothing changes. */
bool decide(int room, int target, bool heating)
{
    if (room < target - HYSTERESIS) {
        return true;
    }
    if (room > target + HYSTERESIS) {
        return false;
    }
    return heating;
}

/* The temperature of the room one minute later. */
int next_room(int room, bool heating)
{
    int next = heating ? room + WARMING : room - COOLING;

    return next < COLDEST ? COLDEST : next;
}

/* degrees must be from 0 to 100. The caller has checked it. */
int to_tenths(double degrees)
{
    assert(degrees >= 0.0 && degrees <= 100.0);
    return (int)(degrees * 10.0 + 0.5);
}

void run_tests(void)
{
    /* too cold, too warm */
    assert(decide(194, 200, false));
    assert(decide(194, 200, true));
    assert(!decide(206, 200, true));
    assert(!decide(206, 200, false));
    /* exactly at the limits and between them: as before */
    assert(!decide(195, 200, false));
    assert(decide(195, 200, true));
    assert(decide(205, 200, true));
    assert(!decide(205, 200, false));

    assert(next_room(180, true) == 182);
    assert(next_room(180, false) == 179);
    assert(next_room(50, false) == 50);

    assert(to_tenths(20.0) == 200);
    assert(to_tenths(25.5) == 255);
    assert(to_tenths(0.0) == 0);
}

/* ---- input and output ---- */

void print_tenths(int tenths)
{
    printf("%d.%d", tenths / 10, tenths % 10);
}

void print_status(int room, int target, bool heating, int minutes_on)
{
    printf("Room ");
    print_tenths(room);
    printf(", target ");
    print_tenths(target);
    printf(", heating %s, %d min in total\n", heating ? "on" : "off", minutes_on);
}

void print_switched(int minute, bool heating, int room)
{
    printf("minute %d: heating %s at ", minute, heating ? "on" : "off");
    print_tenths(room);
    printf("\n");
}

/* Hands back the new target, or the old one if the input is not possible. */
int read_target(int old)
{
    double wish = 0.0;

    printf("Target (5-30): ");
    if (scanf("%lf", &wish) == 1 && wish >= 5.0 && wish <= 30.0) {
        return to_tenths(wish);
    }
    printf("Not possible.\n");
    return old;
}

/* Hands back 0 if the input is not possible. */
int read_minutes(void)
{
    int minutes = 0;

    printf("Minutes (1-%d): ", MAX_MINUTES);
    if (scanf("%d", &minutes) == 1 && minutes >= 1 && minutes <= MAX_MINUTES) {
        return minutes;
    }
    printf("Not possible.\n");
    return 0;
}

void skip_line(void)
{
    int c = getchar();

    while (c != '\n' && c != EOF) {
        c = getchar();
    }
}

/* ---- the menu ---- */

int main(void)
{
    int room = START_ROOM;
    int target = START_TARGET;
    int minutes_on = 0;
    bool heating = false;
    bool running = true;

    run_tests();

    printf("THERMOSTAT 2\n");
    printf("s = status, t = target, w = wait, q = quit\n");

    while (running) {
        char command = '?';

        printf("> ");
        if (scanf(" %c", &command) != 1) {
            break;
        }

        switch (command) {
        case 's':
            print_status(room, target, heating, minutes_on);
            break;

        case 't':
            target = read_target(target);
            break;

        case 'w': {
            int minutes = read_minutes();

            for (int minute = 1; minute <= minutes; minute++) {
                bool wanted = decide(room, target, heating);

                if (wanted != heating) {
                    print_switched(minute, wanted, room);
                }
                heating = wanted;
                minutes_on += heating ? 1 : 0;
                room = next_room(room, heating);
            }
            if (minutes > 0) {
                print_status(room, target, heating, minutes_on);
            }
            break;
        }

        case 'q':
            running = false;
            break;

        default:
            printf("Unknown command.\n");
            break;
        }

        skip_line();
    }

    printf("Goodbye.\n");
    return 0;
}
```

```output for=ex1.c
THERMOSTAT 2
s = status, t = target, w = wait, q = quit
> s
Room 18.0, target 20.0, heating off, 0 min in total
> w
Minutes (1-600): 30
minute 1: heating on at 18.0
minute 14: heating off at 20.6
minute 26: heating on at 19.4
Room 20.4, target 20.0, heating on, 18 min in total
> q
Goodbye.
```

```output for=ex1.c input="t\n25.5\ns\nt\nwarm\nt\n99\nhello\nq\n"
THERMOSTAT 2
s = status, t = target, w = wait, q = quit
> t
Target (5-30): 25.5
> s
Room 18.0, target 25.5, heating off, 0 min in total
> t
Target (5-30): warm
Not possible.
> t
Target (5-30): 99
Not possible.
> hello
Unknown command.
> q
Goodbye.
```

```output for=ex1.c input="t\n5\nw\n200\nw\n0\nq\n"
THERMOSTAT 2
s = status, t = target, w = wait, q = quit
> t
Target (5-30): 5
> w
Minutes (1-600): 200
Room 5.0, target 5.0, heating off, 0 min in total
> w
Minutes (1-600): 0
Not possible.
> q
Goodbye.
```

```output for=ex1.c input="t\nnan\nw\n601\ns\nq\n"
THERMOSTAT 2
s = status, t = target, w = wait, q = quit
> t
Target (5-30): nan
Not possible.
> w
Minutes (1-600): 601
Not possible.
> s
Room 18.0, target 20.0, heating off, 0 min in total
> q
Goodbye.
```
:::
:::

### Was it worth it?

The program has become longer, not shorter. But look at what you have won:

- `main` now reads like a table of contents. You can find each thing by its name.
- The status line exists only once.
- All the tests run at each start, in less time than a blink.
- The rule of the hysteresis, the heart of the device, stands in one place and is only a few lines long. On a real chip, you could use `decide` without changing a letter.

The last point is the most important one. Input and output are different on every device. The decisions stay the same.

### Make it yours

- **A minimum break.** After it was switched off, the heating stays off for at least three minutes. `main` needs one more variable for that: how many minutes has the heating been off? Hand it to `decide` as a new argument.
- **Frost protection.** Below 7.0 degrees, the heating is always on, whatever the target is. Write the test first.
- **Save memory.** Put the state into a single `uint32_t` with shifts and masks: 9 bits for the room, 9 for the target, 1 for the heating. That leaves 13 bits for the minutes. Write functions that put it together and take it apart. (Nobody would do this on a PC. A device that sends its state by radio does.)

::: bug-story The flag that was counted up
Between 1985 and 1987, six people in North America were badly hurt by a machine in a hospital, the Therac-25. It treated cancer with radiation, and it had given them far too much of it. Several of them died. The investigation found more than one fault in the software. One of them consists only of things that you know.

The machine could work with a weak beam or with a very strong one. For the strong one, a metal part had to stand between the beam and the patient. So before each treatment, the program had to check whether everything was in the right position. A variable was to say: "the position must still be checked." 0 meant "no check needed", and everything else "check it". This is what went wrong:

1. The program did not set the variable to 1. While the machine was being prepared, a loop ran again and again, and in each round, it *added* 1 to the variable.
2. The variable had one byte. So its value went 1, 2, 3 and so on, up to 255. And then?
3. 255 + 1 goes round to 0. In every 256th round, the variable said for a moment: "no check needed".
4. If the operator pressed the key to go on at just this moment, the check was left out, and the machine could give the strong beam directly to the patient. Most of the time, everything went well. That is why the mistake was so hard to find.

A variable that says only yes or no is often called a *flag*. `flag = 1` in place of `flag++` would have been right, and that is how it was repaired. The investigators stressed something else, though: the older models had also had mechanical locks, which stopped the beam even if the software was wrong. In the new model, there were none, because the makers trusted the software.
:::

::: in-firmware The heart without the body
Professional firmware is built in the same way as your version 2. The decisions are in files of their own that know nothing about the chip. They are compiled and tested on a normal PC, automatically, after each change. Only the thin layer that reads the sensors and switches the heating has to be tried on the real device. In Part 19, you will do the same with the thermostat.
:::

## One more repair [Core]

::: exercise 2 The broken water meter
This program adds up the water that flows through a pipe in 40,000 days, and shows whether a valve is open (bit 2 of `status`). It should print exactly this:

```
total: 100000 litres
average: 2.50 litres
valve open: 1
```

It has five mistakes from all over Part 4. Save it as `my-work/04-99/ex2.c`, and compile it with `-Wconversion -Wshadow` as well.

```c file=ex2-starter.c starter
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

#define DAYS 40000
#define VALVE_OPEN 1U << 2

double average(int total, int days)
{
    return total / days;
}

void add(int32_t total, int32_t litres)
{
    total += litres;
}

int main(void)
{
    int16_t total = 0;
    uint8_t status = 0x05;

    for (int day = 0; day < DAYS; day++) {
        add(total, day % 2 == 0 ? 2 : 3);
    }
    printf("total: %d litres\n", total);
    printf("average: %.2f litres\n", average(total, DAYS));
    printf("valve open: %d\n", status & VALVE_OPEN == VALVE_OPEN);
    return 0;
}
```

::: hint
Begin with the total. Two separate mistakes keep it from being right: one is about copies, and the other one is about the size of a type.
:::

::: hint
For the average, think of 7 / 2. In the last line, two mistakes work together: one in the `#define`, and one in the comparison. `==` binds more tightly than `&`.
:::

::: solution
```c file=ex2.c
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

#define DAYS 40000
#define VALVE_OPEN (1U << 2)

double average(int32_t total, int days)
{
    return (double)total / days;
}

int32_t add(int32_t total, int32_t litres)
{
    return total + litres;
}

int main(void)
{
    int32_t total = 0;
    uint8_t status = 0x05;

    for (int day = 0; day < DAYS; day++) {
        total = add(total, day % 2 == 0 ? 2 : 3);
    }
    printf("total: %d litres\n", (int)total);
    printf("average: %.2f litres\n", average(total, DAYS));
    printf("valve open: %d\n", (status & VALVE_OPEN) != 0);
    return 0;
}
```

```output for=ex2.c
total: 100000 litres
average: 2.50 litres
valve open: 1
```

The five mistakes: `add` changed only its copy, `int16_t` ends at 32,767, the average divided two whole numbers, the `#define` had no brackets, and neither had the test of the bit.
:::
:::

::: mistake Refactoring and improving at the same time
You move some lines into a function, and on the way, you see that a message could be nicer. You change that as well. Now the output is different, and you cannot tell any more whether you have broken something.

**How to avoid it:** do one thing at a time. Either you change the *shape* of the program, and then the output must stay the same. Or you change what the program *does*, and then the shape stays the same.
:::

## Mixed quiz [Core]

These questions come from Parts 1 to 4.

```quiz
Q: `void clear(int x) { x = 0; }`. What does `n` contain after `int n = 5; clear(n);`?
- [ ] 0 :: `clear` only changes its own copy.
- [x] 5 :: Yes. The function got a copy, and the copy is gone.
- [ ] Anything at all :: Nothing here is undefined.
why: In C, every argument is copied. To change `n`, the function must hand back a value.

Q: Which test for `decide` finds the most likely mistake?
- [x] A temperature exactly at the limit :: Yes. `<` and `<=` differ only there.
- [ ] A temperature far below the target :: Nearly every wrong version gets this right.
- [ ] The same test ten times :: The function remembers nothing, so it gives the same answer ten times.
why: Mistakes live at the edges.

Q: `uint8_t x = 250; x += 10;` What does `x` contain?
- [ ] 260 :: A `uint8_t` ends at 255.
- [ ] It is undefined behaviour :: The sum is calculated as `int`, and 260 fits. Then it is converted, and for unsigned types, that is defined.
- [x] 4 :: Yes. The result is taken modulo 256: 260 - 256.
why: Unsigned types start again from 0.

Q: `int a = -1; unsigned int b = 1;` Why is `a < b` false?
- [ ] Because `<` compares only the size without the sign :: `<` compares values, but only after a conversion.
- [ ] Because of an overflow :: Nothing overflows here.
- [x] Because `a` is converted to `unsigned int` and becomes a huge number :: Yes. -1 becomes 4294967295.
why: If an `int` meets an `unsigned int`, the unsigned type wins.

Q: You want to know whether an addition of two `int`s will overflow. When do you test?
- [ ] After the addition, by checking whether the result is negative :: Then the undefined behaviour has already happened, and the compiler may remove your test.
- [ ] Never. The program stops by itself :: Only with a sanitizer.
- [x] Before the addition, for example with `a > INT_MAX - b` :: Yes, for a `b` that is not negative.
why: First ask, then calculate.

Q: What does `x & ~(1U << 3)` give?
- [ ] Only bit 3 of `x` :: That is `x & (1U << 3)`.
- [ ] `x` with bit 3 turned round :: For that you need `^`.
- [x] `x`, but bit 3 is certainly 0 :: Yes. All other bits stay as they are.
why: `~` makes a mask that has a 0 only at place 3.

Q: Why is `i = i++ + 1;` a bad line?
- [ ] It always adds 2 :: There is no "always" here.
- [ ] It is only hard to read :: It is that as well, but the real problem is worse.
- [x] `i` is changed twice without a fixed order, and that is undefined behaviour :: Yes. Write what you mean on two lines.
why: One change to a variable per statement is enough.

Q: `double x = 0.1 + 0.2;` Which test makes sense?
- [ ] `x == 0.3` :: The two rounding errors do not match, so this is false.
- [ ] `(int)x == 0` :: This is true for everything below 1.
- [x] Whether `x` is within a small tolerance of 0.3 :: Yes.
why: For calculated values, ask "close enough?"

Q: A function should be called for two motors at the same time and remember the last speed of each. What fits?
- [ ] A `static` variable in the function :: There is only one of it, so the motors would share it.
- [x] The caller keeps both values and hands them in :: Yes. Then the function works for any number of motors.
- [ ] A local variable in the function :: It is gone after each call.
why: `static` is for things that exist only once.

Q: In the shell, `./prog && echo ok` prints no `ok`, although `prog` ran without a crash. Why?
- [ ] `echo` works only with files :: It prints any text.
- [ ] A program has to print something first :: The output does not matter for `&&`.
- [x] `main` returned a number other than 0 :: Yes. For the shell, only 0 means success.
why: The exit status tells other programs whether it worked.
```

## Summary [Core]

::: summary
- Refactoring changes the shape of a program and not what it does. Go in small steps, and test after each one.
- Separate decisions from input and output. Decisions can then be tested without a user.
- Keep the state in one place, and hand it over as arguments.
- Give the numbers names. Then the rules can be read in the code.
- A function hands back one value. If two values change, call two functions, and let the caller store both results.

| Building block | Where it is in the thermostat |
|---|---|
| a decision that only calculates | `decide`, `next_room`, `to_tenths` |
| tests at each start | `run_tests` with `assert` |
| new value or old value | `target = read_target(target);` |
| 0 as "not possible" | `read_minutes` |
| names for numbers | `enum { HYSTERESIS = 5, ... };` |
:::

Your thermostat knows how warm it is *now*. It has already forgotten how warm it was five minutes ago. For that, it would need a hundred variables, or one that can hold a hundred values. That is what Part 5 begins with. But first, you get a tool for the crashes that will come with it.
