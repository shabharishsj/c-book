# A debugging method

Some time in the middle of the 1990s, Trey Harris was in charge of the e-mail at a large university in North Carolina. One day, the head of the statistics department called him. "We cannot send any e-mail farther than 500 miles."

(500 miles are about 800 kilometres.) E-mail does not work like that. The network does not care how far away somebody is. Harris thought that this was nonsense. But the statisticians had examined it properly. For days, they had noted which e-mails arrived and which did not, and one of them had drawn a map. Around the university, there was a circle. Beyond it, nothing arrived at all.

So he tried it himself. Richmond, Atlanta, Princeton, 400 miles: it worked. New York, 420 miles: it worked. Providence, 580 miles: it failed. Boston: it failed. He wrote to a friend who lived nearby, but whose e-mail was kept in Seattle, on the other side of the country. It failed. So it was not the person who mattered, but the place of the computer.

What was the cause? The e-mail of the department was sent by one computer, its server. Shortly before, somebody had updated this server. Without anybody noticing, the update had put an *older* version of the e-mail program on it. This version did not understand some lines in the settings file, and took 0 for these values. One of them was the time that the program waits for the other computer to answer. When this time is over, it gives up. On this machine, 0 meant in practice: about 3 milliseconds. How far does a signal come in 3 milliseconds, at the speed of light? A little over 500 miles. Whoever was farther away answered too late.

(Harris wrote the story down years later, and says himself that he simplified some details. The answer must also come back, for example, and the signal is slower in a cable. But the core of it is true.)

Notice what he did *not* do. He did not say "impossible", and he did not change anything at random. He made the failure happen himself. He looked for the border between "works" and "does not work". He took each result seriously, also the ones that made no sense. This is a method, and one can learn it.

::: goals
- Turn "it does not work" into a sentence that can be checked
- Make a large input small, until only the mistake is left
- Find the place of a mistake by halving: in the input, in the code and in the history
- Test one guess at a time, and write down what you have learned
:::

## Say exactly what is wrong [Core]

We need a patient. This program adds up what a small shop has sold. Each line of its input contains the name of an article, a semicolon, and the price in cents:

```c file=total.c input="bread;250\nmilk;120\n"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(void)
{
    char line[32] = "";
    long total = 0;

    while (fgets(line, sizeof line, stdin) != NULL) {
        const char *semicolon = strchr(line, ';');

        if (semicolon != NULL) {
            total += strtol(semicolon + 1, NULL, 10);
        }
    }
    printf("%ld\n", total);
    return 0;
}
```

```output for=total.c
bread;250
milk;120
370
```

It has worked for months. Today, the owner of the shop calls: "The total is wrong." You have the file of this day, with 400 lines.

(If you want to follow along, this small script makes the file `sales.txt`. Start it with `sh make-sales.sh`. Do not look too closely, or it will tell you the solution.)

```sh file=make-sales.sh
awk 'BEGIN {
    n = split("bread;250|milk;120|butter;239|tea;399|honey;520|" \
              "apples;180|cheese;310|olive oil, large bottle;899|" \
              "coffee;649|rye bread from the bakery;420", article, "|")
    for (i = 1; i <= 400; i++)
        print (i == 287 ? "cheese with herbs and garlic;365" : article[i % n + 1])
}' > sales.txt
```

"The total is wrong": this sentence is of no use yet. A good description of a failure has three parts:

1. **What did you do?** So exactly that somebody else can do it, too.
2. **What did you expect?** And how do you know that this is right?
3. **What did you get?**

The second part is the one that is most often missing. Whether 158577 is wrong, one cannot see. We need a second way to the result, independent of our program. Here, the small language `awk` can do it. (`-F';'` cuts each line at the semicolon. The part in the first curly brackets is carried out for each line, and adds its second piece, `$2`. At the end, the sum is printed.)

```console setup="sh make-sales.sh; gcc -std=c17 total.c -o total"
$ wc -l sales.txt
400 sales.txt
$ ./total < sales.txt
158577
$ awk -F';' '{ sum += $2 } END { print sum }' sales.txt
158906
```

Now the sentence is: "For this `sales.txt`, `./total` prints 158577. It should print 158906, because `awk` and a pocket calculator say so." That is a failure that one can work with. It is always the same, and one can see within a second whether it is still there.

Write such a check down as a small script. From now on, you will need it again and again:

```sh file=check.sh
#!/bin/sh
# check.sh FILE: does ./total agree with awk?
right=$(awk -F';' '{ sum += $2 } END { print sum + 0 }' "$1")
ours=$(./total < "$1")
if [ "$right" = "$ours" ]; then
    echo "good"
else
    echo "BAD: $ours, should be $right"
    exit 1
fi
```

This is a program for the shell. `$1` is its first argument, the name of the file. `right` and `ours` are variables, and each one gets the output of the command in `$( )`. Then `if [ A = B ]` compares both texts, and `fi` ends the `if`. (The `+ 0` makes `awk` print 0 for an empty file, and not nothing.) `exit 1` is important: a program can recognise the result as well, and not only you.

Before the first use, tell the system that this file may be started, with `chmod +x check.sh`. And build the program: `gcc -std=c17 total.c -o total`.

