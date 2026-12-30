# Enums and flags

Every file on Linux has nine yes-no answers: may its owner read it, write it, and run it as a program? May the users of a certain group do so? And may all others? One could store them in nine variables. Look at what the system does. (`touch` creates an empty file, `stat` shows here the rights of the file in two forms, and `chmod` changes them.)

```console setup="umask 022"
$ touch report.txt
$ stat -c '%A %a' report.txt
-rw-r--r-- 644
$ chmod 750 report.txt
$ stat -c '%A %a' report.txt
-rwxr-x--- 750
```

Nine answers, *one* small number. (The very first `-` is not one of the nine. It only says that this is a normal file and not a folder.) 750 is not seven hundred and fifty here. It is written in **octal**, the number system with the digits 0 to 7. Each digit stands for exactly three bits: reading counts 4, writing 2 and executing 1. So 7 is 4 + 2 + 1, all three, and 5 is 4 + 1, reading and executing.

```layers alt="The nine answers. The owner has the bits 1 1 1, which is the digit 7: read, write and execute. The group has 1 0 1, the digit 5: read and execute. All others have 0 0 0, the digit 0: nothing."
Who | owner | group | all others
read, write, execute | r w x | r - x | - - -
in binary | 111 | 101 | 000
as a digit | 7 | 5 | 0
```

Each bit is one answer.

This chapter gives *names* to numbers. First to numbers that stand for one of several possibilities, such as "red, yellow or green". And then to single bits that can be combined as you like.

::: goals
- Give names to a fixed set of possibilities with `enum`
- Let the compiler find a forgotten case in a `switch`
- Turn a name into text
- Pack several yes-no answers into one number, and set, clear and test them
:::

## One of several possibilities [Core]

You know `enum { MAX = 20 };` as a way to give a name to a constant. But the main purpose of `enum` is a different one: a *type* for a fixed set of possibilities.

```c file=light.c
#include <stdio.h>

enum light {
    LIGHT_RED,
    LIGHT_YELLOW,
    LIGHT_GREEN
};

enum light next_light(enum light now)
{
    switch (now) {
    case LIGHT_RED:
        return LIGHT_GREEN;
    case LIGHT_GREEN:
        return LIGHT_YELLOW;
    case LIGHT_YELLOW:
        return LIGHT_RED;
    }
    return LIGHT_RED;
}

int main(void)
{
    enum light light = LIGHT_RED;

    for (int i = 0; i < 4; i++) {
        printf("%d ", light);
        light = next_light(light);
    }
    printf("\n");
    return 0;
}
```

```output for=light.c
0 2 1 0
```

`enum light` is a type, just like `struct point`, and `enum light light` declares a variable with the name `light` of this type. (The tag and the variable may have the same name, as with structures.) Printed with `%d`, it shows its number. The names in the braces are its constants. They count up from 0: `LIGHT_RED` is 0, `LIGHT_YELLOW` is 1 and `LIGHT_GREEN` is 2.

You can also choose the numbers yourself: `enum status { OK = 200, NOT_FOUND = 404 };`. A constant without a number gets one more than the one before it. So in `enum { A = 10, B, C };`, `B` is 11 and `C` is 12.

What is it good for? Compare these two lines:

```c part
if (state == 2) { ... }
if (state == LIGHT_GREEN) { ... }
```

The first one can only be read by somebody who has the list in their head. In the debugger, too, you see `LIGHT_GREEN` and not `2`.

Two structures may both have a member `x`. With the constants of an enum, that is different: they are visible everywhere in the file, like the names of variables. So two enums with a constant `RED` would be an error. That is why one puts the name of the type in front: `LIGHT_RED`, `WINE_RED`.

## The forgotten case [Core]

The nicest thing about an enum comes from the compiler. We add a possibility, and forget it in the `switch`:

```c file=forgotten.c broken
#include <stdio.h>

enum light {
    LIGHT_RED,
    LIGHT_YELLOW,
    LIGHT_GREEN,
    LIGHT_BLINKING
};

static const char *light_name(enum light light)
{
    switch (light) {
    case LIGHT_RED:
        return "red";
    case LIGHT_YELLOW:
        return "yellow";
    case LIGHT_GREEN:
        return "green";
    }
    return "?";
}

int main(void)
{
    printf("%s\n", light_name(LIGHT_BLINKING));
    return 0;
}
```

```output for=forgotten.c
?
```

