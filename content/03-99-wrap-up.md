# Part 3 wrap-up

In this part, your programs learned to decide, to repeat and to talk to a user. That is enough for the project that will stay with you for the rest of the book: a thermostat. Today you build its first version. In later parts, it gets functions, a memory for its measurements, a file for its settings, and in the end it runs on a simulated chip.

::: goals
- Plan a program with a menu and write it step by step
- Simulate a device and its surroundings
- Test a program with inputs that nobody expects
- Find out which chapters deserve a second look
:::

## What you can do now [Core]

| Can you ... | If not, look here |
|---|---|
| choose between three cases with `if`, `else if` and `else`? | [Making decisions with if](03-01-making-decisions-with-if.md) |
| write "between 5 and 30" as a condition, and its opposite? | [Combining conditions](03-02-combining-conditions.md) |
| read a number and notice that the user typed a word? | [Reading input with scanf](03-03-reading-input-with-scanf.md) |
| say what happens in a `switch` without `break`? | [Choosing with switch](03-04-choosing-with-switch.md) |
| throw away the rest of a wrong line? | [Repeating with while](03-05-repeating-with-while.md) |
| say how often `for (int i = 3; i <= 9; i++)` runs? | [Counting with for](03-06-counting-with-for.md) |
| print a table with rows and columns? | [Nested loops, break and continue](03-07-nested-loops-break-continue.md) |
| say in one sentence what is always true in a loop? | [Loops you can trust](03-08-loops-you-can-trust.md) |

## Project: thermostat, version 1 [Core]

### The device

There is no real heating here, so the program simulates two things: the *thermostat* that decides, and the *room* that gets warmer or colder. The user gives commands:

| Command | Meaning |
|---|---|
| `s` | show the status |
| `t` | set the target temperature |
| `w` | wait: let some minutes pass |
| `q` | quit |

This is how it looks:

```
THERMOSTAT 1
s = status, t = target, w = wait, q = quit
> s
Room 18.0, target 20.0, heating off
> w
Minutes (1-600): 30
minute 1: heating on at 18.0
minute 14: heating off at 20.6
minute 26: heating on at 19.4
Room 20.4, target 20.0, heating on
> q
Goodbye.
```

### The rules

- At the start, the room has 18.0 degrees, the target is 20.0, and the heating is off.
- In each minute, the thermostat first looks at the room. More than half a degree *below* the target: heating on. More than half a degree *above* it: heating off. In between, the heating stays as it is. This is the hysteresis that you know from [the chapter on `if`](03-01-making-decisions-with-if.md).
- After that, the room changes: 0.2 degrees up if the heating is on, and 0.1 degrees down if it is off. It never gets colder than 5.0 degrees.
- A message appears only when the heating is *switched*, not in every minute. It contains the minute and the temperature at the moment of the decision, before the room changes: `minute 14: heating off at 20.6`. With each `w`, the minutes begin at 1 again.
- At the end of `w`, the program prints the status line, as with `s`. The command `t` prints nothing if all went well.
- The target must be from 5 to 30 degrees, and the waiting time from 1 to 600 minutes. Otherwise the program prints `Not possible.`, and nothing changes.
- An unknown command gives `Unknown command.`
- After each command, when it is completely finished, the rest of the line is thrown away.

```flow alt="In each minute: is it too cold? Heating on. Too warm? Heating off. Then the room gets warmer or colder, and the next minute begins."
A new minute begins -> More than 0.5 below the target? -yes-> Heating on -> The room gets warmer or colder -> A new minute begins
More than 0.5 below the target? -no-> More than 0.5 above the target? -yes-> Heating off -> The room gets warmer or colder
More than 0.5 above the target? -no-> Change nothing -> The room gets warmer or colder
```

::: tip Count in tenths
0.1 cannot be stored exactly in a `double`, as you know from [Part 2](02-05-numbers-with-a-decimal-point.md), and after 600 minutes the errors would add up. So store all temperatures as whole numbers of *tenths* of a degree: 18.0 degrees are 180. Then every calculation is exact. The software inside real devices does the same.

To print 206 as `20.6`, print two numbers with a point between them: `printf("%d.%d", room / 10, room % 10);`. And half a degree is 5 tenths.
:::

::: mental-model The conductor and the orchestra
The outer loop is like the conductor of an orchestra. The conductor waits for a sign from the user, and the `switch` shows which group of musicians has to play. They play their part to the end, and then everybody looks at the conductor again.

**Where this breaks down:** an orchestra can play several parts at once. Your program does one thing at a time. While it calculates the 600 minutes, it cannot take another command. (Here, that is over in no time, because the minutes are only simulated. In a real device, it would matter.) In Part 19, you will see how a device does several things "at once".
:::

### Step by step

