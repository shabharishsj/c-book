# Random numbers

Here is a program that throws a dice five times. It is started three times:

```c file=dice.c quiet
#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    for (int i = 0; i < 5; i++) {
        printf("%d ", rand() % 6 + 1);
    }
    printf("\n");
    return 0;
}
```

```console
$ gcc -std=c17 -Wall -Wextra -Wpedantic dice.c -o dice
$ ./dice
2 5 4 2 6 
$ ./dice
2 5 4 2 6 
$ ./dice
2 5 4 2 6 
```

The numbers look random. But all three lines are the same, and they will be the same tomorrow, too. In a casino, everybody who has watched once would know the next throw.

It is not a mistake in the program. It shows what `rand` really is: a calculation. A computer does exactly what it is told, so it cannot throw a dice. But it can calculate numbers that *look* as if somebody had. In this chapter, you learn how to get different numbers each time, how to make them fair, and when you must not use `rand` at all, because somebody else could calculate them, too.

::: goals
- Explain what a seed is, and choose one on purpose
- Get fair numbers in any range, without `%` spoiling them
- Shuffle a list in the right way
- Say when `rand` is dangerous, and use the operating system's numbers instead
:::

## What is inside [Core]

`rand()` is in `stdlib.h`. Each call hands back a whole number from 0 to `RAND_MAX`. Such a function is called a **pseudo-random number generator**. *Pseudo* means "only seemingly".

The idea is astonishingly simple. The generator remembers a number, its **state**. With each call, it does two things. First, it calculates a *new* state out of the old one, with a multiplication and an addition. Then it hands back a part of the new state. Here is a small one, with every step visible:

```c file=inside.c
#include <stdint.h>
#include <stdio.h>

static uint32_t state = 1;

/* Hands back a number from 0 to 32767. */
static int small_rand(void)
{
    state = state * 1103515245u + 12345u;       /* the new state */
    return (int)((state >> 16) & 0x7FFFu);      /* 15 bits from its upper half */
}

int main(void)
{
    printf("first state %10u\n", (unsigned)state);
    for (int i = 0; i < 4; i++) {
        int result = small_rand();

        printf("new state   %10u -> result %5d\n", (unsigned)state, result);
    }
    return 0;
}
```

```output for=inside.c
first state          1
new state   1103527590 -> result 16838
new state   2524885223 -> result  5758
new state    662824084 -> result 10113
new state   3295386429 -> result 17515
```

The product is nearly always much too large for 32 bits. So it wraps round, and only its lowest 32 bits are left. This makes the bits jump about from one state to the next. Why is only a part handed back? In such a generator, the lowest bits of the state are not random enough. The very last one simply alternates between 0 and 1. So `>> 16` throws the lower 16 bits away, and `& 0x7FFF` keeps 15 of the remaining ones. With 15 bits, the result is from 0 to 32767.

The C standard itself contains such a small generator as an example, with exactly these numbers. But there is no chance in it anywhere. If you know the state, you know all the numbers that will ever follow.

```flow alt="The seed becomes the state. Each call stirs the state and hands back a part of it."
The seed becomes the first *state* -> A call stirs the state: it multiplies and adds -> It stores the new state, and hands back a part of it -> The next call begins with this state -> A call stirs the state: it multiplies and adds
```

The first state is called the **seed**. The same seed always gives the same sequence. If you do not choose one, the seed is 1. That is why the dice at the beginning always fell in the same way.

::: mental-model A thick book full of digits
Imagine a book with nothing but random digits on a thousand pages. If you need a dice, you open it somewhere, and read one digit after the other. The seed is the *page number*. If you always begin on page 1, you always read the same digits. If you begin on a different page each time, nobody notices that it is a book.

**Where this breaks down:** the book of `rand` is not printed. It is calculated while you read. And everybody can have the same book, because the calculation is public. Somebody who has seen a few of your digits can look for the page on which they stand. From then on, this person reads along with you, and knows the next digits before you do. This is the danger that the end of this chapter is about.
:::

::: fun-fact The book really exists
In 1955, the RAND Corporation in California published a book with the title *A Million Random Digits with 100,000 Normal Deviates*. (The company has nothing to do with the function `rand`, whose name is short for *random*. "Normal deviates" are random numbers of another kind, for statistics.) About 400 pages of the book are only digits. Scientists needed them when they wanted to imitate something random on paper or with an early computer, for example in which direction a tiny particle flies after a collision.

The digits came from an electronic machine that worked like a roulette wheel: a counter ran in a circle, from 0 up to its highest number and again from 0, very fast and unevenly, driven by random electrical disturbances. At regular intervals, the machine looked at which number the counter had just reached, and made a digit out of it. The digits were made in 1947. The first results were not good enough: tests showed that some digits came slightly too often, and the engineers had to improve the machine several times. True chance is hard to build. You can still download the book free of charge.
:::

## Choosing a seed [Core]

`srand(seed)` sets the state. For different numbers in each run, you need a seed that is different in each run. The usual choice is the time: `time(NULL)`, from `time.h`, hands back the number of seconds since the beginning of 1970, so it increases by 1 every second. (At the end of 2026, it is about 1.8 billion. Its type is `time_t`, so a cast makes an `unsigned` out of it. The `NULL` only says that you do not want the result stored anywhere else in addition. More about it in [10-07](10-07-time.md).)

```c file=seeded.c varying-output
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

int main(void)
{
    srand((unsigned)time(NULL));        /* once, at the start */

    for (int i = 0; i < 5; i++) {
        printf("%d ", rand() % 6 + 1);
    }
    printf("\n");
    return 0;
}
```

```output for=seeded.c
2 4 6 1 2
```

Now the numbers are different, if at least a second has passed since the last run.

**Call `srand` once, at the beginning of `main`.** Not before each `rand`. You will see in the mistakes what happens then.

### The same numbers on purpose

It sounds like a weakness that a seed always gives the same sequence. It is one of the most useful things about it. Imagine that a game crashes after ten minutes, and the monsters move at random. If you know the seed, you can play exactly the same game again, and again, until you have found the mistake.

So let the seed be *chosen*, and print it:

```c file=replay.c args="42"
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

int main(int argc, char *argv[])
{
    unsigned seed = (unsigned)time(NULL);

    if (argc == 2) {
        seed = (unsigned)strtoul(argv[1], NULL, 10);
    }
    srand(seed);
    printf("seed %u:", seed);
    for (int i = 0; i < 8; i++) {
        printf(" %d", rand() % 100);
    }
    printf("\n");
    return 0;
}
```

```output for=replay.c
seed 42: 66 40 81 41 12 58 21 40
```

Without an argument, the program takes the time. With one, it repeats a run. (There is no check of the text here. If somebody types nonsense, `strtoul` gives 0, and then the seed is simply 0. This does no harm.) The standard promises that the same seed gives the same sequence *with the same library*. On another system, `rand` contains a different recipe, and seed 42 gives other numbers. If you need the same numbers everywhere, write a small generator of your own, as in the challenge.

```quiz
Q: A program begins with `srand(7);` and prints `rand()` three times. You start it twice. What do you see?
- [x] The same three numbers in both runs :: Yes. The same seed, the same sequence.
- [ ] Six different numbers :: For this, the seed would have to be different in the second run.
- [ ] The number 7 three times :: The seed is the start of the calculation, not the result.
why: `rand` calculates. The seed decides everything that follows.
```

## How large is it? [Core]

`rand()` never hands back more than `RAND_MAX`. The standard demands only that this is at least 32767. With glibc on Linux, it is 2147483647. With Microsoft's library on Windows, it is indeed only 32767.

This is a trap for programs that run in both places. Imagine a lottery with 100,000 tickets, with the numbers 0 to 99999. The program draws the winner with `rand() % 100000`. On Linux, this works. On Windows, `rand()` is never larger than 32767, so no higher ticket ever wins, and nothing tells you. You can see the effect with the small generator from above, which has the same limit:

```c file=limit.c
#include <stdint.h>
#include <stdio.h>

static uint32_t state = 1;

static int small_rand(void)             /* 0 to 32767 */
{
    state = state * 1103515245u + 12345u;
    return (int)((state >> 16) & 0x7FFFu);
}

int main(void)
{
    int largest = 0;

    for (int i = 0; i < 1000000; i++) {
        int ticket = small_rand() % 100000;

        if (ticket > largest) {
            largest = ticket;
        }
    }
    printf("largest of a million tickets: %d\n", largest);
    return 0;
}
```

```output for=limit.c
largest of a million tickets: 32767
```

The tickets from 32768 to 99999 can never win. That is two thirds of all tickets.

## Fair ranges [Core]

Now suppose that you need only small numbers, far below `RAND_MAX`. Even then, `%` has a problem. Take a tiny generator as an example. It hands back only the 8 numbers from 0 to 7, all equally often. You want a number from 0 to 2, so you calculate `r % 3`:

| r | 0 | 1 | 2 | 3 | 4 | 5 | 6 | 7 |
|---|---|---|---|---|---|---|---|---|
| r % 3 | 0 | 1 | 2 | 0 | 1 | 2 | 0 | 1 |

Count the last row: 0 comes three times, 1 comes three times, and 2 only twice. So 2 comes less often than the others. The reason: the numbers 0 to 5 make two complete rounds, 0 1 2 and 0 1 2. Then 6 and 7 are left over. They begin a third round, but do not finish it, and give 0 and 1 once more. The left-over numbers always go to the *small* results. This unfairness is called **modulo bias** (*modulo* is another name for the operation `%`, and a *bias* is a preference).

The solution: only the numbers in complete rounds count, here 0 to 5. If a 6 or a 7 comes, throw it away and draw again.

How many numbers count, in general? Let `total` be how many different numbers the generator can give, here 8, and let `n` be how many results you want, here 3. `total / n` is the number of complete rounds. It is a division of whole numbers, so 8 / 3 is 2. Each round has `n` numbers. So `total / n * n` numbers count: 2 * 3 = 6.

```c file=fair.c
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

/* A fair number from 0 to n - 1. n is from 1 to RAND_MAX. */
static int random_below(int n)
{
    assert(n > 0);

    unsigned total = (unsigned)RAND_MAX + 1u;       /* how many different ones */
    unsigned usable = total / (unsigned)n * (unsigned)n;
    unsigned r = 0;

    do {
        r = (unsigned)rand();
    } while (r >= usable);
    return (int)(r % (unsigned)n);
}

/* A fair number from low to high, both included. */
static int random_between(int low, int high)
{
    return low + random_below(high - low + 1);
}

int main(void)
{
    int count[7] = {0};

    srand(1);
    for (int i = 0; i < 60000; i++) {
        count[random_between(1, 6)]++;
    }
    for (int face = 1; face <= 6; face++) {         /* one star for 500 throws */
        printf("%d: %5d ", face, count[face]);
        for (int i = 0; i < count[face]; i += 500) {
            printf("*");
        }
        printf("\n");
    }
    return 0;
}
```

```output for=fair.c
1: 10014 *********************
2:  9912 ********************
3: 10289 *********************
4: 10041 *********************
5:  9875 ********************
6:  9869 ********************
```

Look at three details:

- **`+ 1u` in `unsigned`.** From 0 to `RAND_MAX` there are `RAND_MAX + 1` numbers. As an `int`, this sum would overflow on Linux.
- **The loop.** In theory, it could draw unusable numbers forever. In practice, this does not happen. There is always at least one complete round, and what is left over is always shorter than one round. So more than half of all numbers are usable, even in the worst case. For a dice, all except for the last 2 of the 2147483648 numbers are.
- **`high - low + 1`.** From 1 to 6 there are six numbers, not five, although 6 - 1 is 5.

The counts are not exactly 10000. That would be suspicious, too! If you threw a real dice 60000 times, the counts would also differ from 10000 by about a hundred.

Does the bias matter in practice? With `RAND_MAX` at two billion and a dice with six faces, it is far too small to notice. But take a `RAND_MAX` of 32767, and 10000 results. There are 32768 different numbers. That is 3 complete rounds of 10000, and 2768 are left over. So the results from 0 to 2767 come from 4 different numbers, and all others only from 3. The first ones come one third more often. Your two functions are right in both cases, so use them everywhere.