```output for=forgotten.c tool=compiler
forgotten.c: In function ‘light_name’:
forgotten.c:12:5: warning: enumeration value ‘LIGHT_BLINKING’ not handled in switch [-Wswitch]
   12 |     switch (light) {
      |     ^~~~~~
```

"enumeration value 'LIGHT_BLINKING' not handled in switch": the compiler has found the place that you have forgotten. In a large program, there are perhaps twenty such places, and you get a complete list for free.

But this works only **without `default`**. With a `default:`, the compiler believes that you have thought of everything. So for a `switch` over an enum:

1. List all possibilities.
2. Do not write a `default`.
3. Put the treatment of impossible values *behind* the `switch`, as in `return "?";` here.

Why is the last line necessary at all, if all possibilities are covered? Because an enum variable is only a number in the end. `enum light x = 77;` is allowed in C, and no compiler has to complain. Such a value can come from a file, from a network, or from a bug.

```quiz
Q: Why should a `switch` over an enum have no `default`?
- [ ] It is forbidden with an enum :: It is allowed.
- [x] Because the compiler can then warn when a new possibility is not covered :: Yes. With a `default`, it stays silent.
- [ ] Because it makes the program slower :: The speed plays no role.
why: The warning is a free checklist for later changes.
```

## From the name to the text [Core]

`printf` knows nothing about the names in your source code. They no longer exist in the finished program, except in the information for the debugger. If you want to print "green", you need a table. With what you have learned in [the previous chapter](08-03-clean-initialising-and-names.md), it is quickly written:

```c file=names.c
#include <stdio.h>

enum light {
    LIGHT_RED,
    LIGHT_YELLOW,
    LIGHT_GREEN,
    LIGHT_COUNT         /* always last: the number of possibilities */
};

static const char *light_name(enum light light)
{
    static const char *const names[LIGHT_COUNT] = {
        [LIGHT_RED] = "red",
        [LIGHT_YELLOW] = "yellow",
        [LIGHT_GREEN] = "green"
    };

    if ((unsigned int)light >= LIGHT_COUNT || names[light] == NULL) {
        return "?";
    }
    return names[light];
}

int main(void)
{
    for (int i = 0; i <= LIGHT_COUNT; i++) {
        printf("%s ", light_name(i));
    }
    printf("\n");
    return 0;
}
```

```output for=names.c
red yellow green ?
```

`light_name` protects itself against two things. A number that is not in the table: the cast to `unsigned int` turns a negative number into a very large one, so one comparison is enough. And a possibility that somebody has forgotten in the table: then the entry is `NULL`. (In the loop, an `int` is handed over where an `enum light` is expected. C allows this, because both are numbers.)

`LIGHT_COUNT` at the end is a common trick. Counting begins at 0, so the number of the last constant says how many constants stand before it. If you insert a new possibility before `LIGHT_COUNT`, its value becomes one larger by itself.

It has a price, though: `LIGHT_COUNT` is itself one of the possibilities now. So in every `switch` over this enum, GCC warns until you also write a `case LIGHT_COUNT:` with a `break;`. If you mostly use tables, write such a `..._COUNT` into your enum. If you mostly use `switch`, leave it out.

## Several answers in one number [Core]

A light is red *or* green. But a text can be bold *and* italic *and* underlined. For such things, one does not take the numbers 0, 1, 2, 3, but one **bit** each:

```c file=flags.c
#include <stdio.h>

enum style {
    STYLE_BOLD      = 1u << 0,
    STYLE_ITALIC    = 1u << 1,
    STYLE_UNDERLINE = 1u << 2,
    STYLE_STRIKE    = 1u << 3
};

static void show(const char *step, unsigned int style)
{
    printf("%-8s %2u  %s%s%s%s\n", step, style,
           style & STYLE_BOLD ? "bold " : "",
           style & STYLE_ITALIC ? "italic " : "",
           style & STYLE_UNDERLINE ? "underline " : "",
           style & STYLE_STRIKE ? "strike " : "");
}

int main(void)
{
    unsigned int style = STYLE_BOLD | STYLE_UNDERLINE;

    show("start", style);
    style |= STYLE_ITALIC;
    show("set", style);
    style &= ~STYLE_BOLD;
    show("clear", style);
    style ^= STYLE_STRIKE;
    show("toggle", style);
    style ^= STYLE_STRIKE;
    show("toggle", style);
    return 0;
}
```

