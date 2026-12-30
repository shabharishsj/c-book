# Part 5 wrap-up

In 1953, several passenger planes crashed, and nobody knew why. The Australian chemist David Warren took part in a discussion about these crashes, and thought: if only somebody had recorded the last hours in the cockpit! So he built a recorder for the voices and the data of the instruments.

It had room for four hours. But what should happen in the fifth hour? If it simply stopped, the most important part would be missing: the last minutes before the accident. So it began again at the front, and wrote over the oldest part. In that way, it always contained the *last* four hours, however long the plane had been flying. At first, hardly anybody was interested, and he was told to do his real work. Today, every large aircraft has such a recorder. It is called the "black box".

Your thermostat now gets such a memory. It keeps the last twelve readings, never more, for as long as it runs. The trick behind it is one of the most useful ones in all of firmware.

::: goals
- Keep the last readings in an array of fixed size, a ring buffer
- Let a program understand commands that are words
- Extend a program that works, without breaking it
- Find out which chapters deserve a second look
:::

## What you can do now [Core]

| Can you ... | If not, look here |
|---|---|
| say in which line a program crashed, and who called whom? | [Find your crash](05-01-find-your-crash.md) |
| go through an array without leaving it? | [Arrays](05-02-arrays.md) |
| say why a function also needs the length? | [Arrays and functions](05-03-arrays-and-functions.md) |
| look for the largest value, also if all are negative? | [Arrays and functions](05-03-arrays-and-functions.md) |
| add up the columns of a grid? | [Grids](05-04-grids.md) |
| say how many bytes `"Hello"` needs? | [Strings](05-05-strings.md) |
| read a word so that it can never be too long? | [Strings by hand](05-06-strings-by-hand.md) |
| compare two texts? | [Strings by hand](05-06-strings-by-hand.md) |

## Project: thermostat, version 3 [Core]

### What is new for the user

The commands are words now: `status`, `target`, `wait`, `history` and `quit`. Each can be shortened as you like, so `s`, `stat` and `status` mean the same. And `history` is new:

```
THERMOSTAT 3
Commands: status, target, wait, history, quit
> wait
Minutes (1-600): 40
minute 1: heating on at 18.0
minute 14: heating off at 20.6
minute 26: heating on at 19.4
minute 32: heating off at 20.6
Room 19.7, target 20.0, heating off, 19 min in total
> history
  30 min ago 20.0 ####################
  20 min ago 19.9 ###################
  10 min ago 20.4 ####################
   0 min ago 19.7 ###################
lowest 19.7, highest 20.4, average 20.0
> quit
Goodbye.
```

### The rules

- Every 10 minutes, counted from the start of the program, the temperature is stored, *after* the room has changed in this minute.
- Only the last 12 readings are kept.
- `history` prints them, the oldest one first. In front of each stands how many minutes ago it was. Behind it, there is one `#` for each full degree.
- After that come the lowest and the highest value and the average, rounded to tenths.
- Without any reading, it prints `No readings yet.`
- Everything else stays as in [version 2](04-99-wrap-up.md).

### The ring

Twelve places, and after the twelfth reading comes a thirteenth. Where does it go? One could move all values one place forward and put the new one at the end. But then, eleven values have to be moved for each new one.

It is easier to move *nothing* and simply write over the oldest one. The position goes round in a circle: 0, 1, 2, ... 11, 0, 1, 2, ... That is a [remainder](02-04-arithmetic.md):

```c
history[stored % HISTORY] = value;
stored++;
```

- `HISTORY` is a new constant in the `enum`: 12, the number of places.
- `int history[HISTORY]` is the array for the readings, in tenths of a degree. It is a new variable in `main`.
- `stored` is a new variable in `main`, too. It begins with 0.
- `value` is the temperature that is to be stored.

Put the first line into a function `store`. The second one stays in `main`, because a function could change only its own copy of `stored`.

`stored` counts *all* the readings since the start and never goes back. This one variable tells you everything:

| Question | Answer |
|---|---|
| Where does the next one go? | `stored % HISTORY` |
| How many are there? | `stored`, but at most `HISTORY` |
| Which reading is the oldest one that is still there? | the one with the number `stored` minus "how many are there" |

Here is a small ring with 4 places. Each reading has a number, counted from 0, and the remainder gives its place:

```layers alt="The readings number 0 to 9 and their places in a ring of 4: 0, 1, 2, 3, 0, 1, 2, 3, 0, 1. After ten readings, the numbers 6 to 9 are still there, and 0 to 5 have been overwritten."
Reading number | 0 | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 | 9
Place: number % 4 | 0 | 1 | 2 | 3 | 0 | 1 | 2 | 3 | 0 | 1
Still there? | no | no | no | no | no | no | yes | yes | yes | yes
```

After these ten readings, `stored` is 10, and 4 readings are there. So the oldest one is number 10 - 4 = 6, and it lies at place 6 % 4 = 2. From there, you go on to the places 3, 0 and 1, and you have all four in the right order.

In memory, it looks like this when the fifth reading comes:

```memory-diagram title="A ring with 4 places (yours has 12)"
# After 4 readings: full
[main]
history[0] | 1000 | 180
history[1] | 1004 | 182
history[2] | 1008 | 184
history[3] | 1012 | 186
stored | 1016 | 4
# The fifth one takes the place of the oldest
[main]
history[0] | 1000 | 188
history[1] | 1004 | 182
history[2] | 1008 | 184
history[3] | 1012 | 186
stored | 1016 | 5
```

This is called a **ring buffer**. It needs a fixed amount of memory, and storing always takes the same tiny time. And there is always room for a new value, because the oldest one is given up for it.

::: mental-model The round table
A round table has twelve plates. A cook goes round it and puts a fresh cake on each plate. After one round, the cook does not stop, but replaces the oldest cake, then the second oldest one, and so on. On the table are always the last twelve cakes.

**Where this breaks down:** if you look at the table, you see which cake is fresh. An array shows you nothing. Without the counter `stored`, you do not know where the oldest one is.
:::

### Words as commands

Read a word with a limit, and look for it in a table of all commands. The table is a [grid of characters](05-06-strings-by-hand.md), and an `enum` gives a name to each row. (The row for `history` is called `SHOW_HISTORY`, because the name `HISTORY` already means 12.) Then the `switch` stays as readable as before:

```c
enum { STATUS, TARGET, WAIT, SHOW_HISTORY, QUIT, COMMANDS, UNKNOWN = -1 };

static const char names[COMMANDS][WORD] = {
    [STATUS] = "status",
    [TARGET] = "target",
    /* ... and so on for the other three */
};


switch (find_command(word)) {
case STATUS:
    /* ... */
```

`COMMANDS` stands directly after the last real command, so it is 5, the number of commands. A shortened command fits if the *name in the table* begins with what was typed: `starts_with(names[i], word)`. Here is the whole way for one input:

```flow alt="The user types hist. Does status begin with hist? No. The same for target and wait. Does history begin with hist? Yes, so hand back 3, which is SHOW_HISTORY. The switch goes to its case. If no name fits, hand back UNKNOWN."
The user types `hist` -> Does the next name in the table begin with it? -no-> Is that the end of the table? -no-> Does the next name in the table begin with it?
Does the next name in the table begin with it? -yes-> Hand back the number of the row: 3, which is `SHOW_HISTORY` [good]
Is that the end of the table? -yes-> Hand back `UNKNOWN` [bad]
```
 You wrote `starts_with` in exercise 2 of [the last chapter](05-06-strings-by-hand.md). The search itself is a new function, `int find_command(const char word[])`. For the length of a word, take a constant `WORD` with the value 10. The longest command, `history`, needs only 8 places, but with two more, an input such as `historyx` is not cut off to `history`. So the word is read with `%9s`.

### Step by step

