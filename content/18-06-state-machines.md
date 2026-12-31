# State machines

This is the control of a garage door. It has one button and a motor. The button lets the door move, stops it on the way, and then lets it move again. The program remembers all of this in four variables. Twice in this program, the door is stopped while it is *going down*, and then the button is pressed. Does the same thing happen both times?

```c file=flags.c std=gnu17
#include <stdbool.h>
#include <stdio.h>

static bool moving;
static bool up;
static bool stopped;
static bool open;

static void button(void)
{
    if (moving) {
        moving = false;
        stopped = true;
    } else if (open || !stopped) {
        up = !open;
        moving = true;
    } else {
        up = !up;
        moving = true;
    }
}

static void top_reached(void)
{
    moving = false;
    open = true;
}

static void bottom_reached(void)
{
    moving = false;
    open = false;
}

static void show(const char *what)
{
    printf("%-15s %s\n", what, !moving ? "stands still" : up ? "goes up" : "goes down");
}

int main(void)
{
    static void (*const story[])(void) = {
        button, button, button, button, button, top_reached, button, button, button,
        bottom_reached
    };

    for (size_t i = 0; i < sizeof story / sizeof story[0]; i++) {
        story[i]();
        show(story[i] == button ? "button" : story[i] == top_reached ? "top reached"
                                                                     : "bottom reached");
    }
    return 0;
}
```

```output for=flags.c predict
button          goes up
button          stands still
button          goes down
button          stands still
button          goes up
top reached     stands still
button          goes down
button          stands still
button          goes down
bottom reached  stands still
```

The first time, at the fifth button, the door turns round and goes up. The second time, at the eighth one, it goes on *down*. It is the same door in the same position, and the same button. But the answer is different.

The reason is hidden in the variables. `stopped` becomes `true` at the first stop, and then *never again* `false`. And `open` remains `true` after the door has been at the top once, until it is completely closed. So the program does not only depend on what the door is doing now, but also on what it did a long time ago. Nobody has planned this. And you can only find it if you go through all four variables with pencil and paper, line by line.

Four variables of type `bool` have 16 combinations. But a door only knows five situations: closed, going up, open, going down, stopped on the way. So several combinations mean the same situation (and behave differently all the same), and others make no sense at all. Nobody has written down which ones. In this chapter, you learn a form in which there are none.

::: goals
- Describe a device by its states, events and transitions
- Write a state machine with `switch`
- Write the same one as a table, and check that nothing has been forgotten
- Put times and limits into a state machine
- Recognise when hidden flags should become a state
:::

## States, events, transitions [Core]

Let us forget the code, and describe the door in words. At each moment, it is in exactly **one** of these situations:

`CLOSED`, `OPENING`, `OPEN`, `CLOSING`, `STOPPED`

Such a situation is called a **state**. And there are things that happen to the door: somebody presses the button, it reaches the top, it reaches the bottom, something is in its way. These are the **events**.

Now the only question is: *in this state, if this event comes, what is the next state?* Such a change is called a **transition**. All of them together fit into one table:

| State | button | top reached | bottom reached | obstacle |
|---|---|---|---|---|
| `CLOSED` | `OPENING` | - | - | - |
| `OPENING` | `STOPPED` | `OPEN` | - | - |
| `OPEN` | `CLOSING` | - | - | - |
| `CLOSING` | `STOPPED` | - | `CLOSED` | `OPENING` |
| `STOPPED` | `CLOSING` | - | - | - |

(We have decided here that a stopped door always goes down at the next press. One could decide this differently. But now it is written down, and it is the same each time.)

"-" means: nothing happens. This table is the complete behaviour of the door. You can show it to somebody who cannot program, and ask: "Is this what you want?" A thing with states, events and transitions is called a **state machine**.

```flow alt="The normal way of the door: closed, button, opening, top reached, open, button, closing, bottom reached, back to closed."
CLOSED -button-> OPENING -top reached-> OPEN -button-> CLOSING -bottom reached-> CLOSED
```

(This picture shows only the normal way. The table also contains stopping and the obstacle.)

What does the motor do? This follows from the state alone: up in `OPENING`, down in `CLOSING`, and otherwise off. So nobody needs a variable of its own for this.

::: mental-model A board game
Your piece stands on exactly one square. On each square, it says: "If you roll a 6, go to the castle. If you roll a 1, go to the swamp." You need not remember how you got there. The square alone tells you what can happen next.

The state is the square, the event is the dice, and the transition is the rule on the square.

**Where this breaks down:** in a game, you roll only when it is your turn. In a device, events come whenever they like, also those that make no sense on this square. So for each square, you have to decide about *every* event, even if the answer is "ignore it".
:::

## The machine as a switch [Core]

In C, the states become an `enum`, the events another one, and the transitions a `switch`:

```c file=door.h
#ifndef DOOR_H
#define DOOR_H

enum door_state { CLOSED, OPENING, OPEN, CLOSING, STOPPED, DOOR_STATES };
enum door_event { BUTTON, TOP, BOTTOM, OBSTACLE, DOOR_EVENTS };

/* The next state. The same one if the event has no meaning here. */
enum door_state door_next(enum door_state state, enum door_event event);

/* 1 up, -1 down, 0 off. */
int door_motor(enum door_state state);

const char *door_state_name(enum door_state state);
const char *door_event_name(enum door_event event);

#endif
```

```c file=door-switch.c std=gnu17 part
#include "door.h"

enum door_state door_next(enum door_state state, enum door_event event)
{
    switch (state) {
    case CLOSED:
        return event == BUTTON ? OPENING : CLOSED;
    case OPENING:
        return event == BUTTON ? STOPPED : event == TOP ? OPEN : OPENING;
    case OPEN:
        return event == BUTTON ? CLOSING : OPEN;
    case CLOSING:
        switch (event) {
        case BUTTON:
            return STOPPED;
        case BOTTOM:
            return CLOSED;
        case OBSTACLE:
            return OPENING;                     /* never press on somebody */
        case TOP:
        case DOOR_EVENTS:                       /* only the number of events */
            break;                              /* no meaning here */
        }
        return CLOSING;
    case STOPPED:
        return event == BUTTON ? CLOSING : STOPPED;
    case DOOR_STATES:
        break;
    }
    return STOPPED;                             /* a broken value: the safe side */
}
```

```c file=door-common.c std=gnu17 part
#include "door.h"

int door_motor(enum door_state state)
{
    return state == OPENING ? 1 : state == CLOSING ? -1 : 0;
}

const char *door_state_name(enum door_state state)
{
    static const char *const names[DOOR_STATES] = {
        [CLOSED] = "closed", [OPENING] = "opening", [OPEN] = "open",
        [CLOSING] = "closing", [STOPPED] = "stopped"
    };

    return state < DOOR_STATES ? names[state] : "?";
}

const char *door_event_name(enum door_event event)
{
    static const char *const names[DOOR_EVENTS] = {
        [BUTTON] = "button", [TOP] = "top", [BOTTOM] = "bottom", [OBSTACLE] = "obstacle"
    };

    return event < DOOR_EVENTS ? names[event] : "?";
}
```

`door_next` is a wonderful function to test: it has no memory, no hardware and no time. The same state and the same event always give the same result. So we can let a whole story run:

```c file=story.c std=gnu17 with="door-switch.c door-common.c"
#include <stdio.h>
#include "door.h"

int main(void)
{
    static const enum door_event story[] = {
        BUTTON, BUTTON, BUTTON, OBSTACLE, TOP, TOP, BUTTON, BOTTOM
    };
    enum door_state state = CLOSED;

    for (size_t i = 0; i < sizeof story / sizeof story[0]; i++) {
        enum door_state next = door_next(state, story[i]);

        printf("%-8s + %-8s -> %-8s motor %d\n", door_state_name(state),
               door_event_name(story[i]), door_state_name(next), door_motor(next));
        state = next;
    }
    return 0;
}
```

```output for=story.c
closed   + button   -> opening  motor 1
opening  + button   -> stopped  motor 0
stopped  + button   -> closing  motor -1
closing  + obstacle -> opening  motor 1
opening  + top      -> open     motor 0
open     + top      -> open     motor 0
open     + button   -> closing  motor -1
closing  + bottom   -> closed   motor 0
```

Each line tells the whole truth about one moment. Look at the sixth line: "top" comes a second time, although the door is already open. At the top, there is an electrical switch that the door presses, and such switches bounce. The machine ignores the second message, because the table says for this state: "stay here".

::: tip The compiler checks for forgotten states
Write a `case` for every value of the `enum`, and *no* `default`. Then `-Wall` warns you as soon as somebody adds a new state and forgets it here ("enumeration value not handled in switch"). A `default` would switch this help off. For damaged values, put the safe answer behind the `switch`, as in `door_next`.
:::

## The machine as a table [Core]

The table with the five states above was easy to read. Why not put it into the program just like this? You have seen the idea in [Enums and flags](08-04-enums-and-flags.md):

```c file=door-table.c std=gnu17 part
#include "door.h"

/* One row for each state, one column for each event. Every place is filled in. */
static const unsigned char next[DOOR_STATES][DOOR_EVENTS] = {
    /*             BUTTON               TOP               BOTTOM              OBSTACLE */
    [CLOSED]  = {[BUTTON] = OPENING, [TOP] = CLOSED,  [BOTTOM] = CLOSED,  [OBSTACLE] = CLOSED},
    [OPENING] = {[BUTTON] = STOPPED, [TOP] = OPEN,    [BOTTOM] = OPENING, [OBSTACLE] = OPENING},
    [OPEN]    = {[BUTTON] = CLOSING, [TOP] = OPEN,    [BOTTOM] = OPEN,    [OBSTACLE] = OPEN},
    [CLOSING] = {[BUTTON] = STOPPED, [TOP] = CLOSING, [BOTTOM] = CLOSED,  [OBSTACLE] = OPENING},
    [STOPPED] = {[BUTTON] = CLOSING, [TOP] = STOPPED, [BOTTOM] = STOPPED, [OBSTACLE] = STOPPED}
};

enum door_state door_next(enum door_state state, enum door_event event)
{
    if (state >= DOOR_STATES || event >= DOOR_EVENTS) {
        return STOPPED;                         /* a broken value: the safe side */
    }
    return (enum door_state)next[state][event];
}
```