```output for=flags.c
start     5  bold underline
set       7  bold italic underline
clear     6  italic underline
toggle   14  italic underline strike
toggle    6  italic underline
```

Such a bit is called a **flag**: a small flag that is up or down. `1u << 2` is the number with only bit 2 set, so 4. You know the operators from [Bitwise basics](04-12-bitwise-basics.md). There are four patterns that you should know by heart:

| To do this | Write this | Remember |
|---|---|---|
| set | `x \|= FLAG;` | "or" can only switch on |
| clear | `x &= ~FLAG;` | "and" with everything except FLAG |
| toggle | `x ^= FLAG;` | "exclusive or" turns it over |
| test | `if (x & FLAG)` | not 0 if the bit is set |

And `x & (A | B)` is true if *at least one* of them is set. If *both* have to be set, write `(x & (A | B)) == (A | B)`.

The variable is an `unsigned int` here, and not an `enum style`. C would allow both. But `enum style` would tell the reader "it is one of these four", and that is not true: `STYLE_BOLD | STYLE_UNDERLINE` is 5, and none of the four has this value. The enum only gives the names for the bits.

::: mental-model A switch with positions, and a row of light switches
An ordinary enum is a rotary switch, as on an oven: it stands at *one* position. When you turn it, the old one is gone.

Flags are a row of light switches in the hall. Each one is on or off, independently of the others. `|=` presses one down, `&= ~` presses it up, and `^=` presses it without looking.

**Where this breaks down:** with real light switches, switching one on cannot switch off all the others. In C, it can: if you write `x = FLAG` by mistake in place of `x |= FLAG`, only this one flag is set, and all others are off.
:::

This is how you decide:

```flow alt="Can several be true at the same time? If no, an enum that counts 0, 1, 2. If yes: does one often pass them to functions or store them all together? Then flags, one bit each. Otherwise separate bool variables."
Can several of them be true at the same time? -no-> A normal `enum`: 0, 1, 2, 3
Can several of them be true at the same time? -yes-> Do you often need them all together, for example as a parameter? -yes-> Flags: one bit each
Do you often need them all together, for example as a parameter? -no-> Separate `bool` variables
```

Flags are practical as parameters. Which call do you understand without looking it up?

```c part
open_window(400, 300, true, false, true, true);
open_window(400, 300, WINDOW_BORDER | WINDOW_RESIZABLE | WINDOW_VISIBLE);
```

::: in-firmware States and flags everywhere
Programs for devices use both forms all the time. The *state* of a device is an enum: `STATE_IDLE`, `STATE_HEATING`, `STATE_ERROR`. A `switch` over it is the heart of the program, and the warning about forgotten cases is especially valuable there. The *messages* of the hardware, on the other hand, are flags. For example, the part of a chip that receives characters over a cable has a certain address. If the program reads the number there, one bit means "a character has arrived", the next one "ready to send", and the next one "error". So `if (status & FLAG_RECEIVED)` is probably the most frequently written condition of all.
:::

## Mistakes everyone makes [Core]

::: mistake Counting flags up like an enum
```c file=not-powers.c broken
#include <stdio.h>

enum right {
    RIGHT_READ = 1,
    RIGHT_WRITE,
    RIGHT_DELETE,
    RIGHT_ADMIN
};

int main(void)
{
    unsigned int rights = RIGHT_READ | RIGHT_WRITE;

    if (rights & RIGHT_DELETE) {
        printf("All files deleted.\n");
    }
    return 0;
}
```

```output for=not-powers.c
All files deleted.
```

**What you see:** somebody who may read and write is suddenly allowed to delete.

**Why:** the names count 1, 2, 3, 4. But 3 is `11` in binary, so it consists of the bits of 1 and of 2. So `RIGHT_DELETE` is not a bit of its own, but the combination of the other two.

**Fixed:** `RIGHT_READ = 1u << 0`, `RIGHT_WRITE = 1u << 1`, `RIGHT_DELETE = 1u << 2`, ...

**How to avoid it:** always write flags with `1u << n`. Then a mistake catches the eye at once.
:::

::: mistake Comparing a flag with ==
```c file=flag-equal.c broken
#include <stdio.h>

enum {
    DOOR_OPEN = 1u << 0,
    DOOR_LOCKED = 1u << 1,
    DOOR_ALARM = 1u << 2
};

int main(void)
{
    unsigned int door = DOOR_OPEN | DOOR_ALARM;

    if (door == DOOR_ALARM) {
        printf("Alarm!\n");
    } else {
        printf("Everything is quiet.\n");
    }
    return 0;
}
```

