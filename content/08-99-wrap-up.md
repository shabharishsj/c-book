# Part 8 wrap-up

In 1975, Fred Brooks, who had led the development of a huge operating system at IBM, wrote a book about what he had learned from it. In it is a remark that has been passed on ever since. There are two ways to explain a program to somebody: a *flow chart*, which shows the steps one after the other, or the *tables*, which show what data there are. If you show him only your flow charts and hide your tables, he writes, he will go on being puzzled. But if you show him your tables, he will mostly not need the flow charts any more. They will be obvious.

Today, one would say: show me your structures. Whoever knows which data belong together, and which values are possible, can guess most of the functions.

Let us try this with your thermostat. It has eight loose variables in `main`, and one long `switch` with all the commands. In this wrap-up, it gets a few good types. After that, nearly all functions become shorter, and it is clear where a new feature belongs.

::: goals
- Turn loose variables into types that mean something
- Replace a `switch` with a table of names and functions
- Rebuild a program without changing its behaviour, and prove it
- Find out which chapters deserve a second look
:::

## What you can do now [Core]

| Can you ... | If not, look here |
|---|---|
| combine values that belong together, and make an array of them? | [Structs](08-01-structs.md) |
| say when a function gets a structure as a copy, and when as an address? | [Structs in functions](08-02-structs-in-functions.md) |
| give start values so that they survive a new member? | [Clean initialising and names](08-03-clean-initialising-and-names.md) |
| set, clear and test a flag without looking it up? | [Enums and flags](08-04-enums-and-flags.md) |
| say why a union needs a label? | [Unions](08-05-unions.md) |
| calculate the size of a structure on paper? | [Struct layout](08-06-struct-layout.md) |
| say when a bit-field is a bad idea? | [Bit-fields](08-07-bit-fields.md) |
| write a type whose inside nobody sees? | [Hiding the details](08-08-hiding-the-details.md) |
| free a linked list without reading freed memory? | [Hiding the details](08-08-hiding-the-details.md) |
| get from a member back to its structure? | [Flexible members and container_of](08-09-flexible-members-and-container-of.md) |
| write a memory pool with a free list? | [Memory pools](08-10-memory-pools.md) |

## Project: thermostat, version 4 [Core]

### What is new for the user

Nearly nothing, and this is intended. There are two new commands: `help` lists all commands with an explanation, and `mode` chooses between three ways to work:

| Mode | What the heating does |
|---|---|
| `auto` | keeps the target, as before |
| `frost` | keeps only 8.0 degrees, so that no pipe freezes. The target is remembered. |
| `off` | nothing. If it is on at the moment, it switches off in the next minute. |

The line of `status` gets the mode at the end. This is what it looks like:

```
THERMOSTAT 4
Type help for a list of commands.
> help
status   show the room and the heating
target   choose the temperature
mode     auto, frost or off
wait     let some minutes pass
history  show the last two hours
help     show this list
quit     end the program
> wait
Minutes (1-600): 40
minute 1: heating on at 18.0
minute 14: heating off at 20.6
minute 26: heating on at 19.4
minute 32: heating off at 20.6
Room 19.7, target 20.0, heating off, 19 min in total, mode auto
> mode
Mode (auto, frost, off): frost
> w
Minutes (1-600): 100
Room 9.7, target 20.0, heating off, 19 min in total, mode frost
> status
Room 9.7, target 20.0, heating off, 19 min in total, mode frost
> quit
Goodbye.
```

### The types

Begin with these, before you write a single function. Take a sheet of paper, and sort the eight variables from version 3: `room`, `target`, `minutes_on`, `history`, `stored`, `elapsed`, `heating`, `running`.

- **`history` and `stored`** make no sense without each other. So there is a `struct history` with both.
- **Everything that describes the device** goes into a `struct thermostat`: the room, the target, the mode, whether it is heating, the two counters `minutes_on` and `elapsed`, and the history as a structure in the structure.
- **`running`** says whether the program goes on. That has nothing to do with the device. So it stays a normal variable in `main`.
- **The modes** are an enum with three possibilities.
- **What has happened in one minute** can be several things at the same time. So: flags. `EVENT_SWITCHED` (`1u << 0`) means that the heating was switched on or off, and `EVENT_STORED` (`1u << 1`) that a reading was put into the history. (The output needs only the first one. The second one is useful for the tests.)