Such a machine is called **table-driven**. Apart from the check for broken values, the program has become one line, and the whole behaviour is in the data. The table has 5 x 4 places of one byte each, so it needs 20 bytes. Nobody has to read the program any more to understand the door, only the table.

Both versions have the same header. So we can ask whether they really do the same, for *every* combination. There are only 5 times 4. Since both functions have the same name, we rename one of them while compiling:

```c file=same.c std=gnu17 part
#include <stdio.h>
#include "door.h"

enum door_state switch_next(enum door_state state, enum door_event event);

int main(void)
{
    int different = 0;

    for (enum door_state s = CLOSED; s < DOOR_STATES; s++) {
        for (enum door_event e = BUTTON; e < DOOR_EVENTS; e++) {
            if (door_next(s, e) != switch_next(s, e)) {
                printf("%s + %s differs\n", door_state_name(s), door_event_name(e));
                different++;
            }
        }
    }
    printf("%d of %d are different\n", different, DOOR_STATES * DOOR_EVENTS);
    return 0;
}
```

```console
$ gcc -std=c17 -Wall -Wextra -c -Ddoor_next=switch_next door-switch.c
$ gcc -std=c17 -Wall -Wextra same.c door-switch.o door-table.c door-common.c -o same
$ ./same
0 of 20 are different
```

How often can you test a program *completely*, with all possible inputs? With a state machine, you nearly always can. This is one of the best reasons to write one.

### Rules in a list

If there are many states, and most places in the table say "nothing happens", a list of rules is shorter. Each rule can also bring a function along that is called at this transition, the **action**:

```c file=rules.c std=gnu17 with="door-common.c"
#include <stdio.h>
#include "door.h"

struct rule {
    enum door_state from;
    enum door_event event;
    enum door_state to;
    void (*action)(void);               /* NULL: nothing special */
};

static void lamp_on(void)
{
    printf("  lamp on\n");
}

static void warn(void)
{
    printf("  beep! something is in the way\n");
}

static const struct rule rules[] = {
    {CLOSED,  BUTTON,   OPENING, lamp_on},
    {OPENING, BUTTON,   STOPPED, NULL},
    {OPENING, TOP,      OPEN,    NULL},
    {OPEN,    BUTTON,   CLOSING, NULL},
    {CLOSING, BUTTON,   STOPPED, NULL},
    {CLOSING, BOTTOM,   CLOSED,  NULL},
    {CLOSING, OBSTACLE, OPENING, warn},
    {STOPPED, BUTTON,   CLOSING, NULL}
};

static enum door_state step(enum door_state state, enum door_event event)
{
    for (size_t i = 0; i < sizeof rules / sizeof rules[0]; i++) {
        const struct rule *r = &rules[i];

        if (r->from == state && r->event == event) {
            if (r->action != NULL) {
                r->action();
            }
            return r->to;
        }
    }
    return state;                       /* no rule: ignore it */
}

int main(void)
{
    static const enum door_event story[] = {BUTTON, TOP, BUTTON, OBSTACLE};
    enum door_state state = CLOSED;

    for (size_t i = 0; i < sizeof story / sizeof story[0]; i++) {
        printf("%s\n", door_event_name(story[i]));
        state = step(state, story[i]);
        printf("  now %s\n", door_state_name(state));
    }
    return 0;
}
```

```output for=rules.c
button
  lamp on
  now opening
top
  now open
button
  now closing
obstacle
  beep! something is in the way
  now opening
```

| Form | Good for | Weak point |
|---|---|---|
| `switch` | few states, very different work in each | long; the overview gets lost |
| table | many events that matter nearly everywhere | becomes wide |
| list of rules | many states with few events each | missing rules are not noticed |
| one function per state | large, independent states (see [Function pointers](06-08-function-pointers.md)) | the transitions are spread out |

There is no best one. Take the one in which you can see at a glance whether a rule is missing.

## Time is an event, too [Core]

What if the motor is broken, and "top" never comes? Then our door stays in `OPENING` for ever, and the motor hums until it burns. So there is one more event: **the time is over**. For this, the machine remembers *since when* it has been in its state.

To keep the example short, this door is a little simpler: it cannot be stopped, and the obstacle is missing. In return, there is a new state `FAULT` for "something is broken". The three sensors come as parameters of type `bool`, and the time limit is asked in each round, before all other events:

```c file=timed.c std=gnu17
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

enum state { CLOSED, OPENING, OPEN, CLOSING, FAULT, STATES };

static const char *const names[STATES] = {"closed", "opening", "open", "closing", "fault"};

/* How long a state may last, in ms, and where it goes after that. 0: for ever. */
static const struct limit {
    uint32_t ms;
    enum state then;
} limits[STATES] = {
    [OPENING] = {20000, FAULT},
    [OPEN] = {60000, CLOSING},          /* closes by itself after a minute */
    [CLOSING] = {20000, FAULT}
};

struct door {
    enum state state;
    uint32_t since;
};

/* The only place at which the state changes. */
static void enter(struct door *d, enum state next, uint32_t now)
{
    printf("%6u ms: %s -> %s\n", (unsigned)now, names[d->state], names[next]);
    d->state = next;
    d->since = now;
}

/* Call it in each round of the main loop. */
static void update(struct door *d, uint32_t now, bool button, bool top, bool bottom)
{
    const struct limit *l = &limits[d->state];

    if (l->ms != 0 && now - d->since >= l->ms) {
        enter(d, l->then, now);
    } else if (d->state == CLOSED && button) {
        enter(d, OPENING, now);
    } else if (d->state == OPENING && top) {
        enter(d, OPEN, now);
    } else if (d->state == CLOSING && bottom) {
        enter(d, CLOSED, now);
    }
}

int main(void)
{
    struct door d = {.state = CLOSED};

    for (uint32_t now = 0; now < 120000; now += 100) {
        /* the button at 1 s, the top at 13 s, but the bottom never reports */
        update(&d, now, now == 1000, now == 13000, false);
    }
    return 0;
}
```

```output for=timed.c
  1000 ms: closed -> opening
 13000 ms: opening -> open
 73000 ms: open -> closing
 93000 ms: closing -> fault
```

Two things have changed, and both are worth keeping:

1. **`enter` is the only place that changes the state.** So there is one place for the message, one for the time, and one for everything that has to happen at each change. If you want to know what the device was doing before a failure, let `enter` write into a ring (a flight recorder, as in [the thermostat of Part 14](14-99-wrap-up.md)). This is often all that you need to find a mistake.
2. **The time limits are data.** For each state, one can see how long it may last. (Careful: if you forget a state in `limits`, its time is 0, and this means "for ever" here. So look at this table again for each new state.)

In `FAULT`, the motor is off, and nothing leads out. Somebody has to come and look. This is also a decision, and it is better than trying it again and again.

::: mistake Waiting inside a state
**What you see:** the door reacts to an obstacle only after two seconds.

**Why:** in the state `CLOSING`, it says `lamp_on(); delay_ms(2000); motor_down();`. (`delay_ms` waits in a loop until the time is over.) During the two seconds, `update` does not return, so no event is seen.

**How to avoid it:** a pause is a state. Put `WARNING` between `OPEN` and `CLOSING`, with a limit of 2000 ms that leads to `CLOSING`. In it, all events are looked at, as in every other state. The rule: **whenever you want to wait for something in the middle of a state, a state is missing.**
:::

::: mistake A state and a flag
**What you see:** besides `state`, the module has `bool was_stopped` and `bool first_time`. Now and then, the door goes in the wrong direction.

**Why:** the flags are hidden states. With two of them, each of your states exists in four versions, and the table describes only one. It is the program from the beginning again.

**How to avoid it:** for each flag, ask: "does the machine behave differently because of it?" If no, the flag does no harm. If yes, make a state of it. For example, `STOPPED` could become `STOPPED_UP` and `STOPPED_DOWN`, so that the button always reverses the direction.
:::

::: bug-story "What happens when I press this button?"
In December 1982, the Israeli computer scientist David Harel began to work as an adviser at a maker of aircraft. The engineers there were developing a fighter plane with a very complicated cockpit, and they wanted help with describing exactly what it should do. They were excellent people, who knew everything about radar, flight or displays. But they had a problem: they could not agree on how the whole system should *behave*.

So Harel asked very simple questions, such as: "What happens when this button is pressed?" Somebody then opened a document of two thick volumes, looked for page 389, and read out a sentence. Harel asked on: and if the plane is in *this* mode at the moment? By the fifth or sixth question, the engineers were no longer sure. By the eighth or ninth, even the customer, who had ordered the plane, did not know the answer.

The answers were not wrong. They were missing, and nobody had noticed, because thousands of sentences do not show their gaps.

But Harel noticed how the engineers talked: "When the plane is in *this* mode, and one presses *that*, it goes into ...". They were thinking in states. So he drew their sentences as boxes and arrows, and invented a notation for it, in which boxes can lie inside boxes. He called them *statecharts*. With them, one could see at a glance what was still missing. Today, they are part of UML, a widely used collection of diagrams for software.

What it teaches: a table with one place for each state and each event asks *all* of these questions by itself. An empty place is a question that nobody has answered yet.
:::

::: in-firmware Several machines side by side
A device rarely has only one state machine. The garage has one for the door, one for the lamp (off, on, blinking), and one for each button (up, bouncing, down). In the super loop, each gets its turn once per round. Do not put them together into one large machine: 5 states of the door times 3 of the lamp times 3 of the button would be 45. Let them send each other events instead: "the door has entered `CLOSING`" is an event for the lamp. For this, `enter` of the door can put a message into a queue, as in [Fast and safe handlers](18-02-fast-and-safe-handlers.md).