```output for=flag-equal.c
Everything is quiet.
```

**What you see:** the alarm is set, but nobody hears it.

**Why:** `door` is 5, and not 4. With `==`, you ask "is *only* this flag set?".

**Fixed:** `if (door & DOOR_ALARM)`

**How to avoid it:** `==` for a normal enum, `&` for flags. Give the variable a name that shows it: `state` for the one, `flags` for the other.
:::

Some shorter ones:

- **`x & FLAG == 0`.** The `==` comes before the `&`. So this first asks whether `FLAG` is 0. The answer is no, so 0, and `x & 0` is always 0. The condition is never true. Write `(x & FLAG) == 0`. GCC warns with `-Wall`.
- **`x |= ~FLAG`** in order to clear. This sets all *others*. Clearing is `&= ~`.
- **A warning with `-Wconversion` when clearing.** Enum constants are of type `int`. `~` turns all bits over, also the one for the sign, so `~STYLE_BOLD` is a negative number. For the `&` with an `unsigned int`, it is converted, and its bits stay the same. So the result is right. If the warning disturbs you, write `~(unsigned int)STYLE_BOLD`.
- **`&&` in place of `&`.** `flags && FLAG` is true as soon as *any* flag is set.
- **Moving constants around in the middle.** If the number has been stored in a file, then `LIGHT_GREEN` in the old file suddenly means something else. For stored values, write down the numbers explicitly.

::: wondering
**How large is an enum?** This is implementation-defined. With GCC on the PC, it is as large as an `int`. On ARM microcontrollers, the compiler often takes the smallest type that is sufficient, so one byte.

**Can I go through all possibilities with a loop?** Yes, with an `int` as counter, if they count up without gaps.

**Why `1u` and not `1`?** With a signed `1`, `1 << 31` would be undefined. With `1u`, all 32 bits are allowed. (Only for the very last one, bit 31, an enum constant is not suitable in C17. See the exact rules.)
:::

::: tip Let 0 mean "nothing"
Begin a normal enum with a value for "unknown" or "none": `STATE_NONE`. Then a structure with `= {0}` has a sensible state. With flags, this comes by itself: 0 means that none is set.
:::

::: fun-fact The evil bit
Everything that is sent over the internet travels in small *packets*. At the beginning of each packet stand the address of the receiver and several flags. One single bit there is not used for anything. On 1 April 2003, Steven Bellovin, a well-known expert in network security, published a proposal for using it. It looked exactly like the official documents in which the rules of the internet are written down, and it has the number RFC 3514. But look at the date.

The proposal: whoever attacks somebody must set this bit in their packets. Everybody else leaves it at 0. Then a computer only needs to look at this one flag, and it can throw away everything that is evil. The joke is, of course, that no attacker would ever set it.

On the same day, a developer played along and built the "evil bit" into the operating system FreeBSD. According to reports, it was taken out again the next day. Besides the joke, there is something serious in it: a flag says only what the sender has *claimed*. This is true of every value that comes from outside.
:::

## A state machine [Deeper]

Think of a door. It is in one of three *states*: closed, open or locked. Three things can happen to it, the *events*: somebody pushes it, pulls it, or turns the key. And there are rules for which state comes next. For example, a closed door is open after pulling, but a locked one stays locked. This pattern, a **state machine**, is very common in programs. With two enums and a table, it is short and easy to check. The row is the present state, the column is the event, and there stands the next state:

```c file=machine.c
#include <stdio.h>

enum state { STATE_CLOSED, STATE_OPEN, STATE_LOCKED, STATE_COUNT };
enum event { EVENT_PUSH, EVENT_PULL, EVENT_KEY, EVENT_COUNT };

static const enum state next[STATE_COUNT][EVENT_COUNT] = {
    [STATE_CLOSED] = {
        [EVENT_PUSH] = STATE_CLOSED, [EVENT_PULL] = STATE_OPEN, [EVENT_KEY] = STATE_LOCKED
    },
    [STATE_OPEN] = {
        [EVENT_PUSH] = STATE_CLOSED, [EVENT_PULL] = STATE_OPEN, [EVENT_KEY] = STATE_OPEN
    },
    [STATE_LOCKED] = {
        [EVENT_PUSH] = STATE_LOCKED, [EVENT_PULL] = STATE_LOCKED, [EVENT_KEY] = STATE_CLOSED
    }
};

static const char *const state_names[STATE_COUNT] = {
    [STATE_CLOSED] = "closed", [STATE_OPEN] = "open", [STATE_LOCKED] = "locked"
};

int main(void)
{
    const enum event events[] = {
        EVENT_KEY, EVENT_PULL, EVENT_KEY, EVENT_PULL, EVENT_KEY, EVENT_PUSH
    };
    enum state state = STATE_CLOSED;

    printf("%s", state_names[state]);
    for (size_t i = 0; i < sizeof events / sizeof events[0]; i++) {
        state = next[state][events[i]];
        printf(" -> %s", state_names[state]);
    }
    printf("\n");
    return 0;
}
```