```layers alt="The menu knows the commands. The commands work with struct thermostat. It contains struct history. The decisions know only numbers."
Menu | `struct command` | its name, its help text, its function
Device | `struct thermostat` | room, target, mode, heating, minutes, and a `struct history`
Readings | `struct history` | the last twelve, and how many were stored in total
Decisions | `decide`, `next_room` | get only numbers, unchanged since version 2
```

### One minute as a function

In version 3, the loop in `wait` did everything at once: decide, print, calculate, store. Make two functions out of it. The first one is the device. It does all that happens in one minute, and does not print anything. (*Tick* is the sound of a clock. Functions that are called again and again after a fixed time are often called like this.)

```c part
/* Lets one minute pass. Hands back what has happened, as EVENT_ flags. */
unsigned int thermostat_tick(struct thermostat *t);
```

The second one, for the command `wait`, talks to the user. It calls the first one in a loop, looks at the flags, and prints. (The message shows the temperature *before* the change in this minute, so it must be remembered first.)

```flow alt="One minute. The command wait remembers the temperature and calls thermostat_tick. This decides, stores, and changes the room, and hands back flags. Is EVENT_SWITCHED set? If yes, wait prints the message. Then comes the next minute."
`wait` remembers the temperature, and calls `thermostat_tick(t)` -> `thermostat_tick` decides, changes the room and stores a reading if necessary. It prints nothing, and hands back flags -> Is `EVENT_SWITCHED` set? -yes-> `wait` prints "heating on" or "heating off" -> The next minute
Is `EVENT_SWITCHED` set? -no-> The next minute
```
 This is the same separation as in version 2: calculations on the one side, and input and output on the other.

What is the gain? You can test `thermostat_tick` with `assert` for a thousand minutes in a row, without a single `printf`. And in Part 17, a clock in the chip will call exactly this function once a minute.

### Commands as a table

In [Function pointers](06-08-function-pointers.md), names and functions still stood in two separate arrays. Now they belong together:

```c part
struct command {
    const char *name;
    const char *help;
    bool (*run)(struct thermostat *t);      /* false: end the program */
};

static const struct command commands[] = {
    {"status", "show the room and the heating", run_status},
    /* ... */
};
```

A new command is then *one* line in the table and one function. `help` goes through the table and prints it, and so it can never be out of date.

### Step by step

1. **Copy version 3** to `my-work/08-99/ex1.c`: your own, or the solution of the project in [the wrap-up of Part 5](05-99-wrap-up.md). Record what it prints: write some commands into a file `input.txt`, one per line (`status`, `wait`, `100`, `history`, `quit`), compile version 3 with `gcc -std=c17 ex1.c -o old`, and store its output with `./old < input.txt > old.txt`. (The `>` writes everything that the program prints into a file.)
2. **`struct history`.** Change only the functions that store and read the readings (in version 3, this array was called the ring). They get the address of the structure now. Adapt their calls in the tests with `assert` as well, but not the values that are expected. Then the tests must pass again.
3. **`struct thermostat`.** Replace the variables in `main`. The compiler shows you each place that you have forgotten.
4. **`thermostat_tick`** with its flags and tests.
5. **The table of commands**, with the old commands only.
6. **Compare.** Compile the new version as `new`, run `./new < input.txt > new.txt`, and compare: `diff old.txt new.txt`. `diff` prints the lines that are different, and nothing if the two files are equal. Up to here, it must print nothing.
7. **Only now the new features**: the new title with its second line, `help`, and `mode`.

::: tip First rebuild, then extend
Never do both in the same step. While rebuilding, the behaviour must stay *exactly* the same, and that can be checked with `diff`. While extending, it is supposed to change. If you mix the two, you no longer know for any difference whether it is intended.
:::

::: project 1 The tidy thermostat
Write version 4. Save it as `my-work/08-99/ex1.c`, and check it there with `python3 ../../tools/try.py 08-99 1`. The title is `THERMOSTAT 4`, and the second line `Type help for a list of commands.` In `help`, the commands stand in the order `status`, `target`, `mode`, `wait`, `history`, `help`, `quit`, each with `"%-8s %s\n"`. For an unknown mode, it prints `Not possible.` As in version 3, commands may be shortened, and modes as well: `w` means `wait`. If a word fits several of them, the first one in the table counts. So `h` means `history`, and `he` means `help`.