Do not write everything at once. After each step, compile, run and look.

1. **The skeleton.** Print the title and the list of commands. Write the loop that prints `> `, reads one character with `scanf(" %c", ...)` and ends with `q`. Unknown commands print their message.
2. **Throw away the rest of the line** at the end of the loop body. Test it with the input `hello`: the message should appear once, not five times.
3. **The status.** Add the variables, and the command `s`.
4. **The target.** Read a `double`, check it, and turn it into tenths, with rounding.
5. **Waiting.** First only change the room in a loop, and print the status after it. Then add the decision, and at the end the messages.

::: project 1 The thermostat
Write the program so that it behaves exactly as described above. Save it as `my-work/03-99/ex1.c`, and check it with
`python3 ../../tools/try.py 03-99 1`. The questions are `Target (5-30): ` and `Minutes (1-600): `. If `scanf` cannot read a *command*, there is no more input, for example after Ctrl+D. (A single character can always be read, as long as there is one.) Then the program prints `Goodbye.` and ends, as with `q`. If it cannot read a *number* for the target or the minutes, the user has typed something else, and the program prints `Not possible.` and goes on.

::: hint
Four variables live through the whole program: the room, the target, whether the heating is on, and whether the loop goes on. They must be declared before the loop.
:::

::: hint
`break` in a `switch` ends only the `switch`. To leave the loop with `q`, set a `bool` variable such as `running` to `false`.
:::

::: hint
When should the message "heating on" appear? Only if it is too cold *and* the heating is still off: `if (room < target - 5 && !heating)`. In this block, print the message and set `heating` to `true`. Switching off works in the same way.
:::

::: hint
Read the target into a `double`, for example `wish`. Ask "did it work, and is it in the range?" with `&&`, and put the error message into the `else`. Then turn it into tenths, with rounding: `(int)(wish * 10 + 0.5)`. And to print the word "on" or "off": `heating ? "on" : "off"` for a `%s`.
:::

::: solution
```c file=ex1.c input="s\nw\n30\nq\n"
#include <stdbool.h>
#include <stdio.h>

/* Thermostat, version 1. All temperatures are in tenths of a degree. */
int main(void)
{
    int room = 180;
    int target = 200;
    bool heating = false;
    bool running = true;

    printf("THERMOSTAT 1\n");
    printf("s = status, t = target, w = wait, q = quit\n");

    while (running) {
        char command = '?';

        printf("> ");
        if (scanf(" %c", &command) != 1) {
            break;
        }

        switch (command) {
        case 's':
            printf("Room %d.%d, target %d.%d, heating %s\n", room / 10, room % 10,
                   target / 10, target % 10, heating ? "on" : "off");
            break;

        case 't': {
            double wish = 0.0;

            printf("Target (5-30): ");
            if (scanf("%lf", &wish) == 1 && wish >= 5.0 && wish <= 30.0) {
                target = (int)(wish * 10 + 0.5);
            } else {
                printf("Not possible.\n");
            }
            break;
        }

        case 'w': {
            int minutes = 0;

            printf("Minutes (1-600): ");
            if (scanf("%d", &minutes) != 1 || minutes < 1 || minutes > 600) {
                printf("Not possible.\n");
                break;
            }
            for (int minute = 1; minute <= minutes; minute++) {
                if (room < target - 5 && !heating) {
                    heating = true;
                    printf("minute %d: heating on at %d.%d\n", minute, room / 10, room % 10);
                } else if (room > target + 5 && heating) {
                    heating = false;
                    printf("minute %d: heating off at %d.%d\n", minute, room / 10, room % 10);
                }

                room += heating ? 2 : -1;
                if (room < 50) {
                    room = 50;
                }
            }
            printf("Room %d.%d, target %d.%d, heating %s\n", room / 10, room % 10,
                   target / 10, target % 10, heating ? "on" : "off");
            break;
        }

        case 'q':
            running = false;
            break;

        default:
            printf("Unknown command.\n");
            break;
        }

        /* Throw away the rest of the line. */
        int c = getchar();
        while (c != '\n' && c != EOF) {
            c = getchar();
        }
    }

    printf("Goodbye.\n");
    return 0;
}
```

```output for=ex1.c
THERMOSTAT 1
s = status, t = target, w = wait, q = quit
> s
Room 18.0, target 20.0, heating off
> w
Minutes (1-600): 30
minute 1: heating on at 18.0
minute 14: heating off at 20.6
minute 26: heating on at 19.4
Room 20.4, target 20.0, heating on
> q
Goodbye.
```