```output for=machine.c
closed -> locked -> locked -> closed -> open -> open -> closed
```

All the rules of the door are in the table. "What happens if one pulls at a locked door?" You look it up, and need not follow any `if`. Tables of this kind are used for keyboards, for network protocols and for lifts. You will meet them again in [Part 18](18-06-state-machines.md).

## The exact rules [Expert]

- The constants of an enum have the type `int` in C17, and their values must fit into an `int`. (So `1u << 31` as an enum constant is not allowed there. GCC accepts it as an extension.) C23 allows larger ones.
- Which integer type the *variable* has is implementation-defined. It must be able to hold all constants. With GCC on the PC, it is `unsigned int` if none is negative. That is why a check such as `light >= 0` can always be true: a negative number that is assigned becomes a very large positive one.
- GCC's option `-fshort-enums` chooses the smallest type. It is switched on by default for many ARM targets. If one file of a program is compiled with it and another one without, both have a different idea of the size of the same variable, and read the wrong bytes.
- C23 lets you fix the type: `enum light : unsigned char { ... };`.
- Two constants may have the same value: `LIGHT_FIRST = LIGHT_RED`. In a `switch`, only one of them may appear.
- Unlike in C++, a number can be assigned to an enum variable without a cast. Between two *different* enums, GCC warns with `-Wextra` (`-Wenum-conversion`).
- `-Wswitch` (in `-Wall`) stays silent if there is a `default`. `-Wswitch-enum` warns even then.

## Exercises [Core]

Save your answers in `my-work/08-04/`, and check them from there with
`python3 ../../tools/try.py 08-04 1`.

::: exercise 1 Predict, then change
What does this program print?

```c file=ex1-start.c
#include <stdio.h>

enum step { FIRST, SECOND, TENTH = 10, ELEVENTH };
enum flag { FLAG_A = 1u << 0, FLAG_B = 1u << 1, FLAG_C = 1u << 2 };

int main(void)
{
    unsigned int flags = FLAG_A | FLAG_C;

    printf("%d %d\n", SECOND, ELEVENTH);
    printf("%u\n", flags);
    flags ^= FLAG_A;
    flags |= FLAG_C;
    printf("%u\n", flags);
    return 0;
}
```

```output for=ex1-start.c predict
1 11
5
4
```

Save it as `ex1.c`. Change one line in `main` so that the last number is 1.

::: hint
Which bits are set after the first line of `main`?
:::

::: hint
1 means: only `FLAG_A`. So `FLAG_C` has to go, and `FLAG_A` has to be there.
:::

::: hint
Changing the line with `^=` is not enough, because the next one sets `FLAG_C` again. So change the line with `|=`. Before it, `flags` is 4, and afterwards, it should be 1. You may assign a new value, or turn over two flags at once.
:::

::: solution
```c file=ex1.c
#include <stdio.h>

enum step { FIRST, SECOND, TENTH = 10, ELEVENTH };
enum flag { FLAG_A = 1u << 0, FLAG_B = 1u << 1, FLAG_C = 1u << 2 };

int main(void)
{
    unsigned int flags = FLAG_A | FLAG_C;

    printf("%d %d\n", SECOND, ELEVENTH);
    printf("%u\n", flags);
    flags ^= FLAG_A;
    flags ^= FLAG_A | FLAG_C;
    printf("%u\n", flags);
    return 0;
}
```

```output for=ex1.c
1 11
5
1
```

`flags = FLAG_A;` would work as well. `^=` with two flags turns both over at once: C off, and A on.
:::
:::