::: hint
`struct thermostat t = {.room = START_ROOM, .target = START_TARGET};` Design the modes so that 0 is `MODE_AUTO`.
:::

::: hint
Write a small function `bool wants_heat(const struct thermostat *t)` with a `switch` over the mode. For `auto`, it calls `decide(t->room, t->target, t->heating)` from version 3. For `frost`, it hands over a new constant `FROST_TARGET` in place of the target. It is 80, because all temperatures are in tenths of a degree. For `off`, the answer is always `false`. The names of the modes stand in a table `mode_names`, which the output needs as well.
:::

::: hint
The line "heating on at ..." shows the temperature *before* the change in this minute. So remember it before calling `thermostat_tick`.
:::

::: hint
`help` needs the table, and the table needs the function for `help`. Put a prototype in front of the table, and the function behind it. (`help` and `quit` get a parameter `t` like all the others, but do not need it. `(void)t;` tells the compiler that this is intended.)
:::

::: solution
```c file=ex1.c input="help\nwait\n40\nmode\nfrost\nw\n100\nstatus\nquit\n"
#include <assert.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>

/* Thermostat, version 4. All temperatures are in tenths of a degree. */
enum {
    START_ROOM = 180,
    START_TARGET = 200,
    FROST_TARGET = 80,
    HYSTERESIS = 5,       /* this much above and below the target */
    WARMING = 2,          /* per minute, with the heating on */
    COOLING = 1,          /* per minute, with the heating off */
    COLDEST = 50,         /* the room never gets colder */
    MAX_MINUTES = 600,
    INTERVAL = 10,        /* one reading every 10 minutes */
    HISTORY = 12,         /* so many readings are kept: 2 hours */
    WORD = 10             /* room for a command */
};

/* ---- types ---- */

enum mode { MODE_AUTO, MODE_FROST, MODE_OFF, MODE_COUNT };

/* What can happen in one minute. Several are possible at the same time. */
enum event {
    EVENT_SWITCHED = 1u << 0,
    EVENT_STORED = 1u << 1
};

/* A ring: the last HISTORY readings. */
struct history {
    int readings[HISTORY];
    int stored;                 /* all since the start, also the overwritten ones */
};

struct thermostat {
    int room;
    int target;
    int minutes_on;
    int elapsed;                /* minutes since the start */
    enum mode mode;
    bool heating;
    struct history history;
};

struct command {
    const char *name;
    const char *help;
    bool (*run)(struct thermostat *t);      /* false: end the program */
};

/* ---- decisions: no input, no output ---- */

/* Should the heating be on now? Between the limits, nothing changes. */
static bool decide(int room, int target, bool heating)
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
static int next_room(int room, bool heating)
{
    int next = heating ? room + WARMING : room - COOLING;

    return next < COLDEST ? COLDEST : next;
}

/* degrees must be from 0 to 100. The caller has checked it. */
static int to_tenths(double degrees)
{
    assert(degrees >= 0.0 && degrees <= 100.0);
    return (int)(degrees * 10.0 + 0.5);
}

/* ---- the history ---- */

static void history_add(struct history *h, int value)
{
    h->readings[h->stored % HISTORY] = value;
    h->stored++;
}

static int history_count(const struct history *h)
{
    return h->stored < HISTORY ? h->stored : HISTORY;
}

/* i = 0 is the oldest reading that is still there. */
static int history_get(const struct history *h, int i)
{
    assert(i >= 0 && i < history_count(h));
    return h->readings[(h->stored - history_count(h) + i) % HISTORY];
}

struct summary {
    int lowest;
    int highest;
    int average;
};

static struct summary history_summary(const struct history *h)
{
    int count = history_count(h);
    int total = 0;
    struct summary s = {0};

    assert(count > 0);
    s.lowest = s.highest = history_get(h, 0);
    for (int i = 0; i < count; i++) {
        int value = history_get(h, i);

        s.lowest = value < s.lowest ? value : s.lowest;
        s.highest = value > s.highest ? value : s.highest;
        total += value;
    }
    s.average = (total + count / 2) / count;
    return s;
}

/* ---- the device ---- */

static bool wants_heat(const struct thermostat *t)
{
    switch (t->mode) {
    case MODE_AUTO:
        return decide(t->room, t->target, t->heating);
    case MODE_FROST:
        return decide(t->room, FROST_TARGET, t->heating);
    case MODE_OFF:
    case MODE_COUNT:
        return false;
    }
    return false;
}

/* Lets one minute pass. Hands back what has happened, as EVENT_ flags. */
static unsigned int thermostat_tick(struct thermostat *t)
{
    unsigned int events = 0;
    bool wanted = wants_heat(t);

    if (wanted != t->heating) {
        t->heating = wanted;
        events |= EVENT_SWITCHED;
    }
    if (t->heating) {
        t->minutes_on++;
    }
    t->room = next_room(t->room, t->heating);
    t->elapsed++;
    if (t->elapsed % INTERVAL == 0) {
        history_add(&t->history, t->room);
        events |= EVENT_STORED;
    }
    return events;
}

/* ---- texts ---- */

/* Is start the beginning of text? An empty start does not count. */
static bool shortens(const char *start, const char *text)
{
    if (*start == '\0') {
        return false;
    }
    while (*start != '\0') {
        if (*start != *text) {
            return false;
        }
        start++;
        text++;
    }
    return true;
}

static const char *const mode_names[MODE_COUNT] = {
    [MODE_AUTO] = "auto",
    [MODE_FROST] = "frost",
    [MODE_OFF] = "off"
};

static bool parse_mode(const char *word, enum mode *mode)
{
    for (int i = 0; i < MODE_COUNT; i++) {
        if (shortens(word, mode_names[i])) {
            *mode = (enum mode)i;
            return true;
        }
    }
    return false;
}

/* ---- output ---- */

static void print_tenths(const char *label, int tenths)
{
    printf("%s%d.%d", label, tenths / 10, tenths % 10);
}

static void print_status(const struct thermostat *t)
{
    print_tenths("Room ", t->room);
    print_tenths(", target ", t->target);
    printf(", heating %s, %d min in total, mode %s\n",
           t->heating ? "on" : "off", t->minutes_on, mode_names[t->mode]);
}

static void print_history(const struct history *h, int elapsed)
{
    int count = history_count(h);

    for (int i = 0; i < count; i++) {
        int number = h->stored - count + i;         /* counted from the start */
        int value = history_get(h, i);

        printf("%4d min ago ", elapsed - (number + 1) * INTERVAL);
        print_tenths("", value);
        printf(" ");
        for (int k = 0; k < value / 10; k++) {
            printf("#");
        }
        printf("\n");
    }

    struct summary s = history_summary(h);

    print_tenths("lowest ", s.lowest);
    print_tenths(", highest ", s.highest);
    print_tenths(", average ", s.average);
    printf("\n");
}

/* ---- the commands: each gets the thermostat ---- */

static bool run_help(struct thermostat *t);

static bool run_status(struct thermostat *t)
{
    print_status(t);
    return true;
}

static bool run_target(struct thermostat *t)
{
    double wish = 0.0;

    printf("Target (5-30): ");
    if (scanf("%lf", &wish) == 1 && wish >= 5.0 && wish <= 30.0) {
        t->target = to_tenths(wish);
    } else {
        printf("Not possible.\n");
    }
    return true;
}

static bool run_mode(struct thermostat *t)
{
    char word[WORD] = "";

    printf("Mode (auto, frost, off): ");
    if (scanf("%9s", word) != 1 || !parse_mode(word, &t->mode)) {
        printf("Not possible.\n");
    }
    return true;
}

static bool run_wait(struct thermostat *t)
{
    int minutes = 0;

    printf("Minutes (1-%d): ", MAX_MINUTES);
    if (scanf("%d", &minutes) != 1 || minutes < 1 || minutes > MAX_MINUTES) {
        printf("Not possible.\n");
        return true;
    }
    for (int minute = 1; minute <= minutes; minute++) {
        int before = t->room;

        if (thermostat_tick(t) & EVENT_SWITCHED) {
            printf("minute %d: heating %s", minute, t->heating ? "on" : "off");
            print_tenths(" at ", before);
            printf("\n");
        }
    }
    print_status(t);
    return true;
}

static bool run_history(struct thermostat *t)
{
    if (history_count(&t->history) == 0) {
        printf("No readings yet.\n");
    } else {
        print_history(&t->history, t->elapsed);
    }
    return true;
}

static bool run_quit(struct thermostat *t)
{
    (void)t;
    return false;
}

static const struct command commands[] = {
    {"status", "show the room and the heating", run_status},
    {"target", "choose the temperature", run_target},
    {"mode", "auto, frost or off", run_mode},
    {"wait", "let some minutes pass", run_wait},
    {"history", "show the last two hours", run_history},
    {"help", "show this list", run_help},
    {"quit", "end the program", run_quit}
};

enum { COMMANDS = sizeof commands / sizeof commands[0] };

static bool run_help(struct thermostat *t)
{
    (void)t;
    for (int i = 0; i < COMMANDS; i++) {
        printf("%-8s %s\n", commands[i].name, commands[i].help);
    }
    return true;
}

/* NULL if there is no such command. */
static const struct command *find_command(const char *word)
{
    for (int i = 0; i < COMMANDS; i++) {
        if (shortens(word, commands[i].name)) {
            return &commands[i];
        }
    }
    return NULL;
}

/* ---- tests ---- */

static void test_decisions(void)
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
}

static void test_history(void)
{
    struct history h = {0};

    assert(history_count(&h) == 0);
    for (int i = 0; i < HISTORY; i++) {
        history_add(&h, 100 + i);
    }
    assert(history_count(&h) == HISTORY && history_get(&h, 0) == 100);

    /* one more: the oldest reading is overwritten */
    history_add(&h, 500);
    assert(history_count(&h) == HISTORY);
    assert(history_get(&h, 0) == 101 && history_get(&h, HISTORY - 1) == 500);

    struct summary s = history_summary(&h);

    assert(s.lowest == 101 && s.highest == 500);
}

static void test_device(void)
{
    struct thermostat t = {.room = START_ROOM, .target = START_TARGET};

    assert(thermostat_tick(&t) == EVENT_SWITCHED);
    assert(t.heating && t.room == START_ROOM + WARMING && t.minutes_on == 1);
    for (int i = 2; i < INTERVAL; i++) {
        assert(thermostat_tick(&t) == 0);
    }
    assert(thermostat_tick(&t) & EVENT_STORED);
    assert(t.history.stored == 1);

    /* a thousand minutes: never far from the target */
    for (int i = 0; i < 1000; i++) {
        thermostat_tick(&t);
        assert(t.room >= START_ROOM && t.room <= START_TARGET + HYSTERESIS + WARMING);
    }

    t.mode = MODE_FROST;
    for (int i = 0; i < 1000; i++) {
        thermostat_tick(&t);
        assert(t.room >= FROST_TARGET - HYSTERESIS - WARMING);
    }
    assert(t.room < 90 && t.target == START_TARGET);

    t.mode = MODE_OFF;
    for (int i = 0; i < 1000; i++) {
        thermostat_tick(&t);
    }
    assert(t.room == COLDEST && !t.heating);
}

static void test_words(void)
{
    enum mode mode = MODE_AUTO;

    assert(find_command("s")->run == run_status);
    assert(find_command("hist")->run == run_history);
    assert(find_command("he")->run == run_help);
    assert(find_command("historyx") == NULL);
    assert(find_command("") == NULL);
    assert(parse_mode("fr", &mode) && mode == MODE_FROST);
    assert(!parse_mode("hot", &mode) && mode == MODE_FROST);
}

/* ---- the menu ---- */

static void skip_line(void)
{
    int c = getchar();

    while (c != '\n' && c != EOF) {
        c = getchar();
    }
}

int main(void)
{
    struct thermostat t = {.room = START_ROOM, .target = START_TARGET};
    char word[WORD] = "";
    bool running = true;

    test_decisions();
    test_history();
    test_device();
    test_words();

    printf("THERMOSTAT 4\nType help for a list of commands.\n");
    while (running) {
        printf("> ");
        if (scanf("%9s", word) != 1) {
            break;
        }

        const struct command *command = find_command(word);

        if (command != NULL) {
            running = command->run(&t);
        } else {
            printf("Unknown command.\n");
        }
        skip_line();
    }
    printf("Goodbye.\n");
    return 0;
}
```