```output for=ex1.c input="t\n25.5\ns\nt\nwarm\nt\n99\nhello\nq\n"
THERMOSTAT 1
s = status, t = target, w = wait, q = quit
> t
Target (5-30): 25.5
> s
Room 18.0, target 25.5, heating off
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
THERMOSTAT 1
s = status, t = target, w = wait, q = quit
> t
Target (5-30): 5
> w
Minutes (1-600): 200
Room 5.0, target 5.0, heating off
> w
Minutes (1-600): 0
Not possible.
> q
Goodbye.
```
:::
:::

### Test it like an enemy

Try these, and decide for each whether your program behaves sensibly:

| Input | What should happen |
|---|---|
| `x`, `hello`, `S` | one message each |
| `t`, then `warm` | `Not possible.`, and the old target stays |
| `t`, then `20.55`, then `s` | the target was rounded to 20.6 |
| `t`, then `5`; and once more `t`, then `30` | both are allowed |
| `w`, then `0`; the same with `601` and `-3` | `Not possible.` |
| `w 30` on one line | works, too: the `30` waits in the queue until the program asks for it |
| Ctrl+D | the program ends |

### Save this version

Every later version of the thermostat builds on the one before. If yours does not work, do not worry: you can always copy the solution from this page and go on with that. The next project will begin with it. So you can join at any time.

### Make it yours

- A command `h` that prints the list of commands again.
- Colder nights: during the command `w`, let the room cool down by 0.2 degrees in place of 0.1. Does the heating switch more often now, or less often?
- Count how many minutes the heating was on in total, and show it in the status. In a real house, the costs depend on it.

You will notice something unpleasant while you do this. The line that prints the status stands in the program *twice*. If you change one of them, you must not forget the other. In Part 4, functions solve exactly this problem.

::: in-firmware Too many times on and off
Why do real thermostats need the half degree above and below? Think of a refrigerator. A pump makes the cold in it. It is switched on when it gets too warm, and off when it is cold enough.

Suppose that there were only one limit, for example 5 degrees. At 5.1, the pump goes on. A few seconds later, it is 4.9 degrees, and it goes off. Then it is 5.1 again, and so on, hundreds of times in an hour. But starting is the hardest moment for such a pump. If it has to start again directly after it was stopped, it can break. With two limits, for example 4 and 6 degrees, it runs
for some minutes and rests for some minutes. Many refrigerators have a second protection as well: once the pump is off, it stays off for at least three minutes.

So a program can calculate everything correctly, and still destroy the device. That is why you have to know the device for which you write.
:::

## One more repair [Core]

::: exercise 2 The broken guessing game
This program gives the user five tries to find the number 7. It should print `Yes!` for a right guess and stop, and after five wrong ones `The number was 7.` It has five mistakes from all over Part 3. GCC finds only some of them. Save it as `my-work/03-99/ex2.c`, and check it with `python3 ../../tools/try.py 03-99 2`.

```
Try 1: 3
Try 2: 7
Yes!
```

```c file=ex2-starter.c starter input="3\n7\n"
#include <stdbool.h>
#include <stdio.h>

int main(void)
{
    bool found = false;

    for (int try = 1; try < 5 || !found; try++) {
        int guess = 0;

        printf("Try %d: ", try);
        if (scanf("%d", guess) != 1) {
            return 1;
        }
        if (guess = 7) {
            found = true;
        }
    }

    if (found); {
        printf("Yes!\n");
    } else {
        printf("The number was 7.\n");
    }
    return 0;
}
```

::: hint
Fix what GCC reports, one message after the other. That removes three of the mistakes.
:::

::: hint
Look at the head of the loop. How often does it run at most? And should it go on if one of the two conditions is true, or only if both are?
:::

::: solution
```c file=ex2.c input="3\n7\n"
#include <stdbool.h>
#include <stdio.h>

int main(void)
{
    bool found = false;

    for (int try = 1; try <= 5 && !found; try++) {
        int guess = 0;

        printf("Try %d: ", try);
        if (scanf("%d", &guess) != 1) {
            return 1;
        }
        if (guess == 7) {
            found = true;
        }
    }

    if (found) {
        printf("Yes!\n");
    } else {
        printf("The number was 7.\n");
    }
    return 0;
}
```

```output for=ex2.c
Try 1: 3
Try 2: 7
Yes!
```

```output for=ex2.c input="1\n2\n3\n4\n5\n"
Try 1: 1
Try 2: 2
Try 3: 3
Try 4: 4
Try 5: 5
The number was 7.
```

The five mistakes: the missing `&`, `=` for `==`, the `;` after `if (found)`, `<` for `<=`, and `||` for `&&`.
:::
:::

::: mistake Repairing two things at once
In the last exercise, did you change several lines before you compiled again? Then you probably had a moment in which you did not know which change had which effect.

**How to avoid it:** one mistake, one change, one test. It feels slower, but it is faster.
:::

## Mixed quiz [Core]

These questions come from Parts 1 to 3.