::: mental-model The doctor
A patient says: "I do not feel well." A bad doctor prescribes something at once. If it does not help, they prescribe something else, and in the end, nobody knows what the first complaint was.

A good doctor asks: since when? Where exactly? When is it worse, when better? Then they have an idea, and look for a test that can *disprove* it. Only when they know the cause, they treat it. And at the end, they check whether the fever is really gone.

**Where this breaks down:** a doctor cannot try the same thing a hundred times on a patient. You can. A program does not get tired, and each time, it begins in exactly the same state. Make use of it.
:::

## Make it small [Core]

The input has 400 lines. The mistake shows itself with all of them. But probably, 399 of them have nothing to do with it. Which one has?

Reading 400 lines is slow, and one overlooks something. Halving is faster. Give the program only the first half. Is the result wrong? Then the cause is in there. Is it right? Then it is in the other half. In both cases, 200 lines are done with, after a single test.

`sed -n '1,200p'` prints the lines 1 to 200. (Strictly speaking, one test for each halving would be enough: if the first half is good, the mistake must be in the second. Here, only the bad half is shown from the second step on.)

```console setup="sh make-sales.sh; gcc -std=c17 total.c -o total; chmod +x check.sh"
$ sed -n '1,200p' sales.txt > part.txt; ./check.sh part.txt
good
$ sed -n '201,400p' sales.txt > part.txt; ./check.sh part.txt
BAD: 78857, should be 79186
$ sed -n '201,300p' sales.txt > part.txt; ./check.sh part.txt
BAD: 38997, should be 39326
$ sed -n '251,300p' sales.txt > part.txt; ./check.sh part.txt
BAD: 19067, should be 19396
$ sed -n '276,300p' sales.txt > part.txt; ./check.sh part.txt
BAD: 9637, should be 9966
$ sed -n '276,288p' sales.txt > part.txt; ./check.sh part.txt
BAD: 4981, should be 5310
$ sed -n '283,288p' sales.txt > part.txt; ./check.sh part.txt
BAD: 2094, should be 2423
$ sed -n '286,288p' sales.txt > part.txt; ./check.sh part.txt
BAD: 995, should be 1324
$ sed -n '287,287p' sales.txt > part.txt; ./check.sh part.txt
BAD: 36, should be 365
$ cat part.txt
cheese with herbs and garlic;365
```

Nine tests, and one line of 400 is left. With 400,000 lines, so a thousand times as many, it would be only about ten tests more, because ten halvings make a thousandth out of something. This is the binary search that you know from [Loops you can trust](03-08-loops-you-can-trust.md), and it works for nearly everything.

And now this one line. It is still too long. What in it causes the failure: the word `cheese`? The spaces? The price? Take something away, and look:

```console setup="sh make-sales.sh; gcc -std=c17 total.c -o total; chmod +x check.sh"
$ echo 'cheese;365' > part.txt; ./check.sh part.txt
good
$ echo 'cheese with herbs;365' > part.txt; ./check.sh part.txt
good
$ echo 'cheese-with-herbs-and-garlic;365' > part.txt; ./check.sh part.txt
BAD: 36, should be 365
$ echo 'xxxxxxxxxxxxxxxxxxxxxxxxxxxx;365' > part.txt; ./check.sh part.txt
BAD: 36, should be 365
$ echo 'xxxxxxxxxxxxxxxxxxxxxxxxxxx;365' > part.txt; ./check.sh part.txt
good
$ echo 'xxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx;365' > part.txt; ./check.sh part.txt
good
```

Look at what each test has taught you:

1. `cheese` alone is not the cause.
2. Shorter names are fine.
3. It is not the spaces. With hyphens, it fails, too.
4. It is not the *words* at all. 28 times `x` fails as well. So only the length matters.
5. With 27 characters, it works. There is the border.
6. And now the strangest one: with *40* characters, it works again! So it is not "too long" either. It is something about certain lengths.

Such a surprising result is worth more than ten expected ones. It rules out nearly every wrong explanation.

::: tip The minimal example
A failure that fits on one screen is half repaired. Make both small: the input *and* the program. If you ask other people for help, give them this small example, complete, so that they can copy and run it. More than once, you will find the mistake yourself while you are making it small.
:::

```quiz
Q: A program crashes with a file of 1000 lines. You test the first 500: no crash. You test the last 500: no crash either. What does that mean?
- [ ] The program has repaired itself :: Try the whole file again. It will crash as before.
- [x] Something from *both* halves is needed for the crash, or simply the number of lines :: Yes. Then take away smaller pieces: only the first 250, only the last 250, and so on.
- [ ] The method does not work, so read all 1000 lines :: It works. You only have to halve in another way.
why: The result "both halves are good" is also a clue: perhaps an array has room for 512 lines.
```

## Guess, and then try to be wrong [Core]

Now you know enough for a guess. In the program, there is only one place that has to do with lengths: `char line[32]`, and `fgets`. `fgets` needs one of the 32 places for the end mark, so it reads at most 31 characters at a time. A name with 28 characters, a semicolon and three digits are 32 characters. That is one too many.

A guess is good if it *predicts* something that you can check. This is the difference between a guess and a feeling:

| | |
|---|---|
| Feeling | "Something is wrong with the strings." |
| Guess | "`fgets` reads at most 31 characters. A longer line comes in two pieces. If the cut lies *inside the price*, the rest of the digits is lost." |
| Prediction | With 28 characters in the name, the price 365 becomes 36. With 27, all digits fit. With 40, the cut lies inside the name, the second piece contains the whole `;365`, and the result is right. |

The guess explains *all* observations, also the strange one with 40 characters. If it only explained some of them, it would be wrong or incomplete.

Now test it. Do not look for something that confirms it. Ask: what would have to happen if I am right, and what would surprise me? With 29 characters, only the 3 should be left:

```console setup="sh make-sales.sh; gcc -std=c17 total.c -o total; chmod +x check.sh"
$ echo 'xxxxxxxxxxxxxxxxxxxxxxxxxxxxx;365' > part.txt; ./check.sh part.txt
BAD: 3, should be 365
$ echo 'xxxxxxxxxxxxxxxxxxxxxxxxxxxxxx;365' > part.txt; ./check.sh part.txt
BAD: 0, should be 365
```

3, as predicted. And with 30 characters, 0, because the cut is directly behind the semicolon. Only now do you know the cause. And only now do you change the program:

```c file=total-fixed.c input="cheese with herbs and garlic;365\n" flags="-Wshadow -Wconversion"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(void)
{
    char line[500] = "";
    long total = 0;
    long number = 0;

    while (fgets(line, sizeof line, stdin) != NULL) {
        const char *semicolon = strchr(line, ';');

        number++;
        if (strchr(line, '\n') == NULL && !feof(stdin)) {
            fprintf(stderr, "line %ld is too long\n", number);
            return EXIT_FAILURE;
        }
        if (semicolon != NULL) {
            total += strtol(semicolon + 1, NULL, 10);
        }
    }
    printf("%ld\n", total);
    return EXIT_SUCCESS;
}
```

```output for=total-fixed.c
cheese with herbs and garlic;365
365
```

Notice that the repair is more than a larger number. 500 only moves the border. The real mistake was that the program did not *notice* an incomplete line. Now it does.

At the end, three steps are left that one likes to forget:

1. Run the check with the **original** file, the one with 400 lines. Not only with your small example.
2. Look for **brothers** of the mistake, so for other places with the same mistake. Where else in the program is `fgets` used without this check?
3. Keep the small example as a **test**, so that the mistake cannot come back unnoticed.

```console setup="sh make-sales.sh; gcc -std=c17 total-fixed.c -o total; chmod +x check.sh"
$ ./check.sh sales.txt
good
```

The whole method in one picture:

```flow alt="Describe the failure exactly. Write a check for it. Make input and program small. Guess a cause that explains everything. Predict something, and test it. Was the prediction right? No: you have learned something, make a new guess. Yes: repair the cause. Check the original failure, look for brothers, keep the test."
Describe it: done, expected, got -> Write a check that anybody can run -> Make it small, by halving -> Guess a cause that explains *everything* -> Predict something new, and test it -> Was the prediction right? -yes-> Repair the cause, and check the original failure [good]
Was the prediction right? -no-> Note what you have learned -> Guess a cause that explains *everything*
```

### Keep a list

If the search takes longer than a quarter of an hour, write it down. A table with three columns is enough:

| Test | Result | What it says |
|---|---|---|
| lines 1 to 200 | good | not in there |
| 28 times `x` | 36 | only the length counts |
| 40 times `x` | good | not simply "too long" |

After an hour, one no longer remembers whether one has tried something *before* or *after* a change. The list knows. And the next day, you go on where you stopped.

## Halve the code [Core]

The same idea works for the *program*. Somewhere on the way from the input to the output, a good value becomes a bad one. Look in the *middle*: is it still good there? Then the mistake is behind it. If not, in front of it.

This program should print the average of the positive numbers. For `4 -2 8`, it should be 6. It prints 4:

```c file=average.c broken input="4 -2 8\n"
#include <stdio.h>

int main(void)
{
    double list[100] = {0};
    int count = 0;
    double total = 0.0;
    int used = 0;

    while (count < 100 && scanf("%lf", &list[count]) == 1) {
        count++;
    }
    /* A: is the list right? */
    for (int i = 0; i < count; i++) {
        if (list[i] > 0) {
            total += list[i];
        }
        used++;
    }
    /* B: are total and used right? */
    printf("%.1f\n", used > 0 ? total / used : 0.0);
    return 0;
}
```

```output for=average.c
4 -2 8
4.0
```

At the place of the comment B, put in a line for a moment: `fprintf(stderr, "total %.1f, used %d\n", total, used);`. (Or stop there with GDB.) It prints `total 12.0, used 3`. 12 is right, but 3 is wrong. So the mistake is *before* B. Now the same at A, with a loop that prints the list: 4, -2, 8. This is right. So the mistake is between A and B, and there are only a few lines left. (`used++` stands outside of the `if`.)

Each look halves the part of the program in which the mistake can be. After three looks, only an eighth of it is left. You did not have to *understand* the whole program for that. This is the great advantage of halving: it works in a program of 100,000 lines that you have never seen before.