```output for=ex1.c
THERMOSTAT 4
Type help for a list of commands.
> help
status   show the room and the heating
target   choose the temperature
mode     auto, frost or off
wait     let some minutes pass
history  show the last two hours
help     show this list
quit     end the program
> wait
Minutes (1-600): 40
minute 1: heating on at 18.0
minute 14: heating off at 20.6
minute 26: heating on at 19.4
minute 32: heating off at 20.6
Room 19.7, target 20.0, heating off, 19 min in total, mode auto
> mode
Mode (auto, frost, off): frost
> w
Minutes (1-600): 100
Room 9.7, target 20.0, heating off, 19 min in total, mode frost
> status
Room 9.7, target 20.0, heating off, 19 min in total, mode frost
> quit
Goodbye.
```

```output for=ex1.c input="history\nstat\nw\n5\nh\nhello\nq\n"
THERMOSTAT 4
Type help for a list of commands.
> history
No readings yet.
> stat
Room 18.0, target 20.0, heating off, 0 min in total, mode auto
> w
Minutes (1-600): 5
minute 1: heating on at 18.0
Room 19.0, target 20.0, heating on, 5 min in total, mode auto
> h
No readings yet.
> hello
Unknown command.
> q
Goodbye.
```

```output for=ex1.c input="t\n22\nw\n155\nhist\nmode\nhot\nmode\no\nw\n10\nq\n"
THERMOSTAT 4
Type help for a list of commands.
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
Room 22.0, target 22.0, heating off, 65 min in total, mode auto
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
> mode
Mode (auto, frost, off): hot
Not possible.
> mode
Mode (auto, frost, off): o
> w
Minutes (1-600): 10
Room 21.0, target 22.0, heating off, 65 min in total, mode off
> q
Goodbye.
```
:::
:::