```quiz
Q: `int x = 5; if (x > 3) { printf("A"); } if (x > 4) { printf("B"); } else { printf("C"); }` What is printed?
- [x] `AB` :: Yes. These are two separate questions, and both are true.
- [ ] `A` :: That would be the case with `else if` in place of the second `if`.
- [ ] `AC` :: The `else` belongs to the second `if`, and its condition is true.
why: An `else` belongs to the nearest `if` before it.

Q: `scanf("%d", &n)` gives back 0. What should your program do before it asks again?
- [ ] Set `n` to 0 :: `n` is not the problem. The wrong characters are still waiting.
- [ ] Nothing. The next `scanf` waits for new input :: It finds the old characters first and fails again.
- [x] Throw away the rest of the line :: Yes, with `getchar` in a loop, up to the new line or `EOF`.
why: What nobody has read stays in the queue.

Q: Which loop runs exactly `n` times, for every `n` that is not negative?
- [ ] `for (int i = 0; i <= n; i++)` :: That is n + 1 times.
- [x] `for (int i = 0; i < n; i++)` :: Yes, also for 0.
- [ ] `do { i++; } while (i < n);` with `i` starting at 0 :: For `n` equal to 0, it runs once.
why: Test zero first.

Q: What does `7 / 2 * 2.0` give?
- [ ] 7.0 :: The division is done first, and there two `int`s are divided.
- [ ] 6 :: The value is right, but the last step has a `double` in it, so the result is a `double`.
- [x] 6.0 :: Yes. 7 / 2 is 3, and 3 * 2.0 is 6.0.
why: C looks at one operator at a time.

Q: In a `switch` inside a `while` loop, a case contains `break;`. What happens?
- [x] The `switch` ends, and the loop goes on :: Yes. To end the loop, you need a variable, or a `return`.
- [ ] The loop ends :: `break` ends the nearest `switch` or loop, and here that is the `switch`.
- [ ] Both end :: `break` ends only one of them.
why: The nearest one counts.

Q: What is the opposite of `a == 0 || b > 5`?
- [ ] `a != 0 || b <= 5` :: The `||` has to become `&&`, too.
- [x] `a != 0 && b <= 5` :: Yes. Both parts are replaced by their opposites, and "or" becomes "and".
- [ ] `a != 0 && b < 5` :: The opposite of `>` is `<=`. The 5 itself must not get lost.
why: Each part becomes its opposite, and `||` and `&&` change places.

Q: A program works with all your tests, but there is a warning about a variable that "is used uninitialized". What do you do?
- [ ] Ignore it, because the tests are right :: The right results may be luck. This is undefined behaviour.
- [ ] Turn off the warning :: Then the mistake is still there, and nobody tells you.
- [x] Give the variable a value before it is read :: Yes. Then the program is right, and not only lucky.
why: Tests cannot prove that a program has no undefined behaviour.

Q: `for (int i = 10; i > 0; i -= 3)`: which values does `i` have in the body?
- [ ] 10, 7, 4, 1, -2 :: For -2, the condition is false, so the body does not run.
- [x] 10, 7, 4, 1 :: Yes, four iterations.
- [ ] 7, 4, 1 :: The step is done after the body, so the first value is 10.
why: Write down the first values, and stop at the first one for which the condition is false.

Q: You see `c = getchar();` with `c` declared as `char`. What is the problem?
- [ ] `getchar` needs a `&` :: It hands back the character. It does not change a variable of yours.
- [x] A `char` cannot reliably hold `EOF` as well :: Yes. Use an `int`.
- [ ] There is none :: It works most of the time, and that makes it so dangerous.
why: `getchar` can give any character *or* the special value `EOF`.

Q: What is `'3' + 1`?
- [ ] `4`, the number four :: `'3'` has the value 51, not 3.
- [x] 52, which is the character `'4'` :: Yes. The digits stand next to each other in ASCII.
- [ ] An error :: Characters are numbers, so you can calculate with them.
why: To get the number 4, you need `'3' - '0' + 1`.
```

## Summary [Core]

::: summary
- A program with a menu is a loop that reads a command, and a `switch` that carries it out.
- Variables that must survive are declared before the loop.
- Read, check whether it worked, check the range, and only then use the value.
- Build in steps, and test with wrong inputs, too.
- Whole tenths are exact. A `double` is not.

| Building block | Where it is in the thermostat |
|---|---|
| repeat until the user has had enough | `while (running)` |
| choose an action | `switch (command)` |
| two limits (hysteresis) | `room < target - 5`, `room > target + 5` |
| throw away the rest of the line | the loop with `getchar` |
| a number with one digit after the point | `room / 10`, `room % 10` |
:::

`main` is now more than 80 lines long, and some lines stand in it twice. It is time to divide the work. In Part 4, you write functions of your own.
