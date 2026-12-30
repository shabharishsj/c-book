# Hash table

A cloakroom in a theatre has 1000 hooks. Three hundred guests hand in their coats, and everybody gets a number. After the performance, nobody has to look through 300 coats: the number says where the coat hangs.

Now imagine that the guests have lost their numbers. They only know their names. Could one *calculate* the hook from the name? For example like this: add up the letters (a = 1, b = 2, ...), and take the last three digits of the sum. "Ada" would be 1 + 4 + 1 = 6, so hook 6. When handing in, one calculates 6, and when fetching, one calculates 6 again. Nobody has to search, and nobody needs a number.

This is the whole idea of the **hash table**. It finds one entry among a million in about the same time as among ten. It is the most important way of storing data after the array, and many languages, such as Python and JavaScript, have it built in. In C, you build it yourself. There is only one catch: "Amy" and "May" consist of the same letters. Both have the sum 39, and meet at the same hook.

::: goals
- Calculate a place from a text
- Deal with two keys that get the same place
- Let the table grow at the right time
- Know what a hash table cannot do
:::

## From the text to the place [Core]

What one looks for is called the **key**, for example a word or a customer number. What belongs to it is the **value**. A **hash function** turns the key into a large number. This number is called the **hash**, because "to hash" means to chop something up and mix it. And the remainder of this number, divided by the number of places, is the place:

```c file=places.c flags="-Wshadow -Wconversion"
#include <stdint.h>
#include <stdio.h>

/* The FNV-1a hash of a text. */
static uint32_t hash_text(const char *text)
{
    uint32_t hash = 2166136261U;

    for (; *text != '\0'; text++) {
        hash ^= (unsigned char)*text;
        hash *= 16777619U;
    }
    return hash;
}

int main(void)
{
    const char *const words[] = {"apple", "pear", "plum", "peach", "apples"};

    for (int i = 0; i < 5; i++) {
        uint32_t hash = hash_text(words[i]);

        printf("%-7s %10u  place %u of 8\n", words[i], (unsigned int)hash,
               (unsigned int)(hash % 8));
    }
    return 0;
}
```

```output for=places.c
apple    280767167  place 7 of 8
pear    3491742317  place 5 of 8
plum    3064836203  place 3 of 8
peach   2698319462  place 6 of 8
apples   607608612  place 4 of 8
```

This function has the name FNV-1a, after its inventors Fowler, Noll and Vo. For each character, it mixes the bits in with XOR, and then multiplies by a prime number. (The two long numbers were found by the inventors by trying out which ones mix best. You simply copy them.) The multiplication wraps around, which is defined for unsigned numbers.

A good hash function has three properties:

1. **The same key always gives the same number.** Otherwise, one would never find anything again.
2. **It is fast.**
3. **It mixes well.** Similar keys get completely different numbers. Look at `apple` and `apples`.

The sum of the letters from the beginning fails with the third one. All words with the same letters would get the same number. And a letter counts 26 at most. So with names of five letters, no sum is above 130, and most of the 1000 hooks would never be used.

## When two want the same place [Core]

There are more possible words than places. So it *must* happen that two different keys get the same place. This is called a **collision**. It happens much sooner than one thinks: with 365 places, 23 keys are enough for a chance of one half that two of them meet. (This is known as the birthday problem: among 23 people, it is more likely than not that two have the same birthday.)

The simplest solution: each place holds not one entry, but a *linked list* of entries. This is called **chaining**:

```layers alt="Four places. Place 0 is empty. Place 1 contains pear, then plum. Place 2 contains apple. Place 3 is empty."
place 0 | - | 
place 1 | pear | plum
place 2 | apple | 
place 3 | - | 
```

To find `plum`, one calculates place 1, and then walks through the short list there, comparing each key. So the comparison remains necessary. The hash only says *where* one has to look, and not whether the key is there.

```c file=table.h
#ifndef TABLE_H
#define TABLE_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* Text keys with int values. Begin with: struct table t = {0}; */
struct entry {
    char *key;
    int value;
    uint32_t hash;
    struct entry *next;
};

struct table {
    struct entry **places;      /* each one is the head of a list */
    size_t place_count;         /* 0 or a power of two */
    size_t count;               /* number of entries */
};

/* Creates the entry or changes its value. false if there is no memory. */
bool table_set(struct table *t, const char *key, int value);

/* The address of the value, or NULL. Valid until the entry is removed. */
int *table_get(const struct table *t, const char *key);

/* false if the key was not there */
bool table_remove(struct table *t, const char *key);

void table_free(struct table *t);

#endif
```