You have written small state machines before, without the name: `button_update`, the blinking pattern from the [previous chapter](18-05-polling-interrupts-or-dma.md), and the measurement with `running`.
:::

::: wondering
**Where do I check values, such as "only if the temperature is above 30"?** Such a condition at a transition is called a *guard*. In a `switch`, it is an `if`. In a list of rules, it becomes one more column with a function that returns `bool`. Often it is easier to make an event of it: "too hot".

**How many states are normal?** From 3 to about 10. If it has 25, there are probably two machines in it.

**Do I need a tool that draws the diagram and generates the code?** There are some, and for very large machines, they help. For most devices, a table in the program, as above, is enough.
:::

## States inside states [Deeper]

Suppose that our door gets an emergency button. In *every* state, it must lead to `STOPPED`. In the table, one has to enter it five times, and in a machine with 15 states, 15 times. One of them is forgotten.

Harel's idea was a box around a group of states. An arrow that begins at the outer box counts for all states inside. In C, you can imitate this with two levels. `inner_next` is the normal table. If it returns the same state, the inner state has nothing to say about this event. Then the outer box is asked:

```c
enum state next_state(enum state s, enum event e)
{
    enum state next = inner_next(s, e);         /* the normal table */

    if (next == s && e == EMERGENCY) {
        return STOPPED;                         /* counts for all */
    }
    return next;
}
```

For an emergency, the other order is even better: ask the outer one *first*, so that no inner state can answer differently by mistake.

Statecharts know two more useful things. *Entry* and *exit actions* belong to the state, and not to the transition. "Lamp on when entering `OPENING`" then holds no matter where one comes from. In our C version, `enter` is the place for them. And *history*: after an interruption, one goes back to the inner state in which one was before. In C, this is one more variable: `enter` stores the old state in it.

## Exercises [Core]

The exercises run on the PC. Save your answers in `my-work/18-06/`.

::: exercise 1 The turnstile
This is a turnstile, as in an underground station. What does the program print?

```c file=ex1.c std=gnu17
#include <stdio.h>

enum state { LOCKED, UNLOCKED, STATES };
enum event { COIN, PUSH, EVENTS };

static const enum state next[STATES][EVENTS] = {
    [LOCKED] = {[COIN] = UNLOCKED, [PUSH] = LOCKED},
    [UNLOCKED] = {[COIN] = UNLOCKED, [PUSH] = LOCKED}
};

int main(void)
{
    enum state state = LOCKED;
    int through = 0;

    for (const char *p = "PCPPCCPP"; *p != '\0'; p++) {
        enum event e = *p == 'C' ? COIN : PUSH;

        through += state == UNLOCKED && e == PUSH;
        state = next[state][e];
        putchar(state == LOCKED ? 'L' : 'U');
    }
    printf(" %d\n", through);
    return 0;
}
```

Somebody has paid twice, and got through only once. Change the machine so that two coins are enough for two people (but not more than two: a third coin changes nothing). You need one more state.

::: hint
`UNLOCKED_2`: two people may still pass.
:::

::: solution
```output for=ex1.c
LULLUULL 2
```

For the change, there is a third state. A coin leads from `LOCKED` to `UNLOCKED`, from there to `UNLOCKED_2`, and there it stays. A push leads one step back each time. The counting of people then has to ask `state != LOCKED`. If any number of coins should count, a counter is better than a hundred states. Not everything is a state.
:::
:::

::: exercise 2 The table of the traffic light
A traffic light for pedestrians has the states `RED`, `WAITING`, `GREEN` and `BLINKING`, and the events `BUTTON` and `TIME`. Fill in the table:

- In `RED`, the button leads to `WAITING`. The time does nothing.
- In `WAITING`, the time leads to `GREEN`. The button does nothing.
- In `GREEN`, the time leads to `BLINKING`. The button does nothing.
- In `BLINKING`, the time leads to `RED`. The button leads to `WAITING`: somebody wants to cross once more.

```c file=ex2-start.c std=gnu17 starter
#include <stdio.h>

enum state { RED, WAITING, GREEN, BLINKING, STATES };
enum event { BUTTON, TIME, EVENTS };

static const enum state next[STATES][EVENTS] = {
    [RED] = {[BUTTON] = RED, [TIME] = RED}      /* TODO */
};

int main(void)
{
    static const char letters[] = "rwgb";
    enum state state = RED;

    for (const char *p = "TBBTBTTBTTBT"; *p != '\0'; p++) {
        state = next[state][*p == 'B' ? BUTTON : TIME];
        putchar(letters[state]);
    }
    printf("\n");
    return 0;
}
```

::: hint
"Does nothing" means: the next state is the same one.
:::