::: exercise 2 Complete the file rights
As at the beginning of the chapter, the program should turn a number with nine rights into nine characters. (In C, a number that begins with 0 is octal. So `0644` in the program means the same as `644` in the terminal.) Complete the function. Save it as `ex2.c`.

```c file=ex2-starter.c starter
#include <assert.h>
#include <stdio.h>
#include <string.h>

/* The lowest bit is "others may execute", the highest of the nine is "owner may read". */
static void rights_text(unsigned int rights, char text[10])
{
    static const char letters[] = "rwxrwxrwx";

    /* your code here */
}

int main(void)
{
    char text[10] = "";

    rights_text(0644, text);
    assert(strcmp(text, "rw-r--r--") == 0);
    rights_text(0750, text);
    assert(strcmp(text, "rwxr-x---") == 0);
    rights_text(0, text);
    assert(strcmp(text, "---------") == 0);
    printf("All tests passed.\n");
    return 0;
}
```

::: hint
The letter at place `i` belongs to bit `8 - i`.
:::

::: hint
`text[i] = rights & (1u << (8 - i)) ? letters[i] : '-';` And do not forget the end mark.
:::

::: solution
```c file=ex2.c
#include <assert.h>
#include <stdio.h>
#include <string.h>

/* The lowest bit is "others may execute", the highest of the nine is "owner may read". */
static void rights_text(unsigned int rights, char text[10])
{
    static const char letters[] = "rwxrwxrwx";

    for (int i = 0; i < 9; i++) {
        text[i] = rights & (1u << (8 - i)) ? letters[i] : '-';
    }
    text[9] = '\0';
}

int main(void)
{
    char text[10] = "";

    rights_text(0644, text);
    assert(strcmp(text, "rw-r--r--") == 0);
    rights_text(0750, text);
    assert(strcmp(text, "rwxr-x---") == 0);
    rights_text(0, text);
    assert(strcmp(text, "---------") == 0);
    printf("All tests passed.\n");
    return 0;
}
```

```output for=ex2.c
All tests passed.
```
:::
:::

::: exercise 3 Repair the pizza
The program should print `cheese ham olives`, then `cheese olives`. It has four mistakes. Save it as `ex3.c`.

```c file=ex3-starter.c starter
#include <stdio.h>

enum topping { CHEESE, HAM, MUSHROOMS, OLIVES };

static void show(unsigned int pizza)
{
    if (pizza & CHEESE) {
        printf("cheese ");
    }
    if (pizza & HAM) {
        printf("ham ");
    }
    if (pizza & MUSHROOMS) {
        printf("mushrooms ");
    }
    if (pizza == OLIVES) {
        printf("olives ");
    }
    printf("\n");
}

int main(void)
{
    unsigned int pizza = CHEESE | HAM;

    pizza = OLIVES;
    show(pizza);
    pizza |= ~HAM;
    show(pizza);
    return 0;
}
```

::: hint
Write down the four values in binary. Which one has no bit at all?
:::

::: hint
Then: test, set and clear, one after the other, with the table of the four patterns beside it.
:::

::: solution
```c file=ex3.c
#include <stdio.h>

enum topping {
    CHEESE = 1u << 0,
    HAM = 1u << 1,
    MUSHROOMS = 1u << 2,
    OLIVES = 1u << 3
};

static void show(unsigned int pizza)
{
    if (pizza & CHEESE) {
        printf("cheese ");
    }
    if (pizza & HAM) {
        printf("ham ");
    }
    if (pizza & MUSHROOMS) {
        printf("mushrooms ");
    }
    if (pizza & OLIVES) {
        printf("olives ");
    }
    printf("\n");
}

int main(void)
{
    unsigned int pizza = CHEESE | HAM;

    pizza |= OLIVES;
    show(pizza);
    pizza &= ~HAM;
    show(pizza);
    return 0;
}
```

```output for=ex3.c
cheese ham olives
cheese olives
```
:::
:::

::: exercise 4 From an empty file
Write a program `ex4.c` for the game rock, paper, scissors. It reads moves as pairs of letters, for example `rp`, until the end of the input. `r`, `p` and `s` stand for the three moves. The first letter is Ada's, the second Bob's. For each pair, print the result, and at the end, the score.

Use `enum move` and `enum result` (`RESULT_DRAW`, `RESULT_ADA`, `RESULT_BOB`), a function `bool parse_move(char c, enum move *move)`, and a function `enum result play(enum move ada, enum move bob)`. An unknown letter gives `?`, and the pair does not count.