```c file=table.c part
#include "table.h"

#include <stdlib.h>
#include <string.h>

enum { FIRST_PLACES = 8 };

static uint32_t hash_text(const char *text)
{
    uint32_t hash = 2166136261U;

    for (; *text != '\0'; text++) {
        hash ^= (unsigned char)*text;
        hash *= 16777619U;
    }
    return hash;
}

/* The arrow to the entry with this key, or the arrow at the end of its list. */
static struct entry **find(const struct table *t, const char *key, uint32_t hash)
{
    struct entry **arrow = &t->places[hash % t->place_count];

    while (*arrow != NULL
           && ((*arrow)->hash != hash || strcmp((*arrow)->key, key) != 0)) {
        arrow = &(*arrow)->next;
    }
    return arrow;
}

/* Hangs all entries into an array of another size. */
static bool resize(struct table *t, size_t place_count)
{
    struct entry **places = calloc(place_count, sizeof *places);

    if (places == NULL) {
        return false;
    }
    for (size_t i = 0; i < t->place_count; i++) {
        struct entry *e = t->places[i];

        while (e != NULL) {
            struct entry *next = e->next;
            struct entry **head = &places[e->hash % place_count];

            e->next = *head;
            *head = e;
            e = next;
        }
    }
    free(t->places);
    t->places = places;
    t->place_count = place_count;
    return true;
}

bool table_set(struct table *t, const char *key, int value)
{
    if (t->count >= t->place_count
        && !resize(t, t->place_count == 0 ? FIRST_PLACES : t->place_count * 2)) {
        return false;
    }

    uint32_t hash = hash_text(key);
    struct entry **arrow = find(t, key, hash);

    if (*arrow != NULL) {
        (*arrow)->value = value;
        return true;
    }

    struct entry *e = malloc(sizeof *e);
    char *copy = malloc(strlen(key) + 1);

    if (e == NULL || copy == NULL) {
        free(e);
        free(copy);
        return false;
    }
    strcpy(copy, key);
    *e = (struct entry){.key = copy, .value = value, .hash = hash};
    *arrow = e;
    t->count++;
    return true;
}

int *table_get(const struct table *t, const char *key)
{
    if (t->place_count == 0) {
        return NULL;
    }

    struct entry *e = *find(t, key, hash_text(key));

    return e != NULL ? &e->value : NULL;
}

bool table_remove(struct table *t, const char *key)
{
    if (t->place_count == 0) {
        return false;
    }

    struct entry **arrow = find(t, key, hash_text(key));
    struct entry *gone = *arrow;

    if (gone == NULL) {
        return false;
    }
    *arrow = gone->next;
    free(gone->key);
    free(gone);
    t->count--;
    return true;
}

void table_free(struct table *t)
{
    for (size_t i = 0; i < t->place_count; i++) {
        struct entry *e = t->places[i];

        while (e != NULL) {
            struct entry *next = e->next;

            free(e->key);
            free(e);
            e = next;
        }
    }
    free(t->places);
    *t = (struct table){0};
}
```

```c file=use.c with="table.c" flags="-Wshadow -Wconversion"
#include <stdio.h>
#include "table.h"

int main(void)
{
    struct table ages = {0};

    if (!table_set(&ages, "Ada", 36) || !table_set(&ages, "Ben", 41)
        || !table_set(&ages, "Cleo", 29) || !table_set(&ages, "Ben", 42)) {
        table_free(&ages);
        return 1;
    }

    const int *ben = table_get(&ages, "Ben");
    const int *dan = table_get(&ages, "Dan");

    printf("Ben: %d\n", ben != NULL ? *ben : -1);
    printf("Dan: %s\n", dan != NULL ? "known" : "unknown");
    bool first_time = table_remove(&ages, "Ada");
    bool second_time = table_remove(&ages, "Ada");

    printf("removed: %d %d\n", first_time, second_time);
    printf("%zu entries\n", ages.count);
    table_free(&ages);
    return 0;
}
```

```output for=use.c
Ben: 42
Dan: unknown
removed: 1 0
2 entries
```

You know nearly everything in it. `find` walks with a pointer to the arrow, as in [Linked list](14-03-linked-list.md). So inserting, changing and removing can all use the same function.

Three decisions are worth a look:

- **The hash is stored in the entry.** So `strcmp` is only called if the whole 32 bits are equal. And when the table grows, no text has to be read again.
- **The table makes its own copy of the key.** The text of the caller might be in a buffer that is overwritten by the next line.
- **`table_get` returns an address.** `NULL` means "not there". With an `int` as the result, one would need a special value for that, and every `int` could be a real value.

::: mental-model The cloakroom with calculated hooks
The hash function calculates the hook from the name. If two coats belong to the same hook, both hang there, one over the other. Whoever fetches a coat goes straight to the right hook, and looks at the labels of the two or three coats that hang there.

If there are many more coats than hooks, each hook becomes a pile, and one searches again. Then the theatre needs more hooks. And all coats have to be hung up anew, because the calculation now has another result.

**Where this breaks down:** in a cloakroom, one can also stroll along the hooks and find a red coat. In a hash table, a search for anything other than the key is as slow as in an unsorted list.
:::

## The load factor [Core]