::: solution
```c file=ex2.c std=gnu17
#include <stdio.h>

enum state { RED, WAITING, GREEN, BLINKING, STATES };
enum event { BUTTON, TIME, EVENTS };

static const enum state next[STATES][EVENTS] = {
    [RED] = {[BUTTON] = WAITING, [TIME] = RED},
    [WAITING] = {[BUTTON] = WAITING, [TIME] = GREEN},
    [GREEN] = {[BUTTON] = GREEN, [TIME] = BLINKING},
    [BLINKING] = {[BUTTON] = WAITING, [TIME] = RED}
};

int main(void)
{
    static const char letters[] = "rwgb";
    enum state state = RED;

    for (const char *p = "TBBTBTTBTTBT"; *p != '\0'; p++) {
        state = next[state][*p == 'B' ? BUTTON : TIME];
        putchar(letters[state]);
    }
    printf("\n");
    return 0;
}
```

```output for=ex2.c
rwwggbrwgbwg
```

A place that you forget in such a table does not cause an error message. It is 0, and this is `RED` here. So make sure that state 0 is a harmless one.
:::
:::

::: exercise 3 The coffee machine that never becomes ready
The machine heats for 3 seconds, then makes coffee for 2, and then waits for the next press of the button. But it hangs. `update` is called once per second. The program should print `heating brewing ready`, each word once when the state is entered. Repair `update`.

```c file=ex3-start.c std=gnu17 starter
#include <stdbool.h>
#include <stdio.h>

enum state { READY, HEATING, BREWING };

static enum state state = READY;
static int since;

static void enter(enum state next, int now)
{
    static const char *const names[] = {"ready", "heating", "brewing"};

    state = next;
    since = now;
    printf("%s ", names[next]);
}

static void update(int now, bool button)
{
    since = now;
    switch (state) {
    case READY:
        if (button) {
            enter(HEATING, now);
        }
        break;
    case HEATING:
        if (now - since >= 3) {
            enter(BREWING, now);
        }
        break;
    case BREWING:
        if (now - since >= 2) {
            state = READY;
        }
        break;
    }
}

int main(void)
{
    for (int now = 0; now < 20; now++) {
        update(now, now == 5);
    }
    printf("\n");
    return 0;
}
```

::: hint
Two mistakes. When may `since` change? And who may change `state`?
:::

::: solution
```c file=ex3.c std=gnu17
#include <stdbool.h>
#include <stdio.h>

enum state { READY, HEATING, BREWING };

static enum state state = READY;
static int since;

static void enter(enum state next, int now)
{
    static const char *const names[] = {"ready", "heating", "brewing"};

    state = next;
    since = now;
    printf("%s ", names[next]);
}

static void update(int now, bool button)
{
    switch (state) {
    case READY:
        if (button) {
            enter(HEATING, now);
        }
        break;
    case HEATING:
        if (now - since >= 3) {
            enter(BREWING, now);
        }
        break;
    case BREWING:
        if (now - since >= 2) {
            enter(READY, now);
        }
        break;
    }
}

int main(void)
{
    for (int now = 0; now < 20; now++) {
        update(now, now == 5);
    }
    printf("\n");
    return 0;
}
```

```output for=ex3.c
heating brewing ready
```

`since` means "since when am I in this state?". So it may change only when the state changes. If everybody uses `enter`, this cannot go wrong.
:::
:::

::: exercise 4 Remove the comments
Write `ex4.c`. It copies a C program from standard input to standard output, and removes the comments. Each `/* ... */` becomes one single space. Each `// ...` disappears up to the end of the line, but the new line itself stays. Inside a string (`"..."`) and a character constant (`'...'`), nothing is a comment. There, a backslash protects the next character, so `"a\"b"` is one string.

If the input ends in the middle of a `/*` comment, print `comment without an end` on stderr. The exit status is then 1, otherwise 0. (You need not deal with other mistakes in the program, such as a string without an end.)

Before you write any code, draw up the list of states. You will need about seven.

::: hint
`CODE`, `SLASH` (a `/` was read, but not printed yet), `LINE` (a `//` comment), `BLOCK` (a `/*` comment), `STAR` (a `*` inside a block comment), and for texts: `TEXT` and `ESCAPE`. Remember in a variable whether the text began with `"` or `'`.
:::

::: hint
In `SLASH`: if the next character is not `/` or `*`, print the held `/`, and then treat the character as in `CODE`. In `STAR`: a second `*` stays in `STAR`, think of `/***/`. And at the end of the input, there can still be a `/` that has not been printed.
:::