### Was it worth it?

`main` has fallen from about seventy-five lines to thirty. But look at something else. In which functions would you have to change something if

- the history should have 48 readings in place of 12? In none, only one number.
- there should be a mode `party`? In the enum, in `wants_heat` (the compiler tells you), and in the table of names. (And in the two texts for the user that list the modes.)
- the house gets a *second* room? `struct thermostat house[2];`. All functions already work with an address, so they do not care which room it is. With version 3, this would have meant seven new variables.

This is what Brooks meant: whoever has seen `struct thermostat`, `enum mode` and the table `commands` knows nearly everything about this program.

### Make it yours

- **Several rooms.** An array of thermostats with a name each, and a command `room` that chooses one. `wait` lets the time pass in all of them.
- **A diary.** Keep the last 20 events (switched, mode changed, target changed) in a ring of tagged unions, and print them with a command `diary`.
- **A holiday.** A mode with an end: `frost` for a number of minutes, and then back to `auto`. Where does the number belong?

::: in-firmware The same shape in the device
Version 4 already has the shape of a real program for a device. There, a clock in the chip calls `thermostat_tick` once a minute. The table of commands works in the same way for commands that arrive over a cable. And because everything that belongs to one thermostat is in its structure, the same code can control one room or eight. What is still missing: the settings are gone when you end the program. That is a topic of [Part 9](09-19-saving-data-that-travels.md).
:::