How long are the lists? This depends on the **load factor**: the number of entries divided by the number of places. With 1000 entries in 1000 places, it is 1. Then, each list has one entry on average. Some have two or three, and many places are empty.

This program puts 10,000 keys into tables of different sizes, and counts how many entries one has to look at on average in order to find a key:

```c file=load.c flags="-Wshadow -Wconversion"
#include <stdint.h>
#include <stdio.h>
#include <string.h>

enum { KEYS = 10000, MOST_PLACES = 65536 };

static uint32_t hash_text(const char *text)
{
    uint32_t hash = 2166136261U;

    for (; *text != '\0'; text++) {
        hash ^= (unsigned char)*text;
        hash *= 16777619U;
    }
    return hash;
}

int main(void)
{
    static int length[MOST_PLACES];

    for (uint32_t places = 64; places <= MOST_PLACES; places *= 4) {
        long steps = 0;
        int longest = 0;

        memset(length, 0, sizeof length);
        for (int i = 0; i < KEYS; i++) {
            char key[20] = "";

            snprintf(key, sizeof key, "customer%d", i);

            uint32_t place = hash_text(key) % places;

            length[place]++;
            /* it is hung in at the end of its list, so to find it later,
               one has to look at all entries up to it */
            steps += length[place];
            if (length[place] > longest) {
                longest = length[place];
            }
        }
        printf("%5u places, load %6.2f: %5.1f steps, longest list %d\n",
               (unsigned int)places, (double)KEYS / places, (double)steps / KEYS, longest);
    }
    return 0;
}
```

```output for=load.c
   64 places, load 156.25:  78.7 steps, longest list 166
  256 places, load  39.06:  21.3 steps, longest list 59
 1024 places, load   9.77:   6.0 steps, longest list 19
 4096 places, load   2.44:   2.2 steps, longest list 9
16384 places, load   0.61:   1.3 steps, longest list 4
65536 places, load   0.15:   1.1 steps, longest list 2
```

With 64 places, one looks at about 80 entries for each search. With 16,384 places, it is a little more than one. Even more places bring hardly anything, but cost memory.

So the rule: **if the load factor reaches a limit, double the number of places.** Our table does that at 1, at the beginning of `table_set`. Each entry then has to be hung in again, because `hash % 16` is something else than `hash % 8`. That is what `resize` does. This is expensive, O(n), but as with the dynamic array, it happens more and more rarely. So inserting is amortised O(1).

| Operation | On average | Worst case |
|---|---|---|
| find, insert, remove | O(1) | O(n), if all keys land in the same place |
| walk through all entries | O(n + places) | the same |
| find the smallest key, or all in sorted order | O(n) or more | the same: the table knows no order |

```quiz
Q: A table with 8 places grows to 16. `hash` of a key is 27. Where was the entry, and where is it now?
- [ ] 3, and it stays at 3 :: 27 % 16 is not 3.
- [x] first 3, then 11 :: Yes. 27 % 8 is 3, and 27 % 16 is 11.
- [ ] 27, both times :: There are not so many places.
why: The place depends on the number of places. So after growing, every entry must be hung in anew.
```

::: bug-story A small request that keeps a server busy
At the end of December 2011, Alexander Klink and Julian Wälde gave a talk at a congress of hackers in Berlin. It was about web servers. If you fill in a form on a website, the browser sends pairs, `name=Ada&city=Paris`. The server puts these pairs into a hash table, before the actual program sees them. This was so in PHP, Java, Python, Ruby and many others.

The hash functions of these languages were known, and they were not secret. So one can calculate in advance many thousands of names that *all have the same hash*. An attacker sends a form with these names. All of them land in the same place, so in a single long list. Before each insertion, the server has to walk through this list, to see whether the name is already there. For the hundredth name, these are 100 steps, for the thousandth 1000. As with comparing each with each, this is O(n²) altogether. One single request that is not even large could keep a processor busy for a long time.

The makers repaired it in the following weeks. Many languages now begin the calculation with a random number, a **seed**, in place of a fixed one such as our 2166136261. It is a different one each time the program starts. So the same names get other hashes each time, and nobody outside can calculate in advance which ones will collide.

The interesting point: every textbook says "O(1) on average". But an attacker does not send average data.
:::

## What a hash table cannot do [Core]

It has no order. If you walk through all entries, they come out in a mixed-up order, and after growing, in yet another one. Nobody may rely on it. If you need them sorted, collect them in an array and call `qsort`. If you need this all the time, or questions such as "all names from K to M", take a tree. This is the next chapter.

```flow alt="Fewer than about 20 entries? If yes, take an array and look at each one. If no: are you looking for exact keys? If yes, a hash table. If no: is it about an order or a range? If yes, a sorted array or a tree. If no, one has to look at every entry."
Fewer than about 20 entries? -yes-> An array, and look at each one [good]
Fewer than about 20 entries? -no-> Are you looking for exact keys? -yes-> Hash table [good]
Are you looking for exact keys? -no-> Is it about an order or a range? -yes-> Sorted array, or a tree [good]
Is it about an order or a range? -no-> Look at every entry
```