::: solution
```c file=ex4.c std=gnu17 input="int a = 4 / 2; // half\nchar *s = \"/* no */ \\\" // \"; /* gone **/ int b;\nchar c = '\"'; /* two\nlines */ int d;\n"
#include <stdio.h>

enum state { CODE, SLASH, LINE, BLOCK, STAR, TEXT, ESCAPE };

/* A character in the normal program. Prints it, unless it is a slash. */
static enum state in_code(int c, int *quote)
{
    if (c == '/') {
        return SLASH;                           /* perhaps a comment begins */
    }
    putchar(c);
    if (c == '"' || c == '\'') {
        *quote = c;
        return TEXT;
    }
    return CODE;
}

int main(void)
{
    enum state state = CODE;
    int quote = 0;
    int c = 0;

    while ((c = getchar()) != EOF) {
        switch (state) {
        case CODE:
            state = in_code(c, &quote);
            break;
        case SLASH:
            if (c == '/') {
                state = LINE;
            } else if (c == '*') {
                putchar(' ');
                state = BLOCK;
            } else {
                putchar('/');
                state = in_code(c, &quote);
            }
            break;
        case LINE:
            if (c == '\n') {
                putchar(c);
                state = CODE;
            }
            break;
        case BLOCK:
            state = c == '*' ? STAR : BLOCK;
            break;
        case STAR:
            state = c == '/' ? CODE : c == '*' ? STAR : BLOCK;
            break;
        case TEXT:
            putchar(c);
            state = c == '\\' ? ESCAPE : c == quote ? CODE : TEXT;
            break;
        case ESCAPE:
            putchar(c);
            state = TEXT;
            break;
        }
    }
    if (state == SLASH) {
        putchar('/');
    }
    if (state == BLOCK || state == STAR) {
        fprintf(stderr, "comment without an end\n");
        return 1;
    }
    return 0;
}
```

```output for=ex4.c stream=stdout
int a = 4 / 2;
char *s = "/* no */ \" // ";   int b;
char c = '"';   int d;
```

```output for=ex4.c stream=stdout input="a /***/ b //\nc\n" exit=0
a   b
c
```

```output for=ex4.c stream=stderr input="x /* y *" exit=1
comment without an end
```

Try to write this with nested `if` and `while` in place of the states. It is possible, but each repair of a special case breaks another one. Here, each special case has its own place. The compiler that you use every day begins its work with a very similar machine.
:::
:::

::: challenge 5 The examiner for state machines
Write `ex5.c`, which reads a machine from a file, checks it, and lets it run. `./ex5 FILE` reads one rule per line: `STATE EVENT NEXT`. The first state of the first rule is the start. Then it reads events from standard input, one per line.

First check the machine, and print one line for each finding, in this order. For each kind, take the states in the order in which they appear in the file (from left to right in each line):

- `unreachable: NAME`: no way leads from the start to this state.
- `no way out: NAME`: no rule leads from this state to a *different* one. (This can be right, as with `FAULT`, but one should know it.)

Then let the machine run with the events from standard input. For each one, print a line such as `closed + button -> opening`. If there is no rule: `closed ignores top`. At the end: `ends in opening`.

At most 100 rules and 50 states, names with at most 15 characters. If two rules have the same STATE and EVENT, or if a line of the file does not consist of exactly three words, or if there is too much: `rule N: wrong` on stderr and exit status 2. Wrong use, or a file that cannot be opened, or that has no rule: `Usage: ex5 FILE` on stderr and 2. From each line of standard input, take only the first word. Skip empty lines.

::: hint
For "reachable": mark the start. Then go through all rules: if STATE is marked, mark NEXT. Repeat this until nothing changes any more. (This is the search in a graph from [Graphs](14-12-graphs.md) in its simplest form.)
:::

::: solution
```text file=door.txt
closed button opening
opening top open
open button closing
closing bottom closed
closing obstacle opening
opening time fault
closing time fault
service key closed
```