::: mistake Changing several things at once
Somebody is stuck, and becomes impatient. They make the array larger, initialise three variables, and swap two lines. Now it works.

**What you see:** the failure is gone, and nobody knows why.

**Why this is a problem:** perhaps one of the changes was the repair. Perhaps they have only moved the mistake to another place, where it will show itself in a month. And two of the three changes are superfluous, and will confuse the next reader.

**Fixed:** `git restore .`, and then one change at a time, with a test after each one.

**How to avoid it:** before each change, say what you expect from it. If it does not happen, take the change *back*, before you try the next one.
:::

## Halve the history [Core]

"It worked last week." That is one of the most valuable sentences there is. For then, there is a last good state and a first bad one, and between them lies *one* change. If your project is in Git, and each commit has one idea, you can find it without understanding anything.

For practice, this script makes a project with 20 commits in the folder `shop`. The program there prints a price, and it should print 1250. Somewhere on the way, a mistake came in:

```sh file=make-shop.sh
mkdir shop && cd shop && git init -q
cat > test.sh << 'END'
#!/bin/sh
gcc price.c -o price || exit 125
[ "$(./price)" = 1250 ]
END
chmod +x test.sh
for i in $(seq 20); do
    value=1250
    message="Improve something, part $i"
    if [ "$i" -ge 13 ]; then value='1250 / 100 * 100'; fi
    if [ "$i" -eq 13 ]; then message="Round the price to whole euros"; fi
    cat > price.c << END
#include <stdio.h>

int main(void)
{
    printf("%d\n", $value);
    return 0;       /* version $i */
}
END
    git add . && git commit -q -m "$message"
done
```

Start it with `sh make-shop.sh`, and then `cd shop`. (`cat > FILE << 'END'` writes all lines up to `END` into a file. `seq 20` prints the numbers from 1 to 20. You need not understand the rest.)

`test.sh` builds the program, and compares its output. If it is right, the exit status is 0, and otherwise 1. (125 has a special meaning for Git: "this commit cannot be tested, take another one.")

```console varying-output setup="export GIT_CONFIG_GLOBAL=$PWD/../gc; git config --global user.name Ada; git config --global user.email ada@example.org; git config --global init.defaultBranch main; git config --global core.pager cat; sh make-shop.sh; cd shop" match="Round the price[\s\S]*is the first bad commit"
$ git log --oneline | wc -l
20
$ ./test.sh; echo "exit status $?"
exit status 1
$ git bisect start HEAD HEAD~19
Bisecting: 9 revisions left to test after this (roughly 3 steps)
[cb2dd787fa690f5e832ad8501f622f370283d59e] Improve something, part 10
$ git bisect run ./test.sh > log.txt
$ grep -E '^\[|is the first' log.txt
[22ca6ee7cae95b4339d3077c13176d881d547241] Improve something, part 15
[230d46c639623478da9700438211c08bc69cb33f] Improve something, part 12
[7156511b8f346138a0629b8bef425b1010fa0eec] Improve something, part 14
[e6b8b9ae80784431de9ce1083ed0675b84b77ffa] Round the price to whole euros
e6b8b9ae80784431de9ce1083ed0675b84b77ffa is the first bad commit
$ git bisect reset
Previous HEAD position was e6b8b9a Round the price to whole euros
Switched to branch 'main'
```

- **`git bisect start BAD GOOD`** names a bad state, here the present one, and a good one, here 19 commits earlier.
- **`git bisect run ./test.sh`** does the rest. It takes the commit in the middle, starts the test, and goes on with the half in which the mistake must be, until there is only one left.
- **`git bisect reset`** brings you back to where you were.

Commit number 13 it was: "Round the price to whole euros". With `git show` and the hash, you see the lines, the day and the reason. (In C, `1250 / 100` is 12, and the 50 cents are gone.) Look at the way there: `git bisect start` has already chosen the first one, number 10, right in the middle. It was good, so the mistake came later. Then 15 (bad), 12 (good), 14 (bad), and at last 13. Five tests for 20 commits. (The "3 steps" of Git are only an estimate.) Your hashes will be different. (`grep` picks out the important lines from the output of Git. The numbers in square brackets are the hashes of the commits.)

If no script can decide whether the result is right, do it by hand. After `git bisect start`, Git puts you on the middle commit. You build and try it, and type `git bisect good` or `git bisect bad`, each time, until Git names the culprit.

For this, each commit must build. That is one more reason for small, complete commits.

```quiz
Q: Between the last good version and today lie 1000 commits. How many tests does `git bisect` need, roughly?
- [ ] 500 :: This would be the average if one tried them one after the other.
- [x] 10 :: Yes. Each test halves the number: 1000, 500, 250, ... After 10 steps, one is left.
- [ ] 100 :: Halving is much faster than that.
why: 2 to the power of 10 is 1024.
```

## Failures that come and go [Core]

The method needs a failure that comes *every time*. What if it only comes now and then? Then the program depends on something that you do not control yet. There is only a small number of candidates:

| What changes | How you hold it still |
|---|---|
| uninitialised or freed memory | sanitizers, and Valgrind |
| random numbers | print the seed at the start, and allow setting it |
| time and date | hand the time over as a parameter, as in the thermostat |
| addresses, which Linux chooses anew at each start | `setarch -R ./program` switches this off, and GDB does the same |
| the order of several threads | ThreadSanitizer ([13-11](13-11-threads.md)) |
| files from the last run, environment variables, language | an empty folder, and `env -i ./program`, which starts it without any environment variables |
| input that somebody types | record it in a file |

Until you have found out what it is, let the program run many times, and count:

`for i in $(seq 100); do ./program || echo bad; done | grep -c bad`

(`||` means: only if the command before it has failed.) "3 of 100 runs fail" is also a measurement. If after a change, it is 0 of 100, this is a hint, but not a proof.

::: in-firmware A wire as a messenger
On a chip, much more changes by itself: the temperature, the supply voltage, a person who presses a button at the wrong moment. The method stays the same. A chip has small metal legs, its *pins*, and a program can switch the voltage on each one on and off. If one of them is free, the program switches it on when it enters a function, and off when it leaves it. With an oscilloscope, a device that draws a voltage over time, one then sees how long the function took, and in which order things happened. This costs only a few nanoseconds, while a `printf` through a slow cable can change the whole timing.

If the device fails only at the customer's, only recordings help. Then the device must keep a *log*. This is the topic of [12-04](12-04-assertions-and-logging.md).
:::

## Mistakes everyone makes [Core]

::: mistake The failure that disappears when you look
You add a `printf`, and the mistake is gone. You take it out, and it is back.

**What you see:** it seems as if the program knew that it is being watched.

**Why:** nearly always undefined behaviour. Something writes beyond an array, or reads a variable without a value. The `printf` moves things in memory, or changes what lies on the stack. The mistake is still there. It only hits something else.

**Fixed:** do not leave the `printf` in! Translate with `-fsanitize=address,undefined`, and try Valgrind.

**How to avoid it:** let the sanitizers run in all your tests, as in the preset `debug` of your thermostat. Programmers call such a failure a *Heisenbug*, after the physicist Werner Heisenberg, whose name one connects with the idea that observing something changes it.
:::

::: mistake "It cannot be that"
You have checked everything except one function. "That one is right, I wrote it yesterday." Two hours later, it is this function.

**Why:** if the program does the wrong thing, at least one thing that you believe is false. Usually, it is not the thing that you doubt.

**How to avoid it:** write down what you take for granted: "The file is read completely. The list is sorted. This function is called at all." Then test these points, beginning with the cheapest one. Is this program really the one that you have just built? Put a deliberate mistake in, and look whether it appears.
:::

Some shorter ones:

- **Beginning in the debugger.** First make the input small. Otherwise, you step through 400 lines.
- **Repairing the symptom.** `if (total == 158577) total += 329;` makes this one file right.
- **Overlooking the first message.** Warnings and sanitizers come before every guess.
- **Searching when one is tired.** Many mistakes are found under the shower. Take a break if you try the same thing for the third time.
- **Not reading what stands there.** Read the line aloud, word by word, and not what you *wanted* to write.

::: wondering
**Is it not faster simply to look at the code?** Often it is, for small programs and simple mistakes. Give yourself five minutes. If you have not found it by then, the method is faster. Its advantage is that it does not depend on luck.

**What if I cannot make it happen on my computer?** Then the difference between the two computers is your first clue: another version, another language setting, another processor, other data. Ask for the exact input, the version and the output. Then halve the differences.

**Must I always understand the cause? It works now.** If you do not know why it was broken, you do not know why it works now either. At least note it, so that the next person can begin there.
:::

## Letting a program make it small [Deeper]

Making an input small by hand is boring. A program can do it. The idea is simple: take away a piece. Does the failure still happen? Then leave it out for good. Otherwise, put it back, and try the next piece. Begin with large pieces, and let them become smaller and smaller. This method has the name **delta debugging**, and comes from Andreas Zeller. In exercise 5, you write it yourself.

For C programs, there are ready-made tools such as `cvise`. You give it a program of 5000 lines on which a compiler fails, and a script like our `check.sh`. After some minutes, ten lines are left. The people who develop GCC ask for exactly this if you report a mistake in the compiler.

One thing must be right for that: the script must check for *this* failure, and not for any failure. Otherwise, the tool finds a much smaller program that fails for a completely different reason.

## Exercises [Core]

Save your answers in `my-work/12-01/`, and check them from there with
`python3 ../../tools/try.py 12-01 1`.

::: exercise 1 Predict, then change
This program finds the largest number. For which kind of input is it wrong? Predict its output for the input `-5 -3 -9`.

```c file=ex1-start.c input="-5 -3 -9\n"
#include <stdio.h>

int main(void)
{
    int number = 0;
    int largest = 0;

    while (scanf("%d", &number) == 1) {
        if (number > largest) {
            largest = number;
        }
    }
    printf("largest %d\n", largest);
    return 0;
}
```

```output for=ex1-start.c predict
-5 -3 -9
largest 0
```

Write one sentence with the three parts: what was done, what was expected, what came out. Then find the *smallest* input that shows the failure. Now repair the cause, and save the program as `ex1.c`. If there are no numbers at all, it should print `no numbers`.

::: hint
Is one single number enough to show it?
:::