## One more repair [Core]

::: exercise 2 The broken to-do list
This program manages tasks in a linked list. A task is either measured in pages or in hours, and it can be urgent, late, both or neither. It should print:

```
call: 0.5 hours
report: 12 pages, urgent late
form: 2 pages, late
urgent: 1
```

There are six mistakes from all over Part 8. Save it as `ex2.c`, and use the sanitizers.

```c file=ex2-starter.c starter
#include <stdio.h>
#include <stdlib.h>

enum { TASK_URGENT = 1, TASK_LATE, TASK_DONE };
enum unit { UNIT_PAGES, UNIT_HOURS };

struct task {
    struct task *next;
    const char *name;
    unsigned int flags;
    enum unit unit;
    union {
        int pages;
        double hours;
    };
};

static struct task *task_add(struct task *first, struct task content)
{
    struct task *t = malloc(sizeof(t));

    if (t == NULL) {
        return first;
    }
    *t = content;
    t->next = first;
    return t;
}

static void task_print(const struct task *t)
{
    switch (t->unit) {
    case UNIT_PAGES:
        printf("%s: %d pages", t->name, t->pages);
    case UNIT_HOURS:
        printf("%s: %.1f hours", t->name, t->hours);
        break;
    }
    if (t->flags) {
        printf(",");
    }
    if (t->flags == TASK_URGENT) {
        printf(" urgent");
    }
    if (t->flags & TASK_LATE) {
        printf(" late");
    }
    printf("\n");
}

int main(void)
{
    struct task *first = NULL;
    int urgent = 0;

    first = task_add(first, (struct task){
        .name = "form", .pages = 2, .flags = TASK_LATE});
    first = task_add(first, (struct task){
        .name = "report", .pages = 12, .flags = TASK_URGENT | TASK_LATE});
    first = task_add(first, (struct task){
        .name = "call", .hours = 0.5});

    for (struct task *t = first; t != NULL; t = t->next) {
        task_print(t);
        if (t->flags & TASK_URGENT) {
            urgent++;
        }
    }
    printf("urgent: %d\n", urgent);

    for (struct task *t = first; t != NULL; t = t->next) {
        free(t);
    }
    return 0;
}
```