```c file=ex5.c std=gnu17 args="door.txt" input="button\ntop\ntop\nbutton\ntime\nbutton\n"
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

enum { RULES = 100, STATES = 50, NAME = 16 };

struct rule {
    int from;
    int to;
    char event[NAME];
};

struct machine {
    struct rule rules[RULES];
    int count;
    char names[STATES][NAME];
    int states;
};

/* The number of the state. A new name is added. -1: no more room. */
static int state_of(struct machine *m, const char *name)
{
    for (int i = 0; i < m->states; i++) {
        if (strcmp(m->names[i], name) == 0) {
            return i;
        }
    }
    if (m->states == STATES) {
        return -1;
    }
    strcpy(m->names[m->states], name);
    m->states++;
    return m->states - 1;
}

static const struct rule *find(const struct machine *m, int state, const char *event)
{
    for (int i = 0; i < m->count; i++) {
        if (m->rules[i].from == state && strcmp(m->rules[i].event, event) == 0) {
            return &m->rules[i];
        }
    }
    return NULL;
}

static bool add_rule(struct machine *m, const char *line)
{
    char from[NAME] = "";
    char event[NAME] = "";
    char to[NAME] = "";
    char rest[2] = "";
    struct rule *r = &m->rules[m->count];

    if (m->count == RULES || sscanf(line, "%15s %15s %15s %1s", from, event, to, rest) != 3) {
        return false;
    }
    r->from = state_of(m, from);
    r->to = state_of(m, to);
    if (r->from == -1 || r->to == -1 || find(m, r->from, event) != NULL) {
        return false;
    }
    strcpy(r->event, event);
    m->count++;
    return true;
}

static void check(const struct machine *m)
{
    bool reachable[STATES] = {true};            /* state 0 is the start */
    bool way_out[STATES] = {false};
    bool changed = true;

    while (changed) {
        changed = false;
        for (int i = 0; i < m->count; i++) {
            const struct rule *r = &m->rules[i];

            if (reachable[r->from] && !reachable[r->to]) {
                reachable[r->to] = true;
                changed = true;
            }
            way_out[r->from] = way_out[r->from] || r->from != r->to;
        }
    }
    for (int i = 0; i < m->states; i++) {
        if (!reachable[i]) {
            printf("unreachable: %s\n", m->names[i]);
        }
    }
    for (int i = 0; i < m->states; i++) {
        if (!way_out[i]) {
            printf("no way out: %s\n", m->names[i]);
        }
    }
}

int main(int argc, char *argv[])
{
    static struct machine m;
    FILE *file = argc == 2 ? fopen(argv[1], "r") : NULL;
    char line[200];
    int state = 0;

    while (file != NULL && fgets(line, sizeof line, file) != NULL) {
        if (!add_rule(&m, line)) {
            fprintf(stderr, "rule %d: wrong\n", m.count + 1);
            fclose(file);
            return 2;
        }
    }
    if (file != NULL) {
        fclose(file);
    }
    if (m.count == 0) {
        fprintf(stderr, "Usage: ex5 FILE\n");
        return 2;
    }
    check(&m);
    while (fgets(line, sizeof line, stdin) != NULL) {
        char event[NAME] = "";
        const struct rule *r = NULL;

        if (sscanf(line, "%15s", event) != 1) {
            continue;
        }
        r = find(&m, state, event);
        if (r == NULL) {
            printf("%s ignores %s\n", m.names[state], event);
            continue;
        }
        printf("%s + %s -> %s\n", m.names[state], event, m.names[r->to]);
        state = r->to;
    }
    printf("ends in %s\n", m.names[state]);
    return 0;
}
```

```output for=ex5.c stream=stdout
unreachable: service
no way out: fault
closed + button -> opening
opening + top -> open
open ignores top
open + button -> closing
closing + time -> fault
fault ignores button
ends in fault
```

```output for=ex5.c args="missing.txt" input="" exit=2
Usage: ex5 FILE
```

`service` can never be reached. Either somebody has forgotten a rule, or the state is no longer needed. A program finds this at once, in a table with 60 rules, too. With the `bool` variables from the beginning of this chapter, no program could have found it.
:::
:::

## Quiz [Core]

```quiz
Q: A module has three variables of type `bool` that influence its behaviour. How many situations are possible?
- [ ] 3 :: Each one can be true or false independently of the others.
- [ ] 6 :: It is not adding, but multiplying.
- [x] 8, even if most of them make no sense :: Yes. 2 x 2 x 2.
why: An `enum` has only the situations that you want.

Q: What does the function `door_next` need so that it can be tested completely?
- [x] the state and the event as parameters, and nothing else :: Yes. Then you can try all combinations.
- [ ] a real door :: The motor is somewhere else.
- [ ] a `static` variable with the state :: Then you would first have to bring it into each state.
why: Separate deciding from doing.

Q: In a state, you want to wait 2 seconds before the motor starts. What do you write?
- [ ] `delay_ms(2000);` :: Then no event is seen for 2 seconds.
- [x] a state of its own with a time limit :: Yes. All events are still looked at there.
- [ ] a flag `waiting` beside the state :: This is a hidden state.
why: Waiting in the middle of a state means that a state is missing.

Q: An event comes in a state in which it makes no sense. What should happen?
- [ ] The program should crash :: A bouncing switch would be enough for this.
- [ ] It cannot happen :: It can, and one day it will.
- [x] What the table says: usually ignore it, sometimes report a fault :: Yes. But somebody has to decide it.
why: Fill in every place of the table.

Q: Why should there be only one function that changes the state?
- [ ] to save memory :: This is not what it is about.
- [x] There, one can store the time and report the change, and nobody can forget it :: Yes.
- [ ] because `enum` variables cannot be changed otherwise :: They can, that is the problem.
why: `enter(state)` is also the best place for a breakpoint.
```

::: summary
- A state machine is in exactly one state. An event leads to the next state, according to a table.
- Several `bool` variables are hidden states with many senseless combinations.
- `switch` without `default`, a table, or a list of rules: take what shows gaps best.
- The function "state and event give the next state" can be tested completely.
- Time is an event. For each state, ask how long it may last.
- Only one function changes the state. Whoever waits in a state is missing a state.

| Step | Do this |
|---|---|
| 1 | write down the states in words |
| 2 | write down the events, also time and failures |
| 3 | fill in *every* place of the table |
| 4 | show it to somebody who knows the device |
| 5 | only then write code |
:::

`door_next` knows nothing about a motor, and `door_motor` nothing about pins. This is why both could be tested on the PC. What does a whole program look like in which *every* part is separated from the hardware in this way? This is what [Driver layers](18-07-driver-layers.md) is about.