::: hint
The start value must come from the input itself. `bool found = false;` can remember whether there was already a number.
:::

::: solution
```c file=ex1.c input="-5 -3 -9\n" flags="-Wshadow -Wconversion"
#include <stdbool.h>
#include <stdio.h>

int main(void)
{
    int number = 0;
    int largest = 0;
    bool found = false;

    while (scanf("%d", &number) == 1) {
        if (!found || number > largest) {
            largest = number;
            found = true;
        }
    }
    if (found) {
        printf("largest %d\n", largest);
    } else {
        printf("no numbers\n");
    }
    return 0;
}
```

```output for=ex1.c
-5 -3 -9
largest -3
```

```output for=ex1.c input=""
no numbers
```

"I started the program with `-5 -3 -9`. I expected -3, the largest of the three. I got 0, which is not even in the input." The smallest input is a single `-1`. A small example like this shows the cause at once: 0 is the start value.
:::
:::

::: exercise 2 Complete the bisection
Write what `git bisect` does. The commits have the numbers 0 to `count - 1`. Number 0 is good, the last one is bad, and there is one place at which it changes. `is_bad` says whether a commit is bad. Complete `first_bad`. It hands back the first bad commit, and uses `is_bad` as rarely as possible. Save the program as `ex2.c`.

```c file=ex2-starter.c starter
#include <stdbool.h>
#include <stdio.h>

static int culprit = 0;
static int tests = 0;

static bool is_bad(int commit)
{
    tests++;
    return commit >= culprit;
}

/* Commit 0 is good, commit count - 1 is bad. */
static int first_bad(int count, bool (*test)(int commit))
{
    /* your code here */
    return 0;
}

int main(void)
{
    const int culprits[] = {13, 1, 999};

    for (int i = 0; i < 3; i++) {
        culprit = culprits[i];
        tests = 0;

        int found = first_bad(1000, is_bad);

        printf("%d, %s\n", found, tests <= 10 ? "at most 10 tests" : "too many");
    }
    return 0;
}
```

It should print:

```
13, at most 10 tests
1, at most 10 tests
999, at most 10 tests
```

::: hint
Keep two numbers: `good`, a commit that is certainly good, and `bad`, one that is certainly bad. What holds when you are finished?
:::

::: hint
As long as there is at least one commit between them, test the one in the middle, and move one of the two there.
:::

::: solution
```c file=ex2.c flags="-Wshadow -Wconversion"
#include <stdbool.h>
#include <stdio.h>

static int culprit = 0;
static int tests = 0;

static bool is_bad(int commit)
{
    tests++;
    return commit >= culprit;
}

/* Commit 0 is good, commit count - 1 is bad. */
static int first_bad(int count, bool (*test)(int commit))
{
    int good = 0;
    int bad = count - 1;

    while (bad - good > 1) {
        int middle = good + (bad - good) / 2;

        if (test(middle)) {
            bad = middle;
        } else {
            good = middle;
        }
    }
    return bad;
}

int main(void)
{
    const int culprits[] = {13, 1, 999};

    for (int i = 0; i < 3; i++) {
        culprit = culprits[i];
        tests = 0;

        int found = first_bad(1000, is_bad);

        printf("%d, %s\n", found, tests <= 10 ? "at most 10 tests" : "too many");
    }
    return 0;
}
```

```output for=ex2.c
13, at most 10 tests
1, at most 10 tests
999, at most 10 tests
```

The invariant is: `good` is always good, and `bad` is always bad. When both stand next to each other, `bad` must be the first bad one. (In the third case, this is the last commit, about which we knew from the start that it is bad.)
:::
:::

::: exercise 3 Use the method
This program should print each word of the input only once, in the order in which it appears first. For `tea milk tea bread milk`, it works. For the following input, the owner reports: "a word is missing".

```
a b c d e f g h i j
```

It should print all ten letters, each on a line of its own. Do not begin by reading the code. Make the input small first: with how many different words does it fail? Then guess, predict, and repair the cause. There are two mistakes in the program. The second one shows itself with words of a certain length. Save it as `ex3.c`.

There should be room for 100 different words. If there are more, print `too many words` on `stderr`, and hand back 1. Words can have up to 30 characters.

```c file=ex3-starter.c starter input="a b c d e f g h i j\n"
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

static bool is_known(char words[][10], int count, const char *word)
{
    for (int i = 0; i < count; i++) {
        if (strncmp(words[i], word, 9) == 0) {
            return true;
        }
    }
    return false;
}

int main(void)
{
    char words[8][10] = {""};
    char word[31] = "";
    int count = 0;

    while (scanf("%30s", word) == 1) {
        if (!is_known(words, count, word) && count < 8) {
            snprintf(words[count], sizeof words[count], "%.9s", word);
            count++;
            printf("%s\n", word);
        }
    }
    return 0;
}
```

::: hint
With 8 different words, all is well, and with 9, one is missing. Which number in the program is 8?
:::

::: hint
For the second one, try words that begin in the same way: `strawberry` and `strawberries`. From which length on does the program take them for equal?
:::