1. **Copy version 2** (yours, or the solution) to `my-work/05-99/ex1.c`.
2. **The ring, without the thermostat.** Write three functions, and test them: with an empty ring, with one that is exactly full, and with one more reading.
    - `void store(int history[], int stored, int value)` puts a value into its place.
    - `int available(int stored)` hands back how many readings are there: `stored`, but at most `HISTORY`.
    - `int copy_in_order(int list[], const int history[], int stored)` copies the readings into a normal array, the oldest one first, and hands back how many there were.
3. **Lowest, highest, average**, with tests.
4. **Build it in.** `main` gets three new variables: the array `history`, the counter `stored`, and `elapsed`, the minutes since the start. One `if` in the loop of `wait` stores.
5. **The output.** First only the numbers, then the bars.
6. **The words.** First the function `find_command` with its tests, and then change the menu.

::: tip Keep the ring small while testing
With `HISTORY = 3`, you can check everything in your head after four readings. If it works for 3, it also works for 12. And you have to change only one line, because the 12 has a name.
:::

::: project 1 The thermostat remembers
Write version 3. The state still lives in `main`, and the functions get the array and what they need as arguments. Save it as `my-work/05-99/ex1.c`, and check it with `python3 ../../tools/try.py 05-99 1`. Compile it also with the sanitizers.

::: hint
How do you find the oldest reading? If `stored` is 15 and 12 are kept, the oldest one has the number 3 (counted from 0). It lies at the place `3 % HISTORY`.
:::

::: hint
Let one function copy the readings into a normal array *in the right order*. Then the other functions need to know nothing about the ring: smallest, largest, average and printing work with a normal list.
:::

::: hint
Reading number `n`, counted from 0, was taken in minute `(n + 1) * 10`. From this and the minutes since the start, you get "how long ago".
:::

::: hint
For the average in tenths: `(total + count / 2) / count` rounds to the nearest whole number, so to the nearest tenth of a degree, without a `double`. (It is right only for totals that are not negative. The room never gets below 5 degrees, so that is fine here.)
:::