With few entries, a hash table is not worth it. To look at 10 entries in an array is as fast as calculating a hash.

::: in-firmware Tables that never change
A device knows a fixed set of commands: `status`, `reset`, `set`. With ten commands, a loop with `strcmp` is good enough. With hundreds, there is something better than a table that grows at run time: a table that was calculated *before* compiling. Since all keys are known, one can look for a hash function that has no collision at all. This is called a **perfect hash**. The program `gperf` finds such a function and writes the C source text for it. The result is `const`, stays in flash, and each search needs exactly one comparison.
:::

## Mistakes everyone makes [Core]

::: mistake Comparing addresses in place of texts
```c
if (e->key == key) {            /* BROKEN - do not copy */
```

**What you see:** suppose that a table stores only the address of the key. In a test with literals, `set("Ada")` and `get("Ada")`, it works. With words from the input, nothing is ever found.

**Why:** `==` compares addresses. The compiler stored the two equal literals only once, so in the test, the addresses happened to be equal.

**How to avoid it:** `strcmp(e->key, key) == 0`. And one test in which the key comes from an array and not from a literal.
:::

::: mistake Storing the address of a buffer as the key
```c
while (scanf("%30s", word) == 1) {
    table_set(&t, word, 1);     /* BROKEN if the table stores only the address */
}
```

**What you see:** at the end, all entries have the same key: the last word.

**Why:** all entries point to the same array `word`.

**How to avoid it:** the table makes a copy. Or the documentation says clearly that the text must live as long as the entry.
:::

Some shorter ones:

- **`int` as the type of the hash.** An overflow is undefined, and `%` can give a negative place. Always unsigned.
- **`char` without a cast.** `hash ^= *text` gives other numbers for "é" on a PC than on an Arm chip, because the sign of `char` differs. That is why there is `(unsigned char)`.
- **Changing a key that is in the table.** Then the entry is in the wrong place, and is never found again. Remove it, and insert it anew.
- **Using the hash for passwords.** FNV was not made for that. For security, there are other functions, such as SHA-256, and for passwords special ones.
- **Hashing a structure as raw bytes.** The padding bytes between the members contain random values. So two equal structures can get different hashes. Hash each member separately.

::: tip Look at the longest list
Write a function for tests that returns the length of the longest list. With a good hash function and a load of 1, it is small, usually below 10. If it is 500, your hash function does not mix. This takes five lines, and finds a mistake that otherwise only shows as "somehow slow".
:::

::: wondering
**Why a power of two for the number of places?** Then `%` is a fast mask, and doubling is easy. The price: only the lowest bits count, so the hash function must mix well there. Others take prime numbers, and are then less dependent on the function.

**Which hash function should I take?** For small programs and trusted data, FNV-1a is good enough and has five lines. For data from strangers, take one with a secret seed, for example SipHash.

**How do I use a number as a key?** Not simply `number % places`: customer numbers such as 1000, 2000, 3000 would all collide. Mix it first, for example by hashing its bytes.
:::

## Without lists: open addressing [Deeper]

There is a second way of dealing with collisions. All entries lie directly in the array. If the place is taken, one goes on to the next one, until there is a free one. This is called **open addressing** with *linear probing*. It needs no `malloc` for each entry, and is good for the cache, because neighbouring places are fetched together.

```c file=probing.c flags="-Wshadow -Wconversion"
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

enum { PLACES = 8 };

/* A bad hash function on purpose, so that there are collisions. */
static size_t hash_text(const char *text)
{
    return (unsigned char)text[0];
}

static const char *places[PLACES];

static bool insert(const char *key)
{
    for (size_t i = 0; i < PLACES; i++) {
        size_t place = (hash_text(key) + i) % PLACES;

        if (places[place] == NULL) {
            places[place] = key;
            return true;
        }
        if (strcmp(places[place], key) == 0) {
            return true;                /* already there */
        }
    }
    return false;                       /* full */
}

int main(void)
{
    const char *const words[] = {"ant", "bee", "ape", "auk"};

    for (int i = 0; i < 4; i++) {
        insert(words[i]);
    }
    for (int i = 0; i < PLACES; i++) {
        printf("%d: %s\n", i, places[i] != NULL ? places[i] : "-");
    }
    return 0;
}
```

```output for=probing.c
0: -
1: ant
2: bee
3: ape
4: auk
5: -
6: -
7: -
```

`a` has the code 97, and 97 % 8 is 1. `ape` also wants to go to place 1, but `ant` is there. Place 2 belongs to `bee`. So it lands in place 3, and `auk` in place 4. When searching, one follows the same way, and stops at the first *empty* place.

Two things are different from the lists:

- **The load factor must stay well below 1**, usually below 0.7. Otherwise, there are long rows of occupied places, and the searches become slow. If the table is completely full, a search for a missing key would never find an empty place.
- **One must not simply empty a place.** If `bee` were removed, place 2 would be empty, and a search for `ape` would stop there. So one puts a special mark there, "here was something" (a *tombstone*): searches go on past it, and new entries may use it.

Many modern tables, among them those of Python and Rust, use open addressing with some refinements.

## The exact numbers [Expert]

- How long are the lists with a function that mixes well? With the load factor 1, 37 percent of the places are empty, 37 percent have one entry, 18 percent two, and only 2 percent more than three. (Statistics calls this a *Poisson distribution*.)
- With linear probing, a successful search needs about (1 + 1/(1 - load)) / 2 steps. For a load of 0.5, this is 1.5, and for 0.9 already 5.5.
- Growing all at once makes a long pause. Redis, a well-known database, therefore keeps the old and the new table for a while, and moves a few entries from the old one to the new one with each access.
- POSIX has `hsearch`, a hash table with a fixed size, and only one for each program. It is hardly ever used.

## Exercises [Core]

Save your answers in `my-work/14-07/`, and check them from there with
`python3 ../../tools/try.py 14-07 1`.

::: exercise 1 Predict, then mix better
This program uses the sum of the letters as the hash. What does it print?

```c file=ex1-start.c
#include <stdio.h>

static unsigned int hash_text(const char *text)
{
    unsigned int hash = 0;

    for (; *text != '\0'; text++) {
        hash += (unsigned int)(*text - 'a') + 1;
    }
    return hash;
}

int main(void)
{
    printf("%u ", hash_text("abc") % 8);
    printf("%u ", hash_text("cab") % 8);
    printf("%u\n", hash_text("bad") % 8);
    return 0;
}
```

```output for=ex1-start.c predict
6 6 7
```

Change one line so that the order of the letters matters: before each addition, multiply the hash by 31. Then it prints `2 4 5`. Save it as `ex1.c`.

::: hint
a = 1, b = 2, c = 3, d = 4.
:::

::: solution
```c file=ex1.c flags="-Wshadow -Wconversion"
#include <stdio.h>

static unsigned int hash_text(const char *text)
{
    unsigned int hash = 0;

    for (; *text != '\0'; text++) {
        hash = hash * 31 + (unsigned int)(*text - 'a') + 1;
    }
    return hash;
}

int main(void)
{
    printf("%u ", hash_text("abc") % 8);
    printf("%u ", hash_text("cab") % 8);
    printf("%u\n", hash_text("bad") % 8);
    return 0;
}
```

```output for=ex1.c
2 4 5
```

`abc` is now (1 · 31 + 2) · 31 + 3 = 1026, and 1026 % 8 is 2. The language Java calculates the hash of its texts in this way, with the codes of the characters.
:::
:::

::: exercise 2 Complete the search
A small table with fixed places and chaining is given. Complete `find`: it returns the entry with the key, or `NULL`. It also counts in `*steps` how many entries it has looked at. Save it as `ex2.c`.

```c file=ex2-starter.c starter
#include <stdio.h>
#include <string.h>

enum { PLACES = 4 };

struct entry {
    const char *key;
    int value;
    struct entry *next;
};

static struct entry *places[PLACES];

static size_t place_of(const char *key)
{
    return strlen(key) % PLACES;            /* bad, but easy to follow */
}

static void insert(struct entry *e)
{
    size_t place = place_of(e->key);

    e->next = places[place];
    places[place] = e;
}

static const struct entry *find(const char *key, int *steps)
{
    /* your code here */
    (void)key;
    (void)steps;
    return NULL;
}

int main(void)
{
    static struct entry entries[] = {
        {"iron", 26, NULL}, {"gold", 79, NULL}, {"zinc", 30, NULL}, {"tin", 50, NULL},
    };
    const char *const wanted[] = {"iron", "zinc", "tin", "lead", "mercury"};

    for (int i = 0; i < 4; i++) {
        insert(&entries[i]);
    }
    for (int i = 0; i < 5; i++) {
        int steps = 0;
        const struct entry *e = find(wanted[i], &steps);

        printf("%s: %d after %d steps\n", wanted[i], e != NULL ? e->value : 0, steps);
    }
    return 0;
}
```

It should print

```
iron: 26 after 3 steps
zinc: 30 after 1 steps
tin: 50 after 1 steps
lead: 0 after 3 steps
mercury: 0 after 1 steps
```

::: hint
First the place, then the usual loop through a list. Count each entry whose key you compare.
:::