::: solution
```c file=ex3.c flags="-Wshadow -Wconversion" input="a b c d e f g h i j\n"
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

#define MAX_WORDS 100
#define WORD_SIZE 31

static bool is_known(char words[][WORD_SIZE], int count, const char *word)
{
    for (int i = 0; i < count; i++) {
        if (strcmp(words[i], word) == 0) {
            return true;
        }
    }
    return false;
}

int main(void)
{
    static char words[MAX_WORDS][WORD_SIZE];
    char word[WORD_SIZE] = "";
    int count = 0;

    while (scanf("%30s", word) == 1) {
        if (is_known(words, count, word)) {
            continue;
        }
        if (count == MAX_WORDS) {
            fprintf(stderr, "too many words\n");
            return 1;
        }
        strcpy(words[count], word);
        count++;
        printf("%s\n", word);
    }
    return 0;
}
```

```output for=ex3.c
a b c d e f g h i j
a
b
c
d
e
f
g
h
i
j
```

```output for=ex3.c input="strawberry strawberries strawberry\n"
strawberry strawberries strawberry
strawberry
strawberries
```

Both mistakes have the same character: the program reached a limit, and said nothing. In the first case, it left out words, and in the second, it compared only the first 9 letters. A limit is allowed. But a program must *say* when it is reached.
:::
:::

::: exercise 4 From an empty file
Write a program `ex4.c` that finds the first difference between two results. The input consists of the expected lines, a line with only `---`, and then the lines that a program has really printed. For

```
one
two
three
---
one
twO
three
```

it prints

```
line 2, column 3
expected: two
got:      twO
```

- The column is the place of the first different character, counted from 1. If one line is only the beginning of the other, it is the place directly behind its end.
- If one of the two has fewer lines, the missing line counts as `(nothing)`, and the column is 1.
- If everything is equal, print `equal`, and hand back 0. Otherwise, hand back 1.
- At most 100 expected lines are needed. A line has at most 199 characters.

::: hint
Read the expected lines into an array. The others you can compare one by one while reading.
:::

::: hint
Do not forget the case in which the program has printed *less* than expected. When do you notice it?
:::

::: solution
```c file=ex4.c flags="-Wshadow -Wconversion" input="one\ntwo\nthree\n---\none\ntwO\nthree\n" exit=1
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

#define MAX_LINES 100
#define LINE_SIZE 200

static bool read_line(char *line)
{
    if (fgets(line, LINE_SIZE, stdin) == NULL) {
        return false;
    }
    line[strcspn(line, "\n")] = '\0';
    return true;
}

/* NULL stands for a missing line. */
static int report(int line, const char *expected, const char *got)
{
    int column = 0;

    if (expected != NULL && got != NULL) {
        while (expected[column] != '\0' && expected[column] == got[column]) {
            column++;
        }
    }
    printf("line %d, column %d\n", line, column + 1);
    printf("expected: %s\n", expected != NULL ? expected : "(nothing)");
    printf("got:      %s\n", got != NULL ? got : "(nothing)");
    return 1;
}

int main(void)
{
    static char expected[MAX_LINES][LINE_SIZE];
    char line[LINE_SIZE] = "";
    int count = 0;
    int number = 0;

    while (read_line(line) && strcmp(line, "---") != 0) {
        if (count < MAX_LINES) {
            strcpy(expected[count], line);
            count++;
        }
    }
    while (read_line(line)) {
        if (number == count) {
            return report(number + 1, NULL, line);
        }
        if (strcmp(expected[number], line) != 0) {
            return report(number + 1, expected[number], line);
        }
        number++;
    }
    if (number < count) {
        return report(number + 1, expected[number], NULL);
    }
    printf("equal\n");
    return 0;
}
```

```output for=ex4.c
one
two
three
---
one
twO
line 2, column 3
expected: two
got:      twO
```

```output for=ex4.c input="a\nb\n---\na\nb\n" exit=0
a
b
---
a
b
equal
```

```output for=ex4.c input="a\nb\n---\na\n" exit=1
a
b
---
a
line 2, column 1
expected: b
got:      (nothing)
```

```output for=ex4.c input="a\n---\na\nmore\n" exit=1
a
---
a
more
line 2, column 1
expected: (nothing)
got:      more
```

The *first* difference is the interesting one. All later ones may be consequences. On Linux, the tools `cmp` and `diff` do this work.
:::
:::

::: challenge 5 Delta debugging
Let the computer make an input small. Take this function into your program. It plays the broken program, and says whether it fails with a certain text:

```c
static bool fails(const char *text)
{
    const char *open = strchr(text, '(');

    return open != NULL && strchr(open, ';') != NULL;
}
```

So it fails if there is a `(`, and somewhere behind it a `;`. But act as if you did not know this. Your program may only *ask* `fails`.

Write `ex5.c`. It reads one line with at most 199 characters, without the new line. If this line does not fail, it prints `no failure`, and hands back 1. Otherwise, it makes the line small, and prints the result. For

```
int main(void) { return 0; }
```

it prints `(;`. Use this method:

1. Begin with pieces that are half as long as the text.
2. Go through the text from the left. Leave out one piece. Does it still fail? Then the shorter text is the new one, and you try the same place again. Otherwise, put the piece back, and go on by the length of one piece.
3. At the end, halve the length of the pieces (rounded down), and begin again at 2. After the pass with pieces of length 1, stop if this pass has not removed anything. Otherwise, do another pass with length 1.