::: solution
```c file=ex1.c input="wait\n40\nhistory\nquit\n"
#include <assert.h>
#include <stdbool.h>
#include <stdio.h>

/* Thermostat, version 3. All temperatures are in tenths of a degree. */
enum {
    START_ROOM = 180,
    START_TARGET = 200,
    HYSTERESIS = 5,       /* this much above and below the target */
    WARMING = 2,          /* per minute, with the heating on */
    COOLING = 1,          /* per minute, with the heating off */
    COLDEST = 50,         /* the room never gets colder */
    MAX_MINUTES = 600,
    INTERVAL = 10,        /* one reading every 10 minutes */
    HISTORY = 12,         /* so many readings are kept: 2 hours */
    WORD = 10             /* room for a command */
};

enum { STATUS, TARGET, WAIT, SHOW_HISTORY, QUIT, COMMANDS, UNKNOWN = -1 };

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

/* ---- texts ---- */

/* Is start the beginning of text? */
bool starts_with(const char text[], const char start[])
{
    for (size_t i = 0; start[i] != '\0'; i++) {
        if (text[i] != start[i]) {
            return false;
        }
    }
    return true;
}

/* Hands back STATUS, TARGET and so on, or UNKNOWN. A command may be shortened. */
int find_command(const char word[])
{
    static const char names[COMMANDS][WORD] = {
        [STATUS] = "status",
        [TARGET] = "target",
        [WAIT] = "wait",
        [SHOW_HISTORY] = "history",
        [QUIT] = "quit"
    };

    for (int i = 0; i < COMMANDS; i++) {
        if (word[0] != '\0' && starts_with(names[i], word)) {
            return i;
        }
    }
    return UNKNOWN;
}

/* ---- the history: a ring of HISTORY places ----
   stored counts all readings since the start, also the overwritten ones. */

void store(int history[], int stored, int value)
{
    history[stored % HISTORY] = value;
}

int available(int stored)
{
    return stored < HISTORY ? stored : HISTORY;
}

/* Copies the readings into list, the oldest one first. Hands back how many. */
int copy_in_order(int list[], const int history[], int stored)
{
    int count = available(stored);
    int oldest = stored - count;

    for (int i = 0; i < count; i++) {
        list[i] = history[(oldest + i) % HISTORY];
    }
    return count;
}

int smallest(const int list[], int count)
{
    int best = list[0];

    assert(count > 0);
    for (int i = 1; i < count; i++) {
        best = list[i] < best ? list[i] : best;
    }
    return best;
}

int largest(const int list[], int count)
{
    int best = list[0];

    assert(count > 0);
    for (int i = 1; i < count; i++) {
        best = list[i] > best ? list[i] : best;
    }
    return best;
}

int average(const int list[], int count)
{
    int total = 0;

    assert(count > 0);
    for (int i = 0; i < count; i++) {
        total += list[i];
    }
    return (total + count / 2) / count;
}

void test_history(void)
{
    int history[HISTORY] = {0};
    int list[HISTORY] = {0};

    assert(copy_in_order(list, history, 0) == 0);

    for (int i = 0; i < HISTORY; i++) {
        store(history, i, 100 + i);
    }
    assert(copy_in_order(list, history, HISTORY) == HISTORY);
    assert(list[0] == 100);

    /* one more: the oldest reading is overwritten */
    store(history, HISTORY, 500);
    assert(copy_in_order(list, history, HISTORY + 1) == HISTORY);
    assert(list[0] == 101);
    assert(list[HISTORY - 1] == 500);

    assert(smallest(list, HISTORY) == 101);
    assert(largest(list, HISTORY) == 500);
    assert(average(list, 2) == 102);
}

void run_tests(void)
{
    assert(find_command("status") == STATUS);
    assert(find_command("s") == STATUS);
    assert(find_command("hist") == SHOW_HISTORY);
    assert(find_command("historyx") == UNKNOWN);
    assert(find_command("x") == UNKNOWN);
    assert(find_command("") == UNKNOWN);
    test_history();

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

void print_history(const int history[], int stored, int elapsed)
{
    int list[HISTORY] = {0};
    int count = copy_in_order(list, history, stored);

    if (count == 0) {
        printf("No readings yet.\n");
        return;
    }

    for (int i = 0; i < count; i++) {
        int number = stored - count + i;          /* counted from the start */
        int taken_at = (number + 1) * INTERVAL;

        printf("%4d min ago ", elapsed - taken_at);
        print_tenths(list[i]);
        printf(" ");
        for (int k = 0; k < list[i] / 10; k++) {
            printf("#");
        }
        printf("\n");
    }

    printf("lowest ");
    print_tenths(smallest(list, count));
    printf(", highest ");
    print_tenths(largest(list, count));
    printf(", average ");
    print_tenths(average(list, count));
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
    int history[HISTORY] = {0};
    int stored = 0;
    int elapsed = 0;
    bool heating = false;
    bool running = true;

    run_tests();

    printf("THERMOSTAT 3\n");
    printf("Commands: status, target, wait, history, quit\n");

    while (running) {
        char word[WORD] = "";

        printf("> ");
        if (scanf("%9s", word) != 1) {
            break;
        }

        switch (find_command(word)) {
        case STATUS:
            print_status(room, target, heating, minutes_on);
            break;

        case TARGET:
            target = read_target(target);
            break;

        case WAIT: {
            int minutes = read_minutes();

            for (int minute = 1; minute <= minutes; minute++) {
                bool wanted = decide(room, target, heating);

                if (wanted != heating) {
                    print_switched(minute, wanted, room);
                }
                heating = wanted;
                minutes_on += heating ? 1 : 0;
                room = next_room(room, heating);
                elapsed++;
                if (elapsed % INTERVAL == 0) {
                    store(history, stored, room);
                    stored++;
                }
            }
            if (minutes > 0) {
                print_status(room, target, heating, minutes_on);
            }
            break;
        }

        case SHOW_HISTORY:
            print_history(history, stored, elapsed);
            break;

        case QUIT:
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
THERMOSTAT 3
Commands: status, target, wait, history, quit
> wait
Minutes (1-600): 40
minute 1: heating on at 18.0
minute 14: heating off at 20.6
minute 26: heating on at 19.4
minute 32: heating off at 20.6
Room 19.7, target 20.0, heating off, 19 min in total
> history
  30 min ago 20.0 ####################
  20 min ago 19.9 ###################
  10 min ago 20.4 ####################
   0 min ago 19.7 ###################
lowest 19.7, highest 20.4, average 20.0
> quit
Goodbye.
```