::: solution
```c file=ex2.c flags="-Wshadow -Wconversion"
#include <stdio.h>
#include <string.h>

enum { PLACES = 4 };

struct entry {
    const char *key;
    int value;
    struct entry *next;
};

static struct entry *places[PLACES];

static size_t place_of(const char *key)
{
    return strlen(key) % PLACES;            /* bad, but easy to follow */
}

static void insert(struct entry *e)
{
    size_t place = place_of(e->key);

    e->next = places[place];
    places[place] = e;
}

static const struct entry *find(const char *key, int *steps)
{
    for (const struct entry *e = places[place_of(key)]; e != NULL; e = e->next) {
        (*steps)++;
        if (strcmp(e->key, key) == 0) {
            return e;
        }
    }
    return NULL;
}

int main(void)
{
    static struct entry entries[] = {
        {"iron", 26, NULL}, {"gold", 79, NULL}, {"zinc", 30, NULL}, {"tin", 50, NULL},
    };
    const char *const wanted[] = {"iron", "zinc", "tin", "lead", "mercury"};

    for (int i = 0; i < 4; i++) {
        insert(&entries[i]);
    }
    for (int i = 0; i < 5; i++) {
        int steps = 0;
        const struct entry *e = find(wanted[i], &steps);

        printf("%s: %d after %d steps\n", wanted[i], e != NULL ? e->value : 0, steps);
    }
    return 0;
}
```

```output for=ex2.c
iron: 26 after 3 steps
zinc: 30 after 1 steps
tin: 50 after 1 steps
lead: 0 after 3 steps
mercury: 0 after 1 steps
```

Three words have four letters, so they share place 0. `lead` belongs there as well, so all three have to be looked at until it is certain that it is missing. `mercury` has seven letters, like the 3 of `tin`: 7 % 4 is 3.
:::
:::

::: exercise 3 Lost after growing
After the table has grown, some entries cannot be found any more. The program should print `missing: 0`. Repair `grow`. Save it as `ex3.c`.

```c file=ex3-starter.c starter
#include <stdio.h>
#include <stdlib.h>

struct entry {
    unsigned int key;
    struct entry *next;
};

static struct entry **places;
static unsigned int place_count = 4;

static void insert(struct entry *e)
{
    struct entry **head = &places[e->key % place_count];

    e->next = *head;
    *head = e;
}

static int grow(void)
{
    struct entry **bigger = calloc(place_count * 2, sizeof *bigger);

    if (bigger == NULL) {
        return 0;
    }
    for (unsigned int i = 0; i < place_count; i++) {
        bigger[i] = places[i];
    }
    free(places);
    places = bigger;
    place_count *= 2;
    return 1;
}

static int is_there(unsigned int key)
{
    for (const struct entry *e = places[key % place_count]; e != NULL; e = e->next) {
        if (e->key == key) {
            return 1;
        }
    }
    return 0;
}

int main(void)
{
    static struct entry entries[16];
    int missing = 0;

    places = calloc(place_count, sizeof *places);
    if (places == NULL) {
        return 1;
    }
    for (unsigned int i = 0; i < 16; i++) {
        entries[i].key = i * 3;
        insert(&entries[i]);
    }
    if (!grow()) {
        free(places);
        return 1;
    }
    for (unsigned int i = 0; i < 16; i++) {
        missing += !is_there(i * 3);
    }
    printf("missing: %d\n", missing);
    free(places);
    return 0;
}
```

::: hint
Key 6 was in place 2, because 6 % 4 is 2. Where does `is_there` look for it now?
:::

::: hint
Every single entry has to be hung in again. If you set `places` and `place_count` first, `insert` can do this for you. But remember the old ones.
:::

::: solution
```c file=ex3.c flags="-Wshadow -Wconversion"
#include <stdio.h>
#include <stdlib.h>

struct entry {
    unsigned int key;
    struct entry *next;
};

static struct entry **places;
static unsigned int place_count = 4;

static void insert(struct entry *e)
{
    struct entry **head = &places[e->key % place_count];

    e->next = *head;
    *head = e;
}

static int grow(void)
{
    struct entry **old = places;
    unsigned int old_count = place_count;
    struct entry **bigger = calloc(place_count * 2, sizeof *bigger);

    if (bigger == NULL) {
        return 0;
    }
    places = bigger;
    place_count *= 2;
    for (unsigned int i = 0; i < old_count; i++) {
        struct entry *e = old[i];

        while (e != NULL) {
            struct entry *next = e->next;

            insert(e);
            e = next;
        }
    }
    free(old);
    return 1;
}

static int is_there(unsigned int key)
{
    for (const struct entry *e = places[key % place_count]; e != NULL; e = e->next) {
        if (e->key == key) {
            return 1;
        }
    }
    return 0;
}

int main(void)
{
    static struct entry entries[16];
    int missing = 0;

    places = calloc(place_count, sizeof *places);
    if (places == NULL) {
        return 1;
    }
    for (unsigned int i = 0; i < 16; i++) {
        entries[i].key = i * 3;
        insert(&entries[i]);
    }
    if (!grow()) {
        free(places);
        return 1;
    }
    for (unsigned int i = 0; i < 16; i++) {
        missing += !is_there(i * 3);
    }
    printf("missing: %d\n", missing);
    free(places);
    return 0;
}
```

```output for=ex3.c
missing: 0
```