::: hint
The compiler finds one place with `-Wall -Wextra`, and the sanitizer two. For the rest, check: does each union have the right label, and is each flag tested with the right operator?
:::

::: hint
And look at the values of the three flags in binary, although the mistake does not show in this output yet.
:::

::: solution
```c file=ex2.c
#include <stdio.h>
#include <stdlib.h>

enum { TASK_URGENT = 1u << 0, TASK_LATE = 1u << 1, TASK_DONE = 1u << 2 };
enum unit { UNIT_PAGES, UNIT_HOURS };

struct task {
    struct task *next;
    const char *name;
    unsigned int flags;
    enum unit unit;
    union {
        int pages;
        double hours;
    };
};

static struct task *task_add(struct task *first, struct task content)
{
    struct task *t = malloc(sizeof *t);

    if (t == NULL) {
        return first;
    }
    *t = content;
    t->next = first;
    return t;
}

static void task_print(const struct task *t)
{
    switch (t->unit) {
    case UNIT_PAGES:
        printf("%s: %d pages", t->name, t->pages);
        break;
    case UNIT_HOURS:
        printf("%s: %.1f hours", t->name, t->hours);
        break;
    }
    if (t->flags) {
        printf(",");
    }
    if (t->flags & TASK_URGENT) {
        printf(" urgent");
    }
    if (t->flags & TASK_LATE) {
        printf(" late");
    }
    printf("\n");
}

int main(void)
{
    struct task *first = NULL;
    int urgent = 0;

    first = task_add(first, (struct task){
        .name = "form", .unit = UNIT_PAGES, .pages = 2, .flags = TASK_LATE});
    first = task_add(first, (struct task){
        .name = "report", .unit = UNIT_PAGES, .pages = 12,
        .flags = TASK_URGENT | TASK_LATE});
    first = task_add(first, (struct task){
        .name = "call", .unit = UNIT_HOURS, .hours = 0.5});

    for (struct task *t = first; t != NULL; t = t->next) {
        task_print(t);
        if (t->flags & TASK_URGENT) {
            urgent++;
        }
    }
    printf("urgent: %d\n", urgent);

    while (first != NULL) {
        struct task *next = first->next;

        free(first);
        first = next;
    }
    return 0;
}
```

```output for=ex2.c
call: 0.5 hours
report: 12 pages, urgent late
form: 2 pages, late
urgent: 1
```

The six: memory for a pointer only, the missing `break`, `==` with a flag, no label for the hours, reading after `free`, and `TASK_DONE` as 3, so the same as urgent and late together.
:::
:::

::: mistake Rebuilding without a safety net
"I am only tidying up, nothing can go wrong." Then somebody writes `>` in place of `<` while copying. There is no record of what the program did before, and so nobody notices the mistake for three weeks.

**How to avoid it:** before every rebuilding, record what the program does. An input file and the output for it are enough. Afterwards, `diff old.txt new.txt`. If it prints nothing, you may go on. It takes one minute.
:::

## Mixed quiz [Core]

These questions come from Parts 1 to 8.