```output for=ex1.c input="history\nstat\nw\n5\nh\nhello\nq\n"
THERMOSTAT 3
Commands: status, target, wait, history, quit
> history
No readings yet.
> stat
Room 18.0, target 20.0, heating off, 0 min in total
> w
Minutes (1-600): 5
minute 1: heating on at 18.0
Room 19.0, target 20.0, heating on, 5 min in total
> h
No readings yet.
> hello
Unknown command.
> q
Goodbye.
```

```output for=ex1.c input="t\n22\nw\n155\nhist\nabcdefghijklmnop\nq\n"
THERMOSTAT 3
Commands: status, target, wait, history, quit
> t
Target (5-30): 22
> w
Minutes (1-600): 155
minute 1: heating on at 18.0
minute 24: heating off at 22.6
minute 36: heating on at 21.4
minute 42: heating off at 22.6
minute 54: heating on at 21.4
minute 60: heating off at 22.6
minute 72: heating on at 21.4
minute 78: heating off at 22.6
minute 90: heating on at 21.4
minute 96: heating off at 22.6
minute 108: heating on at 21.4
minute 114: heating off at 22.6
minute 126: heating on at 21.4
minute 132: heating off at 22.6
minute 144: heating on at 21.4
minute 150: heating off at 22.6
Room 22.0, target 22.0, heating off, 65 min in total
> hist
 115 min ago 22.4 ######################
 105 min ago 21.7 #####################
  95 min ago 22.5 ######################
  85 min ago 21.5 #####################
  75 min ago 22.3 ######################
  65 min ago 21.6 #####################
  55 min ago 22.1 ######################
  45 min ago 22.0 ######################
  35 min ago 21.9 #####################
  25 min ago 22.4 ######################
  15 min ago 21.7 #####################
   5 min ago 22.5 ######################
lowest 21.5, highest 22.5, average 22.1
> abcdefghijklmnop
Unknown command.
> q
Goodbye.
```
:::
:::

### Was it worth it?

You have added new functions and variables. But how many of the *old* parts did you have to change? Only the menu, and one place in the loop. `decide`, `next_room`, `to_tenths` and all their tests are the same as before, letter by letter. That is the reward for the work of the last wrap-up. In a program with one long `main`, this extension would have been a day of searching.

`main` now has eight variables that live as long as the program. That is still all right, but it is becoming tight. In Part 8, you will put things that belong together into *one* variable, a structure.

### Make it yours

- **Draw it upright.** Print the history as a picture: one column for each reading, and one row for each degree, from 15 to 25. For that, take a grid of `char` with 11 rows and 12 columns, fill it with spaces, and put a `#` into each place that belongs to a reading.
- **An alarm for the trend.** If the temperature has fallen three times in a row, from one reading to the next, although the heating is on, print `Is a window open?`
- **Undo.** Keep the last five targets in a second ring, and write a command `back`.

::: in-firmware Rings everywhere
Suppose that another device sends bytes to a chip. They arrive at any time, also when the program is busy. So a small piece of code takes each byte at once and puts it into a ring. The main program fetches it from there when it has time. The small piece only writes, and the main program only reads. Keyboards, sound cards, network chips: they all work in this way. In [Part 14](14-06-ring-buffer.md), you will write a ring that can do that, and in Part 18, you will connect it to a chip.
:::