```
rp
rock paper: Bob
ss
scissors scissors: draw
xy
?
sp
scissors paper: Ada
Ada 1, Bob 1, draws 1
```

(The lines with two letters are typed.)

::: hint
Read with `char pair[3]` and `scanf("%2s", pair) == 1`. If only one letter comes, `pair[1]` is the end mark, and this is an unknown letter as well.
:::

::: hint
With the order rock 0, paper 1, scissors 2: each move beats the one before it, and rock beats scissors, as if they stood in a circle. `(ada - bob + 3) % 3` is 0 for a draw, 1 if Ada wins, and 2 if Bob wins. Those are exactly the numbers of `enum result`. You may calculate with enum values as with an `int`. But convert them first, `(int)ada - (int)bob`. With GCC, an enum variable can be unsigned, and then the difference could not become negative.
:::

::: solution
```c file=ex4.c input="rp\nss\nxy\nsp\n"
#include <stdbool.h>
#include <stdio.h>

enum move { MOVE_ROCK, MOVE_PAPER, MOVE_SCISSORS, MOVE_COUNT };
enum result { RESULT_DRAW, RESULT_ADA, RESULT_BOB, RESULT_COUNT };

static const char *const move_names[MOVE_COUNT] = {
    [MOVE_ROCK] = "rock", [MOVE_PAPER] = "paper", [MOVE_SCISSORS] = "scissors"
};

static const char *const result_names[RESULT_COUNT] = {
    [RESULT_DRAW] = "draw", [RESULT_ADA] = "Ada", [RESULT_BOB] = "Bob"
};

static bool parse_move(char c, enum move *move)
{
    switch (c) {
    case 'r':
        *move = MOVE_ROCK;
        return true;
    case 'p':
        *move = MOVE_PAPER;
        return true;
    case 's':
        *move = MOVE_SCISSORS;
        return true;
    default:
        return false;
    }
}

static enum result play(enum move ada, enum move bob)
{
    /* each move beats the one before it in the list */
    return (enum result)(((int)ada - (int)bob + 3) % 3);
}

int main(void)
{
    char pair[3] = "";
    int score[RESULT_COUNT] = {0};

    while (scanf("%2s", pair) == 1) {
        enum move ada = MOVE_ROCK;
        enum move bob = MOVE_ROCK;

        if (!parse_move(pair[0], &ada) || !parse_move(pair[1], &bob)) {
            printf("?\n");
            continue;
        }

        enum result result = play(ada, bob);

        printf("%s %s: %s\n", move_names[ada], move_names[bob], result_names[result]);
        score[result]++;
    }
    printf("Ada %d, Bob %d, draws %d\n",
           score[RESULT_ADA], score[RESULT_BOB], score[RESULT_DRAW]);
    return 0;
}
```

```output for=ex4.c
rp
rock paper: Bob
ss
scissors scissors: draw
xy
?
sp
scissors paper: Ada
Ada 1, Bob 1, draws 1
```

For `parse_move`, a `default` is right: `c` is a character and not an enum, and there are more than two hundred other ones.
:::
:::

::: challenge 5 Which days?
An alarm clock rings on certain days of the week. Store them as flags in a `uint8_t`. Write:

- `bool parse_days(const char *text, uint8_t *days)`: the text consists of seven characters, for example `MTWTF--`. A `-` means no, and any other character yes. Another length is an error.
- `int days_count(uint8_t days)`
- `int next_day(uint8_t days, int today)`: how many days until the next ringing, beginning with tomorrow? 1 to 7, and 0 if it never rings.

The program gets the text and today's number (0 = Monday to 6 = Sunday) as arguments, so in `argv[1]` and `argv[2]`:

```
$ ./ex5 MTWTF-- 4
5 days a week, next in 3 days
$ ./ex5 ------- 0
never
```

For wrong arguments, print a line on `stderr` and return 1.

::: hint
Bit `i` stands for day `i`: `days |= 1u << i`. (GCC may warn with `-Wconversion`. Then calculate in an `unsigned int`, and convert at the end.)
:::

::: hint
For `next_day`: a loop with `ahead` from 1 to 7, and in it the day `(today + ahead) % 7`.
:::