`next` must be remembered before `insert`, because `insert` changes `e->next`. About half of the entries stay at their old place, and the others move by exactly the old number of places.
:::
:::

::: exercise 4 From an empty file
Write `ex4.c`, which counts words, now with a hash table. It reads words from the input (at most 30 characters each, separated by spaces or new lines), and at the end, it prints the words that occur more than once: the most frequent ones first, and with equal numbers in alphabetical order. For the input

```
the cat and the dog and the bird saw a cat
```

it prints

```
3 the
2 and
2 cat
```

If there is no word like this, it prints `no word twice`. You may use `table.c` and `table.h` from `code/14-07-hash-table/`. Then put all files into the folder `ex4`. The members of the table are open, so you may walk through `t.places` and the lists yourself. Or write a small table of your own.

::: hint
Counting needs only one search for each word: `int *n = table_get(&t, word);`. If it is not `NULL`, `(*n)++`.
:::

::: hint
For sorting, collect the addresses of the entries in an array, and hand it to `qsort`.
:::

::: solution
```c file=ex4.c with="table.c" flags="-Wshadow -Wconversion" input="the cat and the dog and the bird saw a cat\n"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "table.h"

static int compare(const void *a, const void *b)
{
    const struct entry *x = *(const struct entry *const *)a;
    const struct entry *y = *(const struct entry *const *)b;

    if (x->value != y->value) {
        return x->value > y->value ? -1 : 1;
    }
    return strcmp(x->key, y->key);
}

static bool count_words(struct table *t)
{
    char word[31] = "";

    while (scanf("%30s", word) == 1) {
        int *times = table_get(t, word);

        if (times != NULL) {
            (*times)++;
        } else if (!table_set(t, word, 1)) {
            return false;
        }
    }
    return true;
}

static bool print_frequent(const struct table *t)
{
    const struct entry **found = malloc((t->count + 1) * sizeof *found);
    size_t n = 0;

    if (found == NULL) {
        return false;
    }
    for (size_t i = 0; i < t->place_count; i++) {
        for (const struct entry *e = t->places[i]; e != NULL; e = e->next) {
            if (e->value > 1) {
                found[n++] = e;
            }
        }
    }
    qsort(found, n, sizeof found[0], compare);
    for (size_t i = 0; i < n; i++) {
        printf("%d %s\n", found[i]->value, found[i]->key);
    }
    if (n == 0) {
        printf("no word twice\n");
    }
    free(found);
    return true;
}

int main(void)
{
    struct table t = {0};
    bool ok = count_words(&t) && print_frequent(&t);

    table_free(&t);
    return ok ? 0 : 1;
}
```

```output for=ex4.c
the cat and the dog and the bird saw a cat
3 the
2 and
2 cat
```

```output for=ex4.c input="one two three\n"
one two three
no word twice
```

In [Linked list](14-03-linked-list.md), each word had to walk through half of the list. Now it is one calculation and one or two comparisons, for ten words as for ten million.
:::
:::

::: challenge 5 A table without malloc
For a small device, write a telephone book with a fixed size, with open addressing and linear probing. `ex5.c` has 16 places. A name has at most 10 characters, and a number is a text with at most 10 characters. For the place, use FNV-1a. The commands:

| Command | Prints |
|---|---|
| `set NAME NUMBER` | nothing, or `full` if there is no free place for a new name |
| `get NAME` | the number, or `unknown` |
| `del NAME` | nothing, or `unknown` |

Removing leaves a tombstone. A new entry may use the place of a tombstone. But first search on up to an empty place: the name could already be there, behind the tombstone. For the input

```
set ada 123
set ben 456
get ada
del ada
get ada
set ada 789
get ada
get ben
```

it prints `123`, `unknown`, `789`, `456`.

::: hint
Each place has a state: `EMPTY`, `USED` or `GONE`. A search goes on past `GONE`, and stops at `EMPTY`, or after 16 steps.
:::

::: hint
One function can serve all three commands: it returns the place of the name, or -1. And it remembers the first place that would be free for a new entry.
:::