## Shuffling [Core]

For a card game, you need all 52 cards, each one exactly once, in a random order. This is how you would do it by hand. All cards lie in front of you in a pile. You draw a random one, and put it aside. Then you draw a random one of the *remaining* cards, and put it on top of the first one, and so on, until no card is left.

In a program, both piles are in the same array. The remaining cards are at the front, and the cards that have been drawn are at the back. In the beginning, all 52 are "remaining". In each turn, a random one of the remaining cards is swapped with the *last* of the remaining ones. After that, it belongs to the back part:

```c
for (int i = n - 1; i > 0; i--) {       /* i: the last remaining card */
    int j = random_below(i + 1);        /* a remaining one: 0 to i */

    swap(&cards[i], &cards[j]);
}
```

`n` is the number of cards, and `swap` exchanges two of them. (The whole program follows below.) `j` may be equal to `i`. Then the card is swapped with itself, and stays where it is. This must be possible: in a fair shuffle, the last card also stays in the last place now and then. When only one card is left, at index 0, there is nothing more to draw. That is why the loop ends at 1.

With only four cards, A to D, it could go like this:

```layers alt="Four cards A B C D. Turn 1: i is 3, j is 1. B and D change places: A D C, then B is drawn. Turn 2: i is 2, j is 2. C stays: A D, then C B are drawn. Turn 3: i is 1, j is 0. A and D change places: D, then A C B are drawn."
Turn | `i` | `j`, random | remaining | drawn
start | | | A B C D |
1 | 3 | 1: draw the B | A D C | B
2 | 2 | 2: draw the C | A D | C B
3 | 1 | 0: draw the A | D | A C B
```

The result is D A C B.

Many people write it slightly differently: they swap each place with *any* place of the whole array, so with `random_below(n)` in place of `random_below(i + 1)`. This is called the *naive* shuffle, because it looks just as good, and is not. Let us measure. With three cards, there are six orders. In a fair shuffle, each one comes in 16.7 percent of all cases:

```c file=shuffle.c
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { ROUNDS = 600000 };

static int random_below(int n)
{
    unsigned total = (unsigned)RAND_MAX + 1u;
    unsigned usable = total / (unsigned)n * (unsigned)n;
    unsigned r = 0;

    do {
        r = (unsigned)rand();
    } while (r >= usable);
    return (int)(r % (unsigned)n);
}

static void swap(char *a, char *b)
{
    char old = *a;

    *a = *b;
    *b = old;
}

static void shuffle(char *cards, int n)
{
    for (int i = n - 1; i > 0; i--) {
        swap(&cards[i], &cards[random_below(i + 1)]);
    }
}

static void naive_shuffle(char *cards, int n)
{
    for (int i = 0; i < n; i++) {
        swap(&cards[i], &cards[random_below(n)]);
    }
}

int main(void)
{
    const char *const orders[] = {"ABC", "ACB", "BAC", "BCA", "CAB", "CBA"};
    int right[6] = {0};
    int naive[6] = {0};

    srand(1);
    for (int i = 0; i < ROUNDS; i++) {
        char a[] = "ABC";
        char b[] = "ABC";

        shuffle(a, 3);
        naive_shuffle(b, 3);
        for (int k = 0; k < 6; k++) {
            right[k] += strcmp(a, orders[k]) == 0;
            naive[k] += strcmp(b, orders[k]) == 0;
        }
    }
    printf("order  right  naive\n");
    for (int k = 0; k < 6; k++) {
        printf("%-5s %5.1f%% %5.1f%%\n", orders[k],
               100.0 * right[k] / ROUNDS, 100.0 * naive[k] / ROUNDS);
    }
    return 0;
}
```

```output for=shuffle.c
order  right  naive
ABC    16.7%  14.9%
ACB    16.6%  18.5%
BAC    16.7%  18.4%
BCA    16.7%  18.6%
CAB    16.7%  14.8%
CBA    16.6%  14.8%
```

The naive way prefers some orders. You can even see why without a computer. The naive way draws three times, and each time there are three possibilities. That makes 3 × 3 × 3 = 27 different runs, all equally likely. Each run ends in one of the 6 orders. But 27 / 6 is 4.5, so it is impossible that each order gets the same number of runs. Some get 4, and some get 5.

The right way draws only twice: first one of 3 cards, then one of 2. That makes 3 × 2 = 6 runs, and each of the 6 orders gets exactly one.

## When rand is dangerous [Core]

So far, "looks random" was enough. Now somebody has an *interest* in guessing the next number: at a game for money, or with a password, a secret link, a key.

An example. A web shop sells vouchers. Each one has a secret code with six digits, and whoever types in the code can shop for 50 euros. The program of the shop is started every morning. It calls `srand` with the time, and then makes the codes with `rand`, one after the other.

An attacker wants to shop with vouchers that *other* people have paid for. For this, they need the codes of these people. They do the following:

1. They buy one voucher themselves, as the first customer of the day. So they know the first code.
2. They know that the shop opened between 8 and 9 o'clock. So the program was started in this hour. The seed is the second of the start, and an hour has only 3600 seconds. So there are only 3600 possible seeds.
3. They have the same function `rand` as the shop, because it is in every Linux. So they try all 3600 seeds on their own computer. For each one, they calculate the first code, and compare it with their voucher.

This program plays both roles, first the shop, and then the attacker:

```c file=guess.c
#include <stdio.h>
#include <stdlib.h>

static int next_code(void)
{
    return rand() % 1000000;
}

int main(void)
{
    /* the shop, started at some secret second */
    srand(1798612345u);

    int my_voucher = next_code();
    int your_voucher = next_code();

    /* the attacker knows only my_voucher, and the hour */
    unsigned hour = 1798610400u;

    for (unsigned seed = hour; seed < hour + 3600u; seed++) {
        srand(seed);
        if (next_code() == my_voucher) {
            printf("the shop started at second %u\n", seed - hour);
            printf("the next voucher is  %06d\n", next_code());
        }
    }
    printf("the shop really sent %06d\n", your_voucher);
    return 0;
}
```