## One more repair [Core]

::: exercise 2 The broken word counter
This program should count the words in a fixed text and find the longest one. Words are separated by one or more spaces. It should print:

```
9 words
longest: quick (5)
```

If several words have the same length, the first one counts. The text is fixed, so no word in it is longer than 5 letters. There are six mistakes from all over Part 5. (In the solution, longer words are cut off as well, to be safe.) Save it as `ex2.c`, and use the sanitizers.

```c file=ex2-starter.c starter
#include <stdio.h>

enum { WIDTH = 5 };

size_t text_length(const char text[])
{
    return sizeof text;
}

int main(void)
{
    char text[] = "the quick brown fox  jumps over the lazy dog";
    char longest[WIDTH] = "";
    char word[WIDTH] = "";
    int words = 0;
    size_t used = 0;

    for (size_t i = 0; i < text_length(text); i++) {
        if (text[i] != ' ' && text[i] != '\0') {
            word[used] = text[i];
            used++;
        } else {
            words++;
            if (used >= text_length(longest)) {
                for (size_t k = 0; k <= used; k++) {
                    longest[k] = word[k];
                }
            }
            used = 0;
        }
    }
    printf("%d words\n", words);
    printf("longest: %s (%zu)\n", longest, text_length(longest));
    return 0;
}
```

::: hint
GCC warns about one place. Then ask yourself how many places a word with 5 letters needs, and whether the last word of the text is ever finished.
:::

::: hint
When is a word finished? At a space *or* at the end mark, but only if there were letters before it: two spaces in a row are not a word. And before you copy `word`, it needs an end mark.
:::

::: solution
```c file=ex2.c
#include <stdio.h>

enum { WIDTH = 20 };

size_t text_length(const char text[])
{
    size_t n = 0;

    while (text[n] != '\0') {
        n++;
    }
    return n;
}

int main(void)
{
    char text[] = "the quick brown fox  jumps over the lazy dog";
    char longest[WIDTH] = "";
    char word[WIDTH] = "";
    int words = 0;
    size_t used = 0;

    for (size_t i = 0; i <= text_length(text); i++) {
        if (text[i] != ' ' && text[i] != '\0') {
            if (used < WIDTH - 1) {
                word[used] = text[i];
                used++;
            }
        } else if (used > 0) {
            words++;
            word[used] = '\0';
            if (used > text_length(longest)) {
                for (size_t k = 0; k <= used; k++) {
                    longest[k] = word[k];
                }
            }
            used = 0;
        }
    }
    printf("%d words\n", words);
    printf("longest: %s (%zu)\n", longest, text_length(longest));
    return 0;
}
```

```output for=ex2.c
9 words
longest: quick (5)
```

The six mistakes: `sizeof` in place of the length, no room for the end mark, no end mark set, two spaces counted as a word, `>=` in place of `>`, and `<` in the head of the loop. With `<=`, the end mark is looked at as well, and it finishes the last word.
:::
:::

::: mistake Testing only with the example
Many versions of this program work with "the quick brown fox". They fail with two spaces, with a space at the end, with an empty text, or with a word that is longer than the array.

**How to avoid it:** the example in the exercise shows what the program *should* do. It is not a test. Ask for each loop: what if there is nothing there? What if it is exactly full? What if there is one too many?
:::

## Mixed quiz [Core]

These questions come from Parts 1 to 5.