::: hint
Write a function that copies a text without the piece from `start` with the length `length`, into a second array.
:::

::: hint
The last piece may be shorter than the others. And the text can become shorter than the length of a piece.
:::

::: solution
```c file=ex5.c flags="-Wshadow -Wconversion" input="int main(void) { return 0; }\n"
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

#define SIZE 200

/* The broken program: it fails if a ( comes somewhere before a ; */
static bool fails(const char *text)
{
    const char *open = strchr(text, '(');

    return open != NULL && strchr(open, ';') != NULL;
}

/* Copies the text without the piece. */
static void leave_out(char *out, const char *text, size_t start, size_t length)
{
    size_t total = strlen(text);
    size_t end = start + length < total ? start + length : total;

    memcpy(out, text, start);
    strcpy(out + start, text + end);
}

/* One pass with pieces of this length. true if something was removed. */
static bool pass(char *text, size_t length)
{
    bool removed = false;
    size_t start = 0;

    while (start < strlen(text)) {
        char shorter[SIZE] = "";

        leave_out(shorter, text, start, length);
        if (fails(shorter)) {
            strcpy(text, shorter);
            removed = true;
        } else {
            start += length;
        }
    }
    return removed;
}

static void shrink(char *text)
{
    size_t length = strlen(text) / 2;

    while (length > 1) {
        pass(text, length);
        length /= 2;
    }
    while (pass(text, 1)) {
        /* again, until no single character can go */
    }
}

int main(void)
{
    char text[SIZE] = "";

    if (fgets(text, sizeof text, stdin) != NULL) {
        text[strcspn(text, "\n")] = '\0';
    }
    if (!fails(text)) {
        printf("no failure\n");
        return 1;
    }
    shrink(text);
    printf("%s\n", text);
    return 0;
}
```

```output for=ex5.c
int main(void) { return 0; }
(;
```

```output for=ex5.c input="a;b(c\n" exit=1
a;b(c
no failure
```

```output for=ex5.c input="((((;;;;\n"
((((;;;;
(;
```

The result is not always the *smallest* possible one. But no single character of it can be left out. That is enough for a human to see the cause.
:::
:::

## Quiz [Core]

```quiz
Q: Which of these is a good description of a failure?
- [ ] "The program does not work with large files." :: What is large? And what happens?
- [x] "`./total < sales.txt` prints 158577. It should be 158906, calculated with a second program." :: Yes: done, got, expected, and the reason for the expectation.
- [ ] "I think there is a problem with `fgets`." :: This is a guess, and not a description.
why: Somebody else must be able to repeat it, and see that it is wrong.

Q: Your guess explains five of your six observations. What do you do?
- [ ] Repair it, five of six is good enough :: The sixth says that you have not understood something.
- [ ] Forget the sixth, it was probably a measuring error :: Then repeat this measurement first.
- [x] Look for a guess that explains all six :: Yes. The one that does not fit is the most valuable one.
why: With 40 characters, our program worked again. Only the right explanation covers that, too.

Q: After your change, the failure no longer appears. You do not know why. What is missing?
- [x] The cause. Take the change back, and see whether the failure returns. Then ask why :: Yes. Otherwise, it may only be hidden.
- [ ] Nothing. The aim is reached :: It may come back at any time, at another place.
- [ ] A second change, to be on the safe side :: Then there are two things that you do not understand.
why: Repair causes, and not symptoms.

Q: What is the first step if a program sometimes fails, and sometimes not?
- [ ] Start it until it works, and then go on :: The failure is still there.
- [x] Find out what differs from run to run, and hold it still :: Yes: seed, time, memory, order. The sanitizers are the first tool for this.
- [ ] Bisect the input :: This only works if each test gives a certain answer.
why: Without a certain failure, no test tells you anything.

Q: With `git bisect run ./test.sh`, what must `test.sh` do?
- [ ] print `good` or `bad` :: Git does not read the output.
- [x] build and test, and end with 0 for good, and 1 for bad :: Yes. Only the exit status counts.
- [ ] change to the next commit :: Git does this by itself.
why: The script answers one question, and Git does the halving.
```

## Summary [Core]

::: summary
- Describe a failure in three parts: done, expected, got.
- Write a check that anybody can run, also a program.
- Make it small. Halve the input, the code or the history.
- A guess must explain *all* observations, and predict something new.
- Change one thing at a time. Take back what did not help.
- At the end: check the original case, look for brothers, keep the test.

| To do this | Write this |
|---|---|
| lines 201 to 300 of a file | `sed -n '201,300p' file` |
| result of a second way | `awk`, a pocket calculator, an older version |
| which commit was it? | `git bisect start BAD GOOD`, then `git bisect run ./test.sh` |
| back to the present | `git bisect reset` |
| always the same addresses | `setarch -R ./program` |
| count failures | `for i in $(seq 100); do ./program \|\| echo bad; done \| grep -c bad` |
:::

Several times, this chapter said: "look at the value in the middle." With `printf`, you have to decide in advance what you want to see, and translate again for each new question. The debugger lets you ask while the program is standing still. In the next chapter, you learn to ask it properly.