```output for=guess.c
the shop started at second 1945
the next voucher is  566000
the shop really sent 566000
```

From one code, the attacker has found the seed. With the right seed, `rand` gives them the same sequence as the shop: the codes of all the other customers. This takes a fraction of a second. A better mixture in the generator would not help at all, because the *seed* is what is being guessed.

::: bug-story Reading the cards of the others
In 1999, people could already play poker for real money on the internet. A program on the server shuffled the cards. Several poker websites used the same program for this, from the company ASF Software. To show the players that the shuffling was fair, the company published this part of its source code.

A group of security experts at another company, Reliable Software Technologies, read the code. They found three mistakes:

1. **The shuffle was unfair.** It used the "naive" way that you have just measured, so some orders came more often than others.
2. **There were too few seeds.** A seed had 32 bits. So there were at most about 4 billion different ones, and from each seed comes exactly one order of the cards. But 52 cards can lie in a gigantic number of orders, a number with 68 digits. Nearly all of them could never appear.
3. **The seed came from the clock.** The program took the milliseconds since midnight. A day has 86,400,000 milliseconds. So of the 4 billion seeds, only 86,400,000 were ever used, and every day the same ones.

The third mistake was the worst. The experts wrote a program for a player who takes part in such a game. The cards are shuffled at the beginning of each game, and the player sees on the screen when a game begins. So the program looked at its own clock at this moment. The clock of the server shows nearly the same time, perhaps a few seconds more or less. This is the time from which the server had made its seed. So only a small number of seeds came into question. Their own program tried them one after the other. For each seed, it shuffled the cards in the same way as the server. A player always sees some of the cards: their own, and those that lie open on the table. So the program compared these with the shuffled cards. Only one seed gave the right ones. And with this seed, the program knew the whole pack: the cards of all other players, and the cards that were still to come.

The experts did not use this to win money. They told the company, and it changed the program.
:::

For everything that must stay secret, ask the operating system. It has something that your program does not have: contact with the real world. It notices at which exact moment a key is pressed, or data arrives from the network, down to the billionth of a second. Nobody can predict these moments. Many processors also have a part that measures electrical noise. The operating system mixes all this together, uses it as the seed of a very good generator, and mixes in something new all the time.

On Linux, the function that gives you such numbers is `getrandom`:

```c file=secure.c std=gnu17 varying-output
#include <stdint.h>
#include <stdio.h>
#include <sys/random.h>

int main(void)
{
    uint8_t key[16] = {0};

    if (getrandom(key, sizeof key, 0) != (ssize_t)sizeof key) {
        perror("getrandom");
        return 1;
    }
    for (size_t i = 0; i < sizeof key; i++) {
        printf("%02x", key[i]);
    }
    printf("\n");
    return 0;
}
```

```output for=secure.c
2f2cd9dc1515e07730fa0fd870a45d94
```

`getrandom(key, sizeof key, 0)` writes random bytes into the array `key`, as many as the second argument says. It hands back how many it has written. The system takes care of the seed itself, so you cannot choose a bad one. The 0 at the end means "no special wishes". It is not part of standard C, so the program needs `-std=gnu17`. If you ask for at most 256 bytes, you normally get all of them at once. If you need more, call it in a loop. (`ssize_t` is a POSIX type, a `size_t` that can also be -1.) macOS has `arc4random_buf` for this, and Windows `BCryptGenRandom`.

| You need numbers for | Take |
|---|---|
| a game, a demonstration, an animation | `rand` with the time as seed |
| a test that you want to repeat | `rand` or your own generator, with a fixed seed |
| scientific calculations with billions of random numbers | a better generator from a special library, not `rand` |
| passwords, keys, vouchers, games for money | the operating system: `getrandom` |

::: in-firmware A chip has no idea what time it is
Many devices do not have a clock that goes on when they are switched off. Then `time` cannot give a seed, and after each start, the device has exactly the same state as after the last one. So its "random" numbers are the same, too, in every device of the series.

This is a real danger. Devices on the internet need a secret **key**: a very large random number, with which they encrypt their data. Whoever knows the key can read everything. Many devices, such as routers, make their key by themselves, when they are switched on for the first time. But at this moment, a router has no keyboard, no disk, and nothing has arrived from the network yet. So its operating system has not collected anything random. Two devices of the same kind then calculate nearly the same numbers.

In 2012, researchers collected the public part of the keys of millions of computers on the internet, and compared them. Many had parts in common, because they came from such devices. And from two keys with a common part, one can calculate the secret. In this way, the researchers got the secret keys of tens of thousands of devices.

That is why many microcontrollers have a special unit that turns electrical noise into random bits. If yours has none, use the lowest bit of a sensor that is never quite still, but only for harmless things such as the blinking of a light.
:::

## Mistakes everyone makes [Core]

::: mistake srand in the loop
```c file=loop-seed.c broken varying-output
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

int main(void)
{
    for (int i = 0; i < 5; i++) {
        srand((unsigned)time(NULL));
        printf("%d ", rand() % 6 + 1);
    }
    printf("\n");
    return 0;
}
```

```output for=loop-seed.c
1 1 1 1 1
```

**What you see:** the same number five times.

**Why:** the loop is finished within the same second. So `time` gives the same seed each time, and `rand` begins from the start each time.

**Fixed:** `srand` once, in front of the loop.