::: solution
```c file=ex5.c flags="-Wshadow -Wconversion" input="set ada 123\nset ben 456\nget ada\ndel ada\nget ada\nset ada 789\nget ada\nget ben\n"
#include <stdint.h>
#include <stdio.h>
#include <string.h>

enum { PLACES = 16, LENGTH = 11 };

enum state { EMPTY, USED, GONE };

struct place {
    enum state state;
    char name[LENGTH];
    char number[LENGTH];
};

static struct place book[PLACES];

static uint32_t hash_text(const char *text)
{
    uint32_t hash = 2166136261U;

    for (; *text != '\0'; text++) {
        hash ^= (unsigned char)*text;
        hash *= 16777619U;
    }
    return hash;
}

/* The place of the name, or -1. *room is the first place for a new entry, or -1. */
static int find(const char *name, int *room)
{
    uint32_t hash = hash_text(name);

    *room = -1;
    for (uint32_t i = 0; i < PLACES; i++) {
        int here = (int)((hash + i) % PLACES);

        if (book[here].state == USED) {
            if (strcmp(book[here].name, name) == 0) {
                return here;
            }
            continue;
        }
        if (*room < 0) {
            *room = here;
        }
        if (book[here].state == EMPTY) {
            break;
        }
    }
    return -1;
}

int main(void)
{
    char command[4] = "";
    char name[LENGTH] = "";
    char number[LENGTH] = "";

    while (scanf("%3s %10s", command, name) == 2) {
        int room = -1;
        int here = find(name, &room);

        if (strcmp(command, "set") == 0) {
            if (scanf("%10s", number) != 1) {
                break;
            }
            if (here < 0) {
                here = room;
            }
            if (here < 0) {
                printf("full\n");
                continue;
            }
            book[here].state = USED;
            strcpy(book[here].name, name);
            strcpy(book[here].number, number);
        } else if (here < 0) {
            printf("unknown\n");
        } else if (strcmp(command, "get") == 0) {
            printf("%s\n", book[here].number);
        } else if (strcmp(command, "del") == 0) {
            book[here].state = GONE;
        }
    }
    return 0;
}
```

```output for=ex5.c
set ada 123
set ben 456
get ada
123
del ada
get ada
unknown
set ada 789
get ada
789
get ben
456
```

```output for=ex5.c input="set a 1\nset b 2\nset c 3\nset d 4\nset e 5\nset f 6\nset g 7\nset h 8\nset i 9\nset j 10\nset k 11\nset l 12\nset m 13\nset n 14\nset o 15\nset p 16\nset q 17\ndel c\nset q 17\nget q\nget p\nget c\n"
set a 1
set b 2
set c 3
set d 4
set e 5
set f 6
set g 7
set h 8
set i 9
set j 10
set k 11
set l 12
set m 13
set n 14
set o 15
set p 16
set q 17
full
del c
set q 17
get q
17
get p
16
get c
unknown
```

In the second test, the table is completely full. Then there is no empty place any more, and only the limit of 16 steps ends the search. Such a table still works, but each search for an unknown name looks at all places. That is why the load factor should stay below 0.7.
:::
:::

## Quiz [Core]

```quiz
Q: Why must the key be compared, although the hash was already equal?
- [ ] because the hash function sometimes makes mistakes :: The same key always gives the same number.
- [x] because different keys can have the same hash :: Yes. The hash only narrows down where to look.
- [ ] because the table could have grown in the meantime :: Then the place is calculated anew anyway.
why: There are more texts than 32-bit numbers.

Q: What is the load factor?
- [x] entries divided by places :: Yes. It says how long the lists are on average.
- [ ] the length of the longest list :: This depends on it, but it is something else.
- [ ] the time for one search :: This has something to do with it, too, but the factor is a simple ratio.
why: If it becomes too large, the table has to grow.

Q: You want to print all customers sorted by name, every minute. What fits?
- [ ] a hash table, it is the fastest one :: Its entries are in no useful order.
- [x] something that keeps an order, such as a sorted array or a tree :: Yes. Then one only has to walk through it.
- [ ] a stack :: This gives the opposite order of insertion.
why: A hash table answers exactly one question quickly: "what belongs to this key?"

Q: Finding is O(1) "on average". When does it become O(n)?
- [ ] when the table is empty :: Then it is over at once.
- [ ] after every growing :: Then the lists are even shorter.
- [x] when nearly all keys land in the same place :: Yes. By a bad function, or because somebody has chosen the keys on purpose.
why: Then the table is one single linked list.

Q: In a table with open addressing, you simply empty the place of a removed entry. What can happen?
- [x] Other entries are not found any more :: Yes. A search stops at the empty place, although the wanted entry stands behind it.
- [ ] The memory is lost :: It belongs to the array.
- [ ] nothing :: Only if nobody had to give way because of this entry.
why: That is why one leaves a tombstone.
```

## Summary [Core]

::: summary
- A hash function calculates a number from the key, and from this the place. So nobody has to search.
- Collisions are normal. With chaining, each place holds a list. With open addressing, one goes on to the next free place.
- If the load factor becomes too large, double the places, and hang in all entries anew.
- Finding, inserting and removing are O(1) on average, and O(n) in the worst case.
- A hash table has no order. For few entries, an array is enough.

| To do this | Write this |
|---|---|
| hash of a text (FNV-1a) | `h = 2166136261U; for each: h ^= (unsigned char)c; h *= 16777619U;` |
| the place | `hash % place_count` |
| compare | first the stored hash, then `strcmp` |
| grow | if `count >= place_count` (chaining), or above 0.7 (open addressing) |
| count something | `n = table_get(...); if (n) (*n)++; else table_set(..., 1);` |
:::

A hash table is fast because it mixes everything up. The next way of storing does the opposite: it keeps everything in order, and still needs only 20 steps for a million entries. For this, it branches out, like a tree.