```quiz
Q: `struct s { char a; double b; char c; };` What is `sizeof(struct s)` on a PC?
- [x] 24 :: Yes: `a` at 0, `b` at 8, `c` at 16, and rounded up to a multiple of 8.
- [ ] 10 :: This is the sum without gaps.
- [ ] 16 :: This would be so if the two characters were next to each other.
why: The largest alignment decides about the size.

Q: `int *p = malloc(10 * sizeof *p); p = realloc(p, 20 * sizeof *p);` What is wrong with it?
- [x] If `realloc` fails, the old address is lost :: Yes. Use a second variable.
- [ ] `sizeof *p` is not allowed here :: It is allowed, and even recommended.
- [ ] `realloc` needs a `free` before it :: On the contrary, that would be a serious mistake.
why: `NULL` would overwrite the only copy of the address.

Q: A function gets `const struct room *r`. What may it do?
- [x] `int n = r->number;` :: Yes, reading is allowed.
- [ ] `r->number = 5;` :: The `const` forbids this.
- [ ] `free(r);` :: It is only borrowed, and `free` does not accept a `const` pointer without a warning.
why: A pointer to `const` is a promise to only look.

Q: Which test finds out whether *both* flags A and B are set?
- [ ] `if (f & (A | B))` :: This is also true if only one of them is set.
- [ ] `if (f == A && f == B)` :: `f` cannot be equal to both.
- [x] `if ((f & (A | B)) == (A | B))` :: Yes.
why: Mask out the two bits, then compare with both.

Q: What does the compiler do with `struct thing t;` if it knows only `struct thing;`?
- [x] It reports an error :: Yes. The storage size is not known.
- [ ] It reserves 8 bytes :: That would be enough for a pointer, and not for the thing.
- [ ] It waits until the linker knows the size :: The size must be known when translating.
why: Only pointers to an incomplete type are possible.

Q: `char *s = "Hello"; s[0] = 'J';` What happens?
- [x] The behaviour is undefined, and mostly the program crashes :: Yes. A string literal must not be changed.
- [ ] `s` is now `Jello` :: This would be so with `char s[] = "Hello";`.
- [ ] The compiler reports an error :: Without a special option, it does not.
why: The letters are in the read-only data.

Q: Why does one often write `[KIND_A] = "a"` in a table of names?
- [ ] It makes the table smaller :: The size is the same.
- [x] So that the entry stays with its constant even if the order changes :: Yes.
- [ ] Without it, the compiler reports an error :: The short form is allowed, but it relies on the order.
why: The name says to whom the value belongs.

Q: What is the danger of `a = b` for a structure with a `char *` on the heap?
- [x] Both lead to the same text, and nobody knows who frees it :: Yes, a shallow copy.
- [ ] The text is copied twice :: It is not copied at all.
- [ ] The structures become different in size :: The size depends only on the type.
why: Only the address is copied.

Q: In a pool with a free list, a block is given back twice. When does one notice it?
- [ ] At once, because the pool stops the program :: Only if there is a check in it.
- [ ] Never, it has no effect :: The list is damaged.
- [x] Perhaps much later, when two users overwrite each other's data :: Yes.
why: The place of the mistake and the place of the damage are far apart.

Q: `for (unsigned int i = 5; i >= 0; i--)` How often does it run?
- [ ] 6 times :: It would be so with an `int`.
- [ ] 5 times :: The 0 would be included as well.
- [x] For ever :: Yes. An unsigned number is never less than 0. After 0 comes the largest number.
why: The condition is always true.
```

## Summary [Core]

::: summary
- First design the data, then the functions. Good types make the code short.
- What belongs together and changes together becomes a structure. One of several: an enum. Several at the same time: flags.
- A table of names, texts and functions replaces a long `switch`. Extending means: one more line.
- The device calculates, and the user interface prints. Then the device can be tested.
- Rebuilding and extending are two separate steps. In between, `diff` shows that nothing has changed.

| Building block | Where it is in the thermostat |
|---|---|
| state in one variable | `struct thermostat t` |
| structure in a structure | `t.history.stored` |
| several events | `EVENT_SWITCHED \| EVENT_STORED` |
| a `switch` without `default` | `wants_heat` |
| table with function pointers | `commands[]`, `command->run(&t)` |
:::

The program now has more than four hundred lines in one single file. One scrolls a lot. In Part 9, you learn how a program is spread over several files, what the compiler and the linker really do with them, and how to read and write files yourself, so that the thermostat no longer forgets its settings.