```quiz
Q: A ring has 8 places, and `stored` is 21. Where does the next reading go?
- [ ] To place 8 :: The places go from 0 to 7.
- [x] To place 5 :: Yes. 21 % 8 is 5.
- [ ] To place 21 :: This is far outside of the array.
why: The remainder always brings the number back into the ring.

Q: `void f(int a[]) { a[0] = 9; }` is called with an array. What does the caller see?
- [ ] Nothing, because functions get copies :: Only the *address* is copied. The elements are the original.
- [ ] An error, because the size is missing :: It is allowed. The function just does not know the size.
- [x] The first element is 9 :: Yes. The function works on the original.
why: Arrays arrive as the address of their first element.

Q: `char s[] = "sea";` What is `sizeof s`?
- [x] 4 :: Yes, three letters and `'\0'`.
- [ ] 3 :: The end mark also needs a byte.
- [ ] 8 :: `s` is an array, and not an address.
why: Letters plus one.

Q: What does the loop `for (int i = 0; i <= n; i++) { total += a[i]; }` do with an array of `n` elements?
- [ ] It adds up all elements correctly :: It does that, but then it goes on.
- [ ] It leaves out the last one :: On the contrary.
- [x] It reads one element beyond the end :: Yes. `a[n]` does not exist, and so the behaviour is undefined.
why: From 0, smaller than the size.

Q: `if (name == "Ada")` is always false. Why?
- [x] It compares two addresses and not the letters :: Yes. For texts, you need a function.
- [ ] Capital letters are not equal to themselves :: Letters are not compared here at all.
- [ ] The end mark is missing :: Both have one.
why: `==` on arrays never looks inside.

Q: A program crashes, and the report names line 12 in your function `f`. Which question comes next?
- [ ] How can I leave out line 12? :: Then the crash is gone, and the mistake is not.
- [ ] Which computer do I need for it? :: The program is wrong on every computer.
- [x] Which value is wrong there, and where does it come from? :: Yes. Perhaps the caller handed over something wrong.
why: The place of the crash is only the beginning of the search.

Q: `uint8_t level = 200; level = level + 100;` What does `level` contain?
- [ ] 300 :: This does not fit into 8 bits.
- [ ] 255 :: C does not stop at the largest value.
- [x] 44 :: Yes. 300 - 256.
why: When a value is stored in an unsigned type, only the remainder is left.

Q: What is the greatest danger of `scanf("%s", word)`?
- [x] It writes beyond the end of the array if the word is too long :: Yes. With a limit, as in `%9s`, it cannot.
- [ ] It reads only one word and not the whole line :: That is so, but it is not dangerous.
- [ ] The `&` is missing :: An array needs none.
why: The function does not know how large the array is.

Q: `int grid[3][5];` How do you reach the last element?
- [ ] `grid[3][5]` :: These are the sizes. The indexes are one smaller.
- [ ] `grid[4][2]` :: The row comes first.
- [x] `grid[2][4]` :: Yes. Last row, last column.
why: Each index goes from 0 to its size minus 1.

Q: Why does `decide` get the room as a parameter and does not read it itself?
- [ ] Because parameters are faster than `scanf` :: Speed does not matter here.
- [ ] Because a function cannot call `scanf` :: It can.
- [x] Because it can then be tested without a device and without input :: Yes. That is why it has survived three versions without change.
why: Decisions that know nothing about input and output can be used everywhere.
```

## Summary [Core]

::: summary
- A ring buffer keeps the last values in a fixed array. The new one overwrites the oldest.
- One counter that never goes back is enough: its remainder is the place.
- Bring data into a simple order first. Then all other functions stay simple.
- Commands as words: a table of names, an `enum` for the rows, and a search.
- If a program is cut into good pieces, an extension touches only a few of them.

| Building block | Where it is in the thermostat |
|---|---|
| store in the ring | `history[stored % HISTORY] = value;` |
| from the oldest to the newest | `copy_in_order` |
| table of texts | `names[COMMANDS][WORD]` in `find_command` |
| read a word safely | `scanf("%9s", word)` |
| the number of rows, counted by the compiler | `COMMANDS`, directly after the last command in the `enum` |
:::

Again and again, you have read "that is an address, more about it in Part 6". Now it is time. In the next part, you learn the thing that C is famous and feared for, and you will see that you have already been using it for a long time.