**How to avoid it:** `srand` belongs to the first lines of `main`. Never put it into a function that is called several times. (The attacker's program above calls it in a loop. But there, starting again from the beginning is exactly what is wanted.)
:::

::: mistake A range that is off by one
```c file=range.c broken
#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    int low = 5;
    int high = 10;
    int smallest = 100;
    int largest = 0;

    for (int i = 0; i < 100000; i++) {
        int n = low + rand() % (high - low);

        smallest = n < smallest ? n : smallest;
        largest = n > largest ? n : largest;
    }
    printf("from %d to %d\n", smallest, largest);
    return 0;
}
```

```output for=range.c
from 5 to 9
```

**What you see:** 10 never comes, in a hundred thousand attempts.

**Why:** `high - low` is 5 here, and `rand() % 5` gives 0 to 4. That is five numbers, but from 5 to 10 there are six.

**Fixed:** `low + rand() % (high - low + 1)`, or better, `random_between(low, high)`.

**How to avoid it:** test such a function by looking for the smallest and the largest value. If you only look at five results, you will not notice anything.
:::

Some shorter ones:

- **`rand() / RAND_MAX`** for a number between 0 and 1. This is an `int` division, and gives nearly always 0. Right: `rand() / (RAND_MAX + 1.0)`.
- **`(rand() % 6 + 1) * 2`** for the sum of two dice. That is *one* dice, doubled. So only even numbers come: 2, 4, 6, 8, 10 and 12. For two dice, call `rand` twice, and add.
- **Counting on "it will certainly be different".** Two random numbers can be the same. If you need different ones, put all possible numbers into an array, shuffle it, and take the first few. Or compare each new number with the earlier ones, and draw again if it was already there.
- **Tests with the time as seed.** Then a test fails on Tuesday and passes on Wednesday. Fix the seed, or print it.
- **`rand` for passwords.** See above.

::: wondering
**Why does nobody repair `rand`?** The standard promises that the same seed gives the same sequence. Many programs rely on it: a new recipe would change their results. So better generators get new names.

**Is a random number from the operating system "really" random?** For all practical purposes, yes. It is also calculated. But the seed comes from the real world, and it is so long that nobody can try all possibilities. And the calculation is made in such a way that nobody can work back from the results to the seed.

**After how many numbers does the sequence repeat?** The small generator above has 2 to the power of 32 states, so after about four billion calls at the latest. The one in glibc takes very much longer.
:::

## Numbers with a point, and other shapes [Deeper]

A `double` from 0 up to, but not including, 1 is the raw material for much else: `rand() / (RAND_MAX + 1.0)`. The `1.0` makes it a `double` calculation, and because of the `+ 1.0`, the result never reaches 1.

Put this into a function `random_unit()`. With it, you can let something happen with a certain probability: `if (random_unit() < 0.3)` is true in about 30 percent of all cases, because 30 percent of the numbers from 0 to 1 are smaller than 0.3.

And you can calculate things for which you have no formula. This is called a **Monte Carlo** method, after the town with the famous casino. Take a square with sides of 1, and draw a quarter of a circle with the radius 1 around its lower left corner. The square has the area 1. A whole circle with the radius 1 has the area π, so the quarter has π / 4. Now throw darts at the square, at random. The share that hits the quarter circle is then about π / 4. A dart at (x, y) has hit it if its distance from the corner is less than 1, so if x² + y² < 1. At the end, the program multiplies the share by 4, and gets π:

```c file=darts.c
#include <stdio.h>
#include <stdlib.h>

static double random_unit(void)
{
    return rand() / (RAND_MAX + 1.0);
}

int main(void)
{
    long inside = 0;
    long thrown = 0;

    srand(1);
    for (long target = 100; target <= 10000000; target *= 100) {
        while (thrown < target) {
            double x = random_unit();
            double y = random_unit();

            inside += x * x + y * y < 1.0;
            thrown++;
        }
        printf("%8ld darts: pi is about %.4f\n", thrown,
               4.0 * (double)inside / (double)thrown);
    }
    return 0;
}
```

```output for=darts.c
     100 darts: pi is about 3.1200
   10000 darts: pi is about 3.1712
 1000000 darts: pi is about 3.1417
```

With few darts, the result is partly luck: here, 100 darts even happened to come closer than 10000. But with more darts, the error usually becomes smaller. It shrinks slowly, though: with 100 times as many darts, it is only 10 times smaller. So for one more correct digit, you need about 100 times as many darts. This is slow, but it works for problems that are far too complicated for a formula: the weather, the traffic, the risk of a bank.

### A better generator in three lines

`rand` is not good enough for large simulations, and different on each system. This generator, called *xorshift*, was published by George Marsaglia in 2003. It needs only shifts and `^`, so it is also fast on small chips:

```c file=xorshift.c
#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>

/* The state must never be 0. */
static uint32_t next_random(uint32_t *state)
{
    uint32_t x = *state;

    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    *state = x;
    return x;
}

int main(void)
{
    uint32_t state = 1;

    for (int i = 0; i < 4; i++) {
        printf("%" PRIu32 "\n", next_random(&state));
    }
    return 0;
}
```

```output for=xorshift.c
270369
67634689
2647435461
307599695
```

The state goes through all 4294967295 values except for 0, and only then does everything repeat. (If the state were 0, it would stay 0 forever: shifting and `^` make 0 out of 0.) And it keeps its state in *your* variable. So each part of a program can have a generator of its own, and two threads do not get in each other's way.

It is no more secure than `rand`. The result *is* the state: whoever sees one number knows all the following ones.

## The exact rules [Expert]

- `RAND_MAX` is at least 32767. The numbers that `rand` hands back lie from 0 to `RAND_MAX`, both included. The standard says nothing about their quality. It even says expressly that there are no guarantees.
- Without a call of `srand`, `rand` behaves as after `srand(1)`.
- If several threads call `rand` at the same time, the standard promises nothing. In glibc, this is safe, but which thread gets which number is then a matter of chance.
- POSIX has `random` and `srandom`, with a guaranteed better quality of the low bits, and `rand_r`, which keeps its state in your variable. New programs should no longer use `rand_r`.
- In older libraries, the low bits of `rand` were much worse than the high ones. `rand() % 2` alternated between 0 and 1 in some of them. So old texts recommend `rand() / (RAND_MAX / n + 1)` in place of `rand() % n`. A division uses the high bits. With today's usual libraries, this is not necessary.
- `getrandom` can be interrupted by a signal (a message from the operating system, the topic of 13-09) when it is asked for more than 256 bytes, or before the system's collection has been filled. Then it hands back fewer bytes, or -1 with `EINTR`. A loop, as in [15-02](15-02-when-reads-come-up-short.md), handles this.

## Exercises [Core]

Save your answers in `my-work/10-05/`, and check them from there with
`python3 ../../tools/try.py 10-05 1`.

::: exercise 1 Predict, then change
You cannot know the random numbers here. What does this program print anyway?

```c file=ex1-start.c
#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    srand(99);

    int a = rand();

    srand(99);

    int b = rand();

    printf("%d\n", a == b);

    int smallest = 1000;
    int largest = -1000;

    for (int i = 0; i < 100000; i++) {
        int n = 10 + rand() % 5;

        smallest = n < smallest ? n : smallest;
        largest = n > largest ? n : largest;
    }
    printf("%d to %d\n", smallest, largest);
    return 0;
}
```

```output for=ex1-start.c predict
1
10 to 14
```

Save it as `ex1.c`. Change only the line with `% 5` so that the last line becomes `-3 to 3`.

::: hint
How many numbers are there from -3 to 3? Do not forget the 0.
:::

::: solution
```c file=ex1.c
#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    srand(99);

    int a = rand();

    srand(99);

    int b = rand();

    printf("%d\n", a == b);

    int smallest = 1000;
    int largest = -1000;

    for (int i = 0; i < 100000; i++) {
        int n = -3 + rand() % 7;

        smallest = n < smallest ? n : smallest;
        largest = n > largest ? n : largest;
    }
    printf("%d to %d\n", smallest, largest);
    return 0;
}
```

```output for=ex1.c
1
-3 to 3
```
:::
:::

::: exercise 2 Complete the fair draw
How do you test a function that uses chance? You replace the chance. `raw` in this program hands back numbers from 0 to 7 from a fixed list, as if it were a tiny generator. Complete `random_below` for it, with the method from the text. Save the program as `ex2.c`.

```c file=ex2-starter.c starter
#include <assert.h>
#include <stdio.h>

enum { RAW_COUNT = 8 };                 /* raw gives 0 to 7 */

static const int *script = NULL;

static int raw(void)
{
    return *script++;
}

/* A fair number from 0 to n - 1. n is from 1 to RAW_COUNT. */
static int random_below(int n)
{
    return raw() % n;                   /* not fair yet */
}

int main(void)
{
    const int a[] = {4, 5};
    const int b[] = {7, 6, 7, 2};
    const int c[] = {7, 0};
    const int d[] = {7, 6, 5, 3};

    script = a;
    assert(random_below(3) == 1);
    assert(random_below(3) == 2);
    script = b;
    assert(random_below(3) == 2);       /* 7, 6, 7 are thrown away */
    script = c;
    assert(random_below(8) == 7);       /* here, all are usable */
    assert(random_below(8) == 0);
    script = d;
    assert(random_below(5) == 3);       /* 7, 6, 5 are thrown away */
    printf("All tests passed.\n");
    return 0;
}
```

::: hint
First calculate how many numbers are usable: the largest multiple of `n` that is not larger than `RAW_COUNT`. For n = 3 this is 6, for n = 8 it is 8, and for n = 5 it is 5.
:::

::: hint
Then a `do { ... } while (r >= usable);` loop, and `r % n` at the end.
:::

::: solution
```c file=ex2.c
#include <assert.h>
#include <stdio.h>

enum { RAW_COUNT = 8 };                 /* raw gives 0 to 7 */

static const int *script = NULL;

static int raw(void)
{
    return *script++;
}

/* A fair number from 0 to n - 1. n is from 1 to RAW_COUNT. */
static int random_below(int n)
{
    int usable = RAW_COUNT / n * n;
    int r = 0;

    do {
        r = raw();
    } while (r >= usable);
    return r % n;
}

int main(void)
{
    const int a[] = {4, 5};
    const int b[] = {7, 6, 7, 2};
    const int c[] = {7, 0};
    const int d[] = {7, 6, 5, 3};

    script = a;
    assert(random_below(3) == 1);
    assert(random_below(3) == 2);
    script = b;
    assert(random_below(3) == 2);       /* 7, 6, 7 are thrown away */
    script = c;
    assert(random_below(8) == 7);       /* here, all are usable */
    assert(random_below(8) == 0);
    script = d;
    assert(random_below(5) == 3);       /* 7, 6, 5 are thrown away */
    printf("All tests passed.\n");
    return 0;
}
```

```output for=ex2.c
All tests passed.
```

Replacing a source of chance (or of time, or of sensor values) by a fixed list is a standard trick for tests. You will meet it again in Parts 12 and 20.
:::
:::

::: exercise 3 Repair the lottery
`draw` should fill `numbers` with 6 *different* numbers from 1 to 49. `main` checks this for 10000 draws. There are three mistakes. The right program prints `no number twice`, `from 1 to 49` and `draws differ`. Save it as `ex3.c`.

```c file=ex3-starter.c starter
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { PICK = 6, HIGHEST = 49, DRAWS = 10000 };

static void draw(int numbers[PICK])
{
    srand(2027);
    for (int i = 0; i < PICK; i++) {
        numbers[i] = rand() % HIGHEST;
    }
}

int main(void)
{
    int old[PICK] = {0};
    int now[PICK] = {0};
    bool twice = false;
    int same = 0;
    int smallest = HIGHEST;
    int largest = 0;

    srand(1);
    for (int d = 0; d < DRAWS; d++) {
        draw(now);
        for (int i = 0; i < PICK; i++) {
            smallest = now[i] < smallest ? now[i] : smallest;
            largest = now[i] > largest ? now[i] : largest;
            for (int k = 0; k < i; k++) {
                twice = twice || now[i] == now[k];
            }
        }
        same += memcmp(old, now, sizeof now) == 0;
        memcpy(old, now, sizeof now);
    }
    printf("%s\n", twice ? "a number came twice" : "no number twice");
    printf("from %d to %d\n", smallest, largest);
    printf("%s\n", same > 10 ? "always the same draw" : "draws differ");
    return 0;
}
```

::: hint
Two of the mistakes are in the section "Mistakes everyone makes". The third: nothing prevents the same number from coming twice.
:::

::: hint
For different numbers, there are two ways. Either put all 49 numbers into an array, like balls in a drum. Draw a random one, and then remove it from the drum, so that only 48 are left, and so on. Or draw a number again as long as it is already among the earlier ones.
:::

::: solution
```c file=ex3.c
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { PICK = 6, HIGHEST = 49, DRAWS = 10000 };

static void draw(int numbers[PICK])
{
    int balls[HIGHEST] = {0};

    for (int i = 0; i < HIGHEST; i++) {
        balls[i] = i + 1;
    }
    for (int i = 0; i < PICK; i++) {
        int left = HIGHEST - i;
        int k = rand() % left;

        numbers[i] = balls[k];
        balls[k] = balls[left - 1];     /* the last ball fills the gap */
    }
}

int main(void)
{
    int old[PICK] = {0};
    int now[PICK] = {0};
    bool twice = false;
    int same = 0;
    int smallest = HIGHEST;
    int largest = 0;

    srand(1);
    for (int d = 0; d < DRAWS; d++) {
        draw(now);
        for (int i = 0; i < PICK; i++) {
            smallest = now[i] < smallest ? now[i] : smallest;
            largest = now[i] > largest ? now[i] : largest;
            for (int k = 0; k < i; k++) {
                twice = twice || now[i] == now[k];
            }
        }
        same += memcmp(old, now, sizeof now) == 0;
        memcpy(old, now, sizeof now);
    }
    printf("%s\n", twice ? "a number came twice" : "no number twice");
    printf("from %d to %d\n", smallest, largest);
    printf("%s\n", same > 10 ? "always the same draw" : "draws differ");
    return 0;
}
```

```output for=ex3.c
no number twice
from 1 to 49
draws differ
```

The program does what a real lottery machine does: a ball that has been drawn is no longer in the drum. For `rand() % left`, your `random_below(left)` would be a little fairer. And for a lottery with real money, `rand` would be the wrong choice altogether.
:::
:::

::: exercise 4 From an empty file
How many people must be in a room so that two of them probably have their birthday on the same day? Most people guess a number above 100. Let the computer try it out.

Write `ex4.c`. The argument is the number of people, from 2 to 365. The program simulates 20000 rooms, gives everybody a random birthday (0 to 364), and counts the rooms in which at least two people have the same birthday. It prints in how many of 10 rooms this is so, on average, rounded to a whole number:

```
./ex4 10
10 people: in about 1 of 10 rooms
./ex4 23
23 people: in about 5 of 10 rooms
./ex4 50
50 people: in about 10 of 10 rooms
```

Take a fixed seed. For a wrong argument, print `Usage: ex4 PEOPLE (2 to 365)` on `stderr`, and return 2.

::: hint
For one room: an array `bool taken[365]`, all `false`. For each person, draw a day. If it is taken, there are two. Otherwise, mark it.
:::

::: hint
`lround(10.0 * hits / ROOMS)` gives the tenths. Compile with `-lm`.
:::

::: solution
```c file=ex4.c args="23" flags="-lm"
#include <math.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

enum { DAYS = 365, ROOMS = 20000 };

static int random_below(int n)
{
    unsigned total = (unsigned)RAND_MAX + 1u;
    unsigned usable = total / (unsigned)n * (unsigned)n;
    unsigned r = 0;

    do {
        r = (unsigned)rand();
    } while (r >= usable);
    return (int)(r % (unsigned)n);
}

/* One room: do at least two people share a birthday? */
static bool shared_birthday(long people)
{
    bool taken[DAYS] = {false};

    for (long i = 0; i < people; i++) {
        int day = random_below(DAYS);

        if (taken[day]) {
            return true;
        }
        taken[day] = true;
    }
    return false;
}

int main(int argc, char *argv[])
{
    char *end = NULL;
    long people = argc == 2 ? strtol(argv[1], &end, 10) : 0;
    int hits = 0;

    if (people < 2 || people > DAYS || *end != '\0') {
        fprintf(stderr, "Usage: ex4 PEOPLE (2 to 365)\n");
        return 2;
    }
    srand(1);
    for (int i = 0; i < ROOMS; i++) {
        hits += shared_birthday(people);
    }
    printf("%ld people: in about %ld of 10 rooms\n", people,
           lround(10.0 * hits / ROOMS));
    return 0;
}
```

```output for=ex4.c
23 people: in about 5 of 10 rooms
```

```output for=ex4.c args="10"
10 people: in about 1 of 10 rooms
```

```output for=ex4.c args="50"
50 people: in about 10 of 10 rooms
```

```output for=ex4.c args="1" exit=2
Usage: ex4 PEOPLE (2 to 365)
```

23 people are enough for one half! The reason: it is not about *your* birthday, but about any pair, and 23 people form 253 pairs. The exact value is 50.7 percent.

This has consequences for programs: if you give random numbers to things and hope that they are all different, you get a pair much earlier than you expect.
:::
:::

::: challenge 5 The same cards on every computer
Write `ex5.c`. It shuffles a pack of 52 cards, and prints the first five. The seed is the argument, and the result must be the same on every computer. So use the generator *xorshift* from the [Deeper] section in place of `rand`:

```c
x ^= x << 13;
x ^= x >> 17;
x ^= x << 5;
```

The state is a `uint32_t` that begins with the seed. Each call changes the state in these three steps, and the result is the new state.

- A pack has four *suits* (kinds of cards) with 13 cards each. The cards are numbered from 0 to 51. `card / 13` gives the suit, in the order `clubs`, `diamonds`, `hearts`, `spades`. `card % 13` gives the value, in the order `2 3 4 5 6 7 8 9 10 J Q K A`.
- Shuffle as in the text: `i` from 51 down to 1, and `j` a fair number from 0 to `i`. The generator gives numbers from 1 to 4294967295. First subtract 1, so that they begin at 0. There are then 4294967295 different numbers, and this is `total` in the method from the text. Throw away the left-over ones, and take `% (i + 1)`.
- Print the cards with the indices 0 to 4, each on one line, such as `10 of hearts`.
- The seed is a number from 1 to 4294967295. For anything else, print `Usage: ex5 SEED (1 to 4294967295)` on `stderr`, and return 2.

::: hint
Three functions: `next_random(uint32_t *state)`, `random_below(uint32_t *state, uint32_t n)` and `shuffle(int *cards, int n, uint32_t *state)`. In `random_below`, `usable` is `UINT32_MAX / n * n`.
:::

::: hint
For the seed, take `parse_u32` from [Numbers from text](10-03-numbers-from-text.md): `strtoul` alone would accept `-1`.
:::

::: solution
```c file=ex5.c args="2027"
#include <ctype.h>
#include <errno.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

enum { CARDS = 52, RANKS = 13, HAND = 5 };

static bool parse_u32(const char *text, uint32_t *result)
{
    if (!isdigit((unsigned char)text[0])) {
        return false;
    }

    char *end = NULL;

    errno = 0;
    unsigned long long n = strtoull(text, &end, 10);

    if (*end != '\0' || errno == ERANGE || n > UINT32_MAX) {
        return false;
    }
    *result = (uint32_t)n;
    return true;
}

/* xorshift: 1 to 4294967295. The state must not be 0. */
static uint32_t next_random(uint32_t *state)
{
    uint32_t x = *state;

    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    *state = x;
    return x;
}

/* A fair number from 0 to n - 1. */
static uint32_t random_below(uint32_t *state, uint32_t n)
{
    uint32_t usable = UINT32_MAX / n * n;
    uint32_t r = 0;

    do {
        r = next_random(state) - 1u;
    } while (r >= usable);
    return r % n;
}

static void shuffle(int *cards, int n, uint32_t *state)
{
    for (int i = n - 1; i > 0; i--) {
        uint32_t j = random_below(state, (uint32_t)i + 1u);
        int old = cards[i];

        cards[i] = cards[j];
        cards[j] = old;
    }
}

int main(int argc, char *argv[])
{
    static const char *const suits[] = {"clubs", "diamonds", "hearts", "spades"};
    static const char *const ranks[] = {
        "2", "3", "4", "5", "6", "7", "8", "9", "10", "J", "Q", "K", "A"
    };
    int cards[CARDS] = {0};
    uint32_t state = 0;

    if (argc != 2 || !parse_u32(argv[1], &state) || state == 0) {
        fprintf(stderr, "Usage: ex5 SEED (1 to 4294967295)\n");
        return 2;
    }
    for (int i = 0; i < CARDS; i++) {
        cards[i] = i;
    }
    shuffle(cards, CARDS, &state);
    for (int i = 0; i < HAND; i++) {
        printf("%s of %s\n", ranks[cards[i] % RANKS], suits[cards[i] / RANKS]);
    }
    return 0;
}
```

```output for=ex5.c
9 of spades
A of hearts
Q of hearts
2 of clubs
A of diamonds
```

```output for=ex5.c args="1"
2 of spades
Q of hearts
2 of hearts
9 of spades
6 of diamonds
```

```output for=ex5.c args="0" exit=2
Usage: ex5 SEED (1 to 4294967295)
```

```output for=ex5.c args="-1" exit=2
Usage: ex5 SEED (1 to 4294967295)
```

For a game among friends, this is fine. For money, it has the weakness of 1999: only four billion of the possible orders can appear, and whoever sees enough cards can find the seed.
:::
:::

## Quiz [Core]

```quiz
Q: Why does a program with `rand`, but without `srand`, always print the same numbers?
- [ ] `rand` is broken :: It does exactly what the standard demands.
- [x] The seed is then always 1 :: Yes. The same seed, the same sequence.
- [ ] The compiler calculates the numbers once :: They are calculated while the program runs.
why: For different numbers, you need a seed that is different each time.

Q: A generator gives 0 to 9, all equally often. Which results does `r % 4` prefer?
- [x] 0 and 1 :: Yes. 8 and 9 are left over, and become 0 and 1.
- [ ] 2 and 3 :: The left-over numbers go to the small results.
- [ ] None, because `%` is exact :: The calculation is exact, but 10 cannot be divided evenly by 4.
why: Throw 8 and 9 away and draw again. Then all four are equally likely.

Q: What is right for a random link with which somebody can reset their password?
- [ ] `srand(time(NULL))` and `rand` :: Whoever knows the approximate time can try all seeds.
- [ ] `rand` with a seed that is kept secret :: A seed of 32 bits can be found by trying, from only a few results.
- [x] bytes from `getrandom` :: Yes. There is no seed that somebody could guess.
why: As soon as somebody has an interest in guessing, `rand` is out.

Q: Where does `srand` belong?
- [ ] In front of every `rand` :: Then you often get the same number again and again.
- [x] Once, at the start of `main` :: Yes.
- [ ] At the end of the program, for the next run :: The state is lost when the program ends.
why: Each call of `srand` starts the sequence anew.

Q: How do you get a fair number from 20 to 30?
- [ ] `20 + random_below(10)` :: This ends at 29.
- [ ] `random_below(30) + 20` :: This goes from 20 to 49.
- [x] `20 + random_below(11)` :: Yes. From 20 to 30 there are eleven numbers.
why: The count is `high - low + 1`.
```

## Summary [Core]

::: summary
- `rand` calculates. The seed decides the whole sequence, and without `srand` it is 1.
- Call `srand` once at the start: with the time for variety, with a fixed number for tests.
- `RAND_MAX` can be as small as 32767.
- `%` alone prefers small results. Throw the left-over numbers away and draw again.
- Shuffle from the last index down to 1, and swap each place `i` with a random index from 0 to `i`.
- For secrets and for money, never use `rand`. Ask the operating system.

| To do this | Write this |
|---|---|
| different numbers each time | `srand((unsigned)time(NULL));` once |
| repeat a run | `srand(42);` |
| fair number from 0 to n - 1 | `random_below(n)`, from this chapter |
| from `low` to `high` | `low + random_below(high - low + 1)` |
| from 0 up to 1 | `rand() / (RAND_MAX + 1.0)` |
| shuffle | `i` from `n - 1` to 1, `j = random_below(i + 1)`, swap |
| secret bytes on Linux | `getrandom(key, sizeof key, 0)` |
:::

You have brought a list into disorder. The next chapter goes the other way: it puts lists in order, and finds things in them at lightning speed, with two functions of the library. Both want to know from you what "smaller" means. And there is one short, popular answer to this question that is wrong.