::: solution
```c file=ex5.c args="MTWTF-- 4"
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

enum { DAYS = 7 };

static bool parse_days(const char *text, uint8_t *days)
{
    unsigned int found = 0;

    if (strlen(text) != DAYS) {
        return false;
    }
    for (int i = 0; i < DAYS; i++) {
        if (text[i] != '-') {
            found |= 1u << i;
        }
    }
    *days = (uint8_t)found;
    return true;
}

static int days_count(uint8_t days)
{
    int count = 0;

    for (int i = 0; i < DAYS; i++) {
        if (days & (1u << i)) {
            count++;
        }
    }
    return count;
}

static int next_day(uint8_t days, int today)
{
    for (int ahead = 1; ahead <= DAYS; ahead++) {
        if (days & (1u << ((today + ahead) % DAYS))) {
            return ahead;
        }
    }
    return 0;
}

int main(int argc, char *argv[])
{
    uint8_t days = 0;

    if (argc != 3 || !parse_days(argv[1], &days)
        || strlen(argv[2]) != 1 || argv[2][0] < '0' || argv[2][0] > '6') {
        fprintf(stderr, "Usage: ex5 MTWTFSS day (0 to 6)\n");
        return 1;
    }

    int next = next_day(days, argv[2][0] - '0');

    if (next == 0) {
        printf("never\n");
    } else {
        printf("%d days a week, next in %d days\n", days_count(days), next);
    }
    return 0;
}
```

```output for=ex5.c
5 days a week, next in 3 days
```

```output for=ex5.c args="------- 0"
never
```

```output for=ex5.c args="--W---- 2"
1 days a week, next in 7 days
```

```output for=ex5.c args="MTW 2" exit=1
Usage: ex5 MTWTFSS day (0 to 6)
```

Seven days in one byte: this is exactly how clock chips for microcontrollers store their alarm days.
:::
:::

## Quiz [Core]

```quiz
Q: `enum size { SMALL = 5, MEDIUM, LARGE };` What is `LARGE`?
- [ ] 2 :: This would be so without `= 5`.
- [x] 7 :: Yes. After a chosen number, counting continues.
- [ ] 5 :: Only `SMALL` is 5.
why: Each constant without a number is one more than the one before.

Q: Which values are suitable for four flags?
- [ ] 0, 1, 2, 3 :: 0 has no bit, and 3 is the combination of 1 and 2.
- [ ] 1, 2, 3, 4 :: 3 is the combination of 1 and 2.
- [x] 1, 2, 4, 8 :: Yes, one bit each: `1u << 0` to `1u << 3`.
why: Every flag needs a bit that belongs to it alone.

Q: How do you clear a flag?
- [x] `flags &= ~FLAG;` :: Yes. It works in both cases.
- [ ] `flags -= FLAG;` :: This only works if it was set. Otherwise, everything is wrong afterwards.
- [ ] `flags ^= FLAG;` :: This turns it over. If it was cleared, it is set now.
why: "And" with everything except this flag.

Q: An enum variable comes from a file. What must you do with it?
- [x] Check whether it is one of the possibilities :: Yes. An enum variable can hold other numbers as well.
- [ ] Nothing, the compiler makes sure that only valid values appear :: The compiler does not know the file, and it does not check at run time.
- [ ] Convert it with a cast, then it is right :: A cast checks nothing.
why: An enum is a number with names, and not a fence.
```

## Summary [Core]

::: summary
- `enum` gives names to a fixed set of possibilities. Without a number, they count up from 0.
- A `switch` over an enum without a `default`: then the compiler reports forgotten cases.
- Names do not exist in the finished program. For texts, use a table with designated initialisers.
- Flags are single bits that can be combined. Define them with `1u << n`, and keep them in an unsigned variable.
- If a variable holds exactly one of several possibilities, compare with `==`. If it holds several flags at once, test each one with `&`.

| To do this | Write this |
|---|---|
| a type for possibilities | `enum light { LIGHT_RED, LIGHT_GREEN };` |
| name to text | `names[] = { [LIGHT_RED] = "red", ... }` |
| define a flag | `FLAG_X = 1u << 3` |
| combine | `FLAG_X \| FLAG_Y` |
| set, clear, toggle | `f \|= X;`, `f &= ~X;`, `f ^= X;` |
| test one, test all | `f & X`, `(f & (X \| Y)) == (X \| Y)` |
:::

An enum says *which* of several possibilities is the case. What if each possibility has different data? A circle has a radius, and a rectangle has a width and a height. Then the data of the possibilities can lie on top of each other, in the same place. That sounds dangerous, and it is, if one forgets which one is there. The next chapter shows how to do it safely.
