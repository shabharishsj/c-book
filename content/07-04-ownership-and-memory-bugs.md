# Ownership and memory bugs

Is there a mistake in this program? It prints exactly what it should:

```c file=leak.c broken
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

char *copy_of(const char *text)
{
    char *copy = malloc(strlen(text) + 1);

    if (copy != NULL) {
        strcpy(copy, text);
    }
    return copy;
}

int main(void)
{
    char *name = copy_of("Ada");

    name = copy_of("Grace");
    printf("%s\n", name == NULL ? "?" : name);
    free(name);
    return 0;
}
```

```output for=leak.c
Grace
```

The compiler is silent, and the result is right. There is even a `free`. And yet, four bytes have been lost. When `name` got its second value, the address of "Ada" disappeared:

```memory-diagram title="Two texts on the heap, and only one pointer"
# After the first call: name leads to Ada
[main]
name | 1000 | 5000 -> heap.first
[heap]
first | 5000 | "Ada"
# After the second call: name leads to Grace. Nothing leads to Ada
[main]
name | 1000 | 5032 -> heap.second
[heap]
first | 5000 | "Ada"
second | 5032 | "Grace"
```

Nobody can give this memory back any more.

Four bytes do not matter. But if this line stands in a server and runs a thousand times per second, it is 4000 bytes per second, and about 350 megabytes a day.

Mistakes with memory have one thing in common: they do not show in the place where they happen. That is why you learn two things in this chapter: a simple question that prevents most of them, and tools that find the rest.

::: goals
- Say for each piece of memory who owns it
- Recognise the four classic mistakes with the heap
- Read a report from Valgrind
- Give everything back in a function with many ways out
:::

## Who is the owner? [Core]

For each piece from the heap, somebody has to call `free`, exactly once. This somebody is called the **owner**. C has no word for it and does not check it. It is an agreement between people. But if you decide it for every pointer, most of the mistakes do not arise in the first place.

There are three possibilities for what a function does with a pointer:

| The function ... | Name | Who frees afterwards? | Example |
|---|---|---|---|
| only looks at it, or fills it | **borrows** | the caller, as before | `strlen(s)`, `print_list(list, n)` |
| creates something and hands it back | **gives away** | now the caller | `copy_of(text)` |
| takes it over for good | **takes** | no longer the caller | `free(p)`, a list that stores the address |

Nearly all functions borrow. That is the normal case, and you do not have to mention it. The other two belong into the comment:

```c
/* Hands back a new text. The caller must free it. */
char *copy_of(const char *text);

/* Stores word in the list and will free it one day.
   The caller must not use or free it afterwards. */
void list_take(char *word);
```

A `const` helps as well: a function with the parameter `const char *text` promises not to change the text, so nobody expects that it frees it. So `const` nearly always means "only borrowed".

::: mental-model The library book
A piece of memory is like a book, and `free` means throwing it away. Whoever has only borrowed a book must not throw it away. The owner may, but only once. If you give a book away, you have to say that it is a present. Otherwise, the other person thinks that it is borrowed, and in the end nobody feels responsible for it.

**Where this breaks down:** a book can be in only one place. A pointer can be copied as often as you like, and all the copies look the same. From the outside, you do not see which one is the owner.
:::

## The four classic mistakes [Core]

**1. The leak.** Nobody frees, and the last address is lost. The program needs more and more memory. You have seen it at the beginning.

**2. Use after free.** Somebody still uses the memory although it has been given back:

```c file=after-free.c broken
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(void)
{
    char *message = malloc(20);

    if (message == NULL) {
        return 1;
    }
    strcpy(message, "important");
    free(message);

    char *other = malloc(20);

    if (other != NULL) {
        strcpy(other, "nonsense");
    }
    printf("%s\n", message);
    free(other);
    return 0;
}
```

```output for=after-free.c tool=compiler
after-free.c: In function ‘main’:
after-free.c:20:5: warning: pointer ‘message’ used after ‘free’ [-Wuse-after-free]
   20 |     printf("%s\n", message);
      |     ^~~~~~~~~~~~~~~~~~~~~~~
after-free.c:13:5: note: call to ‘free’ here
   13 |     free(message);
      |     ^~~~~~~~~~~~~
```

```output for=after-free.c tool=sanitizer match="heap-use-after-free" lines=2-3
[...]
==150788==ERROR: AddressSanitizer: heap-use-after-free on address 0x703682be0040 at pc 0x740684878b32 bp 0x7fff66ef9ea0 sp 0x7fff66ef9658
READ of size 2 at 0x703682be0040 thread T0
[...]
```

GCC sees it in this short program. If the `free` stands in another function, GCC often says nothing. (In the report of the sanitizer, only the name of the mistake, `heap-use-after-free`, and the lines of your program further down are important. The long numbers are addresses inside the processor.) And what would happen without any tool? Very often, the heap gives the second request the same place that has just become free. Then `message` suddenly says "nonsense". The message has changed, without anybody writing to it. Such effects can keep you busy for days.

**3. Double free.** The same piece is given back twice:

```c file=double-free.c broken exit=SIGABRT
#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    int *a = malloc(4 * sizeof *a);
    int *b = a;

    printf("start\n");
    free(a);
    free(b);
    return 0;
}
```

```output for=double-free.c tool=compiler
double-free.c: In function ‘main’:
double-free.c:11:5: warning: pointer ‘b’ used after ‘free’ [-Wuse-after-free]
   11 |     free(b);
      |     ^~~~~~~
double-free.c:10:5: note: call to ‘free’ here
   10 |     free(a);
      |     ^~~~~~~
```

```output for=double-free.c exit=SIGABRT
start
free(): double free detected in tcache 2
```

GCC says "used after free" here as well, since handing a dead address to `free` is also a way of using it.

Why is it so bad? Between the two calls, another part of the program could have called `malloc` and got the same place. Then the second `free` would give back *its* piece, while it is still in use. The C library of Linux (glibc) notices simple cases and stops the program. (`tcache` is the name of one of its internal lists.) You cannot rely on it.

**4. Beyond the edge.** Somebody writes in front of or behind the piece, for example one byte too many because the end mark was forgotten. (You have seen the report of the sanitizer for it, `heap-buffer-overflow`, in [Dynamic memory](07-02-dynamic-memory.md).) Directly next to your piece, the heap writes down what it needs for its work, such as the size. These notes are destroyed. The crash comes later, mostly in a `malloc` or `free` that has nothing to do with it.

This is a rule worth remembering: **if a program crashes inside `malloc` or `free`, the mistake was mostly made earlier, in another place.** The heap was damaged before, or the piece had already been freed.

```flow alt="A piece of memory in four questions. Has it been freed? Then using it is a use after free, and freeing it is a double free. Is the access inside its size? If not, it is beyond the edge. Does anybody still have its address? If not, it is a leak."
Has the piece already been freed? -yes-> Using it is a *use after free*. Freeing it again is a *double free* [bad]
Has the piece already been freed? -no-> Do you stay inside of its size? -no-> *Beyond the edge*: you destroy something else [bad]
Do you stay inside of its size? -yes-> Does a pointer still lead to it? -no-> A *leak*: nobody can free it any more [bad]
Does a pointer still lead to it? -yes-> All is well, if the owner frees it at the end [good]
```

```quiz
Q: A program crashes in the line `free(list);`, and `list` has a correct address. What is most likely?
- [ ] `free` has a bug :: This function is used billions of times every day.
- [x] The program wrote beyond the edge of some piece before, or has already freed it once :: Yes. The notes of the heap were damaged, and `free` is the first one to stumble over it.
- [ ] There is not enough memory for `free` :: `free` needs none.
why: The place of the crash and the place of the mistake lie far apart here. So take a tool.
```

## Reading a Valgrind report [Core]

Valgrind runs your program in a simulated processor and keeps a record of every single byte. It needs no special compiling, but with `-g`, it can name lines. It makes the program 10 to 50 times slower.

```console match="definitely lost: 4 bytes in 1 blocks"
$ gcc -std=c17 -g leak.c -o leak
$ valgrind --leak-check=full ./leak
==150923== Memcheck, a memory error detector
==150923== Copyright (C) 2002-2024, and GNU GPL'd, by Julian Seward et al.
==150923== Using Valgrind-3.26.0 and LibVEX; rerun with -h for copyright info
==150923== Command: ./leak
==150923== 
Grace
==150923== 
==150923== HEAP SUMMARY:
==150923==     in use at exit: 4 bytes in 1 blocks
==150923==   total heap usage: 3 allocs, 2 frees, 1,034 bytes allocated
==150923== 
==150923== 4 bytes in 1 blocks are definitely lost in loss record 1 of 1
==150923==    at 0x4850858: malloc (vg_replace_malloc.c:447)
==150923==    by 0x40011F0: copy_of (leak.c:7)
==150923==    by 0x400122F: main (leak.c:17)
==150923== 
==150923== LEAK SUMMARY:
==150923==    definitely lost: 4 bytes in 1 blocks
==150923==    indirectly lost: 0 bytes in 0 blocks
==150923==      possibly lost: 0 bytes in 0 blocks
==150923==    still reachable: 0 bytes in 0 blocks
==150923==         suppressed: 0 bytes in 0 blocks
==150923== 
==150923== For lists of detected and suppressed errors, rerun with: -s
==150923== ERROR SUMMARY: 1 errors from 1 contexts (suppressed: 0 from 0)
```

There is a lot of text here, but you need only three places. Read it from the bottom upwards. (A *block* is what we call a piece.)

1. **`ERROR SUMMARY: 1 errors`**: is there anything at all? 0 is the goal. (Leaks are counted here only with `--leak-check=full`. So do not forget this option.)
2. **`definitely lost: 4 bytes in 1 blocks`**: a real leak. This is what you have to repair.
3. **`at ... malloc`, `by ... copy_of (leak.c:7)`, `by ... main (leak.c:17)`**: *where was the lost piece created?* This is the chain of calls. In line 7, in `copy_of`, *every* copy is created, also those that are freed correctly. So this line does not help you. Go on to its caller: `main`, line 17. There, you see *which* copy it was: the one of "Ada".

Valgrind says where the piece was *created*, and not where the `free` is missing. It cannot know that. You have to think about it yourself: who should have been the owner?

The numbers in "total heap usage" are often larger than you expect. Here, there are 3 requests, although `copy_of` was called only twice. The third one, with 1024 bytes, comes from `printf`, which collects its output there. The library frees it by itself at the end.

| Line in the report | Means |
|---|---|
| `definitely lost` | nobody has the address any more: a leak |
| `indirectly lost` | its address is stored only in something that is lost itself, such as the words of a lost list of words |
| `still reachable` | at the end, there was still a pointer to it. Mostly harmless. |
| `Invalid read / write of size 4` | access outside, or after `free` |
| `Conditional jump ... uninitialised value(s)` | a decision, such as an `if`, with a value that was never written |

The **AddressSanitizer** finds the same leaks when the program ends, and it is much faster. Valgrind can also find uninitialised values. Use both. (There are further tools of this kind, such as `dmalloc`. This is a library with its own versions of `malloc` and `free`, which check for mistakes.)

## One way out for everything [Core]

The hardest functions are those that need several things, one after the other, and each can fail. If the third one fails, the first two have to be given back. If you write that at every `return`, you will forget something. There is a fixed form for it, and in it, even [`goto`](03-08-loops-you-can-trust.md) is accepted:

```c file=cleanup.c
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Prints text turned round, three times. Hands back false if there is no memory. */
bool print_three_times(const char *text)
{
    bool ok = false;
    size_t length = strlen(text);
    char *reversed = NULL;
    char *line = NULL;

    reversed = malloc(length + 1);
    if (reversed == NULL) {
        goto cleanup;
    }
    for (size_t i = 0; i < length; i++) {
        reversed[i] = text[length - 1 - i];
    }
    reversed[length] = '\0';

    line = malloc(3 * length + 1);
    if (line == NULL) {
        goto cleanup;
    }
    snprintf(line, 3 * length + 1, "%s%s%s", reversed, reversed, reversed);
    printf("%s\n", line);
    ok = true;

cleanup:
    free(line);
    free(reversed);
    return ok;
}

int main(void)
{
    return print_three_times("ton") ? 0 : 1;
}
```

```output for=cleanup.c
notnotnot
```

It has four parts:

1. At the top, **all pointers get `NULL`**.
2. If something fails, `goto cleanup;`. It jumps to the line `cleanup:`, which is only a mark, a *label*. If everything goes well, the program simply walks past this mark and runs the lines below it, too.
3. Below the label, **everything** is freed. What was never requested is `NULL`, and `free(NULL)` does nothing. One usually frees in the opposite order, the last piece first, because later pieces may need earlier ones. (Here, it would not matter.)
4. A variable `ok` says whether it worked. It becomes `true` only when all the work has been done, directly before the label.

So there is only one place at which things are given back, and it is right for *every* case. You find this form in the Linux kernel thousands of times.

::: in-firmware The leak that waits for months
A device in a cellar runs for ten years without being switched off. A leak of 20 bytes per hour does not show in any test. After four months, 60 KB are used up, and the device stops. Nobody can explain it, and after switching it off and on again, everything works. For another four months. (After switching it on, the heap is empty again.)

That is why, in long tests, one lets the program count how much memory from the heap is in use, and looks at whether this number keeps growing. (You will see a simple way at the end of this chapter.) And it is the reason why many devices ask for memory only once, at the start.
:::

## Mistakes everyone makes [Core]

::: mistake Freeing only the outer part
```c file=outer.c broken
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(void)
{
    char **words = calloc(2, sizeof *words);

    if (words == NULL) {
        return 1;
    }
    for (int i = 0; i < 2; i++) {
        words[i] = malloc(8);
        if (words[i] != NULL) {
            strcpy(words[i], "word");
        }
    }
    printf("filled\n");
    free(words);
    return 0;
}
```

```output for=outer.c tool=valgrind match="definitely lost: 16 bytes in 2 blocks" lines=12-13
[...]
==151275== LEAK SUMMARY:
==151275==    definitely lost: 16 bytes in 2 blocks
[...]
```

**What you see:** the list was freed, but the words were not.

**Why:** `free` knows only the one piece whose address it gets. It does not look inside.

**Fixed:** first a loop with `free(words[i])`, and then `free(words)`.

**How to avoid it:** for each kind of data that consists of several pieces, write two functions, for example `words_new` and `words_free`. For every `malloc` in the first one, there must be a `free` in the second one.
:::

::: mistake Freeing what is only borrowed
```c file=borrowed.c broken
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

size_t length_of(char *text)
{
    size_t n = strlen(text);

    free(text);    /* "tidying up" */
    return n;
}

int main(void)
{
    char *name = malloc(8);

    if (name == NULL) {
        return 1;
    }
    strcpy(name, "Ada");
    printf("%zu\n", length_of(name));
    free(name);
    return 0;
}
```

```output for=borrowed.c tool=sanitizer match="attempting double-free" lines=2-3
[...]
=================================================================
==150805==ERROR: AddressSanitizer: attempting double-free on 0x7311e71e0010 in thread T0:
[...]
```

**What you see:** a double free, although each function on its own looks reasonable.

**Why:** both think that they are the owner.

**Fixed:** remove the `free` in `length_of`. It has only borrowed the text.

**How to avoid it:** a parameter `const char *text` would have made it clear. And as a rule: whoever has created a piece, or has been given it by a function such as `copy_of`, frees it. A function that only gets a pointer as a parameter does not, unless its comment says so.
:::

Some shorter ones:

- **Reading something out of a piece that has just been freed.** `free(words); count = strlen(words[0]);` is a use after free, even if only one line lies in between.
- **Setting only one of several pointers to `NULL`.** The copies still point to the old place.
- **An early `return`.** If a function ends in the middle, for example because of an error, it never reaches the `free` further down.
- **Trusting a program because it "runs".** Run it once with Valgrind before you hand it on. It costs a minute.

::: wondering
**Must I free everything before the program ends?** The system takes back everything anyway. But if you do it, Valgrind shows you only real leaks, and your code can also be used in a program that does not end. In this book, we do it.

**Why does C not do it by itself?** Other languages do. Some have a *garbage collector*, which looks from time to time for what is no longer reachable. Rust checks the ownership when compiling, with the rules of this chapter. C leaves it to you. You get full control over it, and the full responsibility.

**What is a "smart pointer"?** In C++, a pointer that frees its target by itself when its own life ends. C has nothing like it.
:::

::: tip Write the owner into the name
In many projects, the names say it: functions with `_new`, `_create` or `_dup` give something away that you have to free. `_free` or `_destroy` take it. With `_get`, you only borrow something. If you keep to this, everybody can read from the call alone who is responsible.
:::

::: bug-story A little memory for each ambulance
In autumn 1992, the ambulance service of London, one of the largest in the world, got a new computer system for sending out its vehicles. It had trouble from the first day. After some time, the staff had more or less got used to it. Then, in the night to 4 November, it became slower and slower, and finally stood still completely. The people in the control room went back to paper and telephone. The standby computer did not take over either.

The official inquiry found the cause of this last failure. Three weeks before, a programmer had worked on the system and left a piece of code in it by mistake. Each time an ambulance was sent out, it used up *a small amount of memory* and did not give it back. For three weeks, nobody noticed anything. Then there was none left.

The report adds that such a mistake would probably not have been found by the usual tests. That is right: with ten test runs, a leak looks like nothing. For this, you need a tool that counts, or a test that runs for weeks.
:::

## Looking for leaks in the running program [Deeper]

Valgrind reports at the end. But what about a program that never ends? You can count it yourself. For testing, call two functions of your own in place of `malloc` and `free`, which count the pieces:

```c file=tally.c
#include <stdio.h>
#include <stdlib.h>

static long in_use = 0;

static void *count_malloc(size_t size)
{
    void *p = malloc(size);

    in_use += p != NULL ? 1 : 0;
    return p;
}

static void count_free(void *p)
{
    in_use -= p != NULL ? 1 : 0;
    free(p);
}

int main(void)
{
    int *kept[3] = {NULL};

    for (int i = 0; i < 3; i++) {
        kept[i] = count_malloc(sizeof *kept[i]);
    }
    printf("in use: %ld\n", in_use);
    for (int i = 0; i < 3; i++) {
        count_free(kept[i]);
    }
    printf("in use: %ld\n", in_use);
    return 0;
}
```

```output for=tally.c
in use: 3
in use: 0
```

If this number is the same before and after an action, for example before and after a customer has been served, the action has no leak. This works on a chip as well, where no Valgrind runs.

## Details [Expert]

- "Still reachable" can also be a leak in the broader sense: a list that grows and grows, and in which nobody ever deletes anything. All of it is reachable, and still the memory fills up. No tool can recognise this for certain.
- AddressSanitizer puts freed pieces into a *quarantine* for a while and does not give them out again at once. That is why it finds uses after `free` so well. If very much is freed in between, a mistake can escape it.
- With the option `-fanalyzer`, GCC looks for leaks and other mistakes already when compiling, by following the paths through a function. For functions of your own, you can help it. If you write `__attribute__((malloc(words_free, 1)))` in front of the prototype of `words_new`, GCC knows that the result has to be given to `words_free`, as its first argument.
- `valgrind --track-origins=yes` also shows where an uninitialised value came from. `--error-exitcode=1` makes it usable in automatic tests.
- On Linux, the environment variable `MALLOC_PERTURB_=165` makes glibc fill new and freed memory with a pattern. Then mistakes show earlier, without any tool.

## Exercises [Core]

Save your answers in `my-work/07-04/`, and check them from there with
`python3 ../../tools/try.py 07-04 1`.

::: exercise 1 Predict, then change
How many pieces are lost in this program? It counts them itself. What is printed?

```c file=ex1-start.c sanitize-off="it leaks on purpose"
#include <stdio.h>
#include <stdlib.h>

static int alive = 0;

static int *make(int value)
{
    int *p = malloc(sizeof *p);

    if (p == NULL) {
        exit(1);
    }
    alive++;
    *p = value;
    return p;
}

static void destroy(int *p)
{
    alive--;
    free(p);
}

int main(void)
{
    int *a = make(1);
    int *b = make(2);

    a = b;
    b = make(3);
    printf("%d %d\n", *a, *b);
    destroy(a);
    destroy(b);
    printf("lost: %d\n", alive);
    return 0;
}
```

```output for=ex1-start.c predict
2 3
lost: 1
```

Save it as `ex1.c`, and add *one* line, so that nothing is lost, and the first line of the output stays the same.

::: hint
Which number can no longer be reached after `a = b;`?
:::

::: hint
In `a = b;`, the pointer `a` loses the address of the 1. So call `destroy` for it before that.
:::

::: solution
```c file=ex1.c
#include <stdio.h>
#include <stdlib.h>

static int alive = 0;

static int *make(int value)
{
    int *p = malloc(sizeof *p);

    if (p == NULL) {
        exit(1);
    }
    alive++;
    *p = value;
    return p;
}

static void destroy(int *p)
{
    alive--;
    free(p);
}

int main(void)
{
    int *a = make(1);
    int *b = make(2);

    destroy(a);
    a = b;
    b = make(3);
    printf("%d %d\n", *a, *b);
    destroy(a);
    destroy(b);
    printf("lost: %d\n", alive);
    return 0;
}
```

```output for=ex1.c
2 3
lost: 0
```

(`exit(1)` ends the program at once, from any function.)
:::
:::

::: exercise 2 Complete the replacement
`set_text` should replace a text on the heap by a copy of a new one, and free the old one. `*text` may be `NULL`. If there is no memory, the old text stays, and the function hands back `false`. It must also work if `new_text` *is* the old text. Save the program as `ex2.c`, and complete the function. It should print `final version`.

```c file=ex2-starter.c starter
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

bool set_text(char **text, const char *new_text)
{
    return false;
}

int main(void)
{
    char *title = NULL;
    bool ok = set_text(&title, "draft")
              && set_text(&title, "final version")
              && set_text(&title, title);

    if (ok) {
        printf("%s\n", title);
    }
    free(title);
    return ok ? 0 : 1;
}
```

::: hint
In which order do the three steps come: copy the new one, free the old one, store the new address?
:::

::: hint
In the third call, `new_text` is the same address as `*text`. If you free first, there is nothing left that you could copy. So first copy, then free.
:::

::: solution
```c file=ex2.c
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

bool set_text(char **text, const char *new_text)
{
    size_t size = strlen(new_text) + 1;
    char *copy = malloc(size);

    if (copy == NULL) {
        return false;
    }
    memcpy(copy, new_text, size);
    free(*text);
    *text = copy;
    return true;
}

int main(void)
{
    char *title = NULL;
    bool ok = set_text(&title, "draft")
              && set_text(&title, "final version")
              && set_text(&title, title);

    if (ok) {
        printf("%s\n", title);
    }
    free(title);
    return ok ? 0 : 1;
}
```

```output for=ex2.c
final version
```
:::
:::

::: exercise 3 Repair the greeting
This program should print `Good morning, Ada!` and leave no memory behind. It has four mistakes. Use the sanitizers *and* Valgrind. Save it as `ex3.c`.

```c file=ex3-starter.c starter
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

char *greet(char *name)
{
    char *text = malloc(strlen("Good morning, !") + strlen(name));

    if (text == NULL) {
        return NULL;
    }
    strcpy(text, "Good morning, ");
    strcat(text, name);
    strcat(text, "!");
    free(name);
    return text;
}

int main(void)
{
    char *name = malloc(20);

    if (name == NULL) {
        return 1;
    }
    strcpy(name, "Ada");

    char *greeting = greet(name);

    if (greeting == NULL) {
        return 1;
    }
    printf("%s\n", greeting);
    free(name);
    return 0;
}
```

::: hint
Who is the owner of `name`, and who is the owner of the greeting?
:::

::: hint
One mistake is a missing byte. One lies in the way out that is taken only if `greet` fails.
:::

::: solution
```c file=ex3.c
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* The caller must free the result. */
char *greet(const char *name)
{
    char *text = malloc(strlen("Good morning, !") + strlen(name) + 1);

    if (text == NULL) {
        return NULL;
    }
    strcpy(text, "Good morning, ");
    strcat(text, name);
    strcat(text, "!");
    return text;
}

int main(void)
{
    char *name = malloc(20);

    if (name == NULL) {
        return 1;
    }
    strcpy(name, "Ada");

    char *greeting = greet(name);

    free(name);
    if (greeting == NULL) {
        return 1;
    }
    printf("%s\n", greeting);
    free(greeting);
    return 0;
}
```

```output for=ex3.c
Good morning, Ada!
```

The four: the place for the end mark, `free(name)` in the function that has only borrowed it, the greeting that is never freed, and `name` in the case of an error. `name` can be freed directly after the call, because it is not needed any more.
:::
:::

::: exercise 4 From an empty file
Write a function `char **split(const char *line, char separator, size_t *count)`. It splits a line into fields and hands back a new list of new texts. And write its counterpart, `void split_free(char **fields, size_t count)`.

For `"red;green;;blue"`, there are 4 fields, and one of them is empty. An empty line has *one* empty field. If there is no memory, everything requested so far is given back, and the result is `NULL`.

In `main`, call `split` for the two texts `"red;green;;blue"` and `""`, with `';'` as the separator. For each one, print the number of fields and the fields:

```
4: [red] [green] [] [blue]
1: []
```

Save it as `ex4.c`.

::: hint
How many fields are there? One more than separators. If you count first, you need no growing list.
:::

::: hint
With `calloc` for the list, all entries that are not yet filled are `NULL`. Then `split_free` is also right in the case of an error.
:::

::: solution
```c file=ex4.c
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void split_free(char **fields, size_t count)
{
    if (fields == NULL) {
        return;
    }
    for (size_t i = 0; i < count; i++) {
        free(fields[i]);
    }
    free(fields);
}

/* The caller must give the result to split_free. */
char **split(const char *line, char separator, size_t *count)
{
    size_t n = 1;

    for (const char *p = line; *p != '\0'; p++) {
        n += *p == separator ? 1 : 0;
    }

    char **fields = calloc(n, sizeof *fields);

    if (fields == NULL) {
        return NULL;
    }
    for (size_t i = 0; i < n; i++) {
        const char *end = strchr(line, separator);
        size_t length = end != NULL ? (size_t)(end - line) : strlen(line);

        fields[i] = malloc(length + 1);
        if (fields[i] == NULL) {
            split_free(fields, n);
            return NULL;
        }
        memcpy(fields[i], line, length);
        fields[i][length] = '\0';
        line = end != NULL ? end + 1 : line + length;
    }
    *count = n;
    return fields;
}

int main(void)
{
    const char *lines[] = {"red;green;;blue", ""};

    for (int k = 0; k < 2; k++) {
        size_t count = 0;
        char **fields = split(lines[k], ';', &count);

        if (fields == NULL) {
            return 1;
        }
        printf("%zu:", count);
        for (size_t i = 0; i < count; i++) {
            printf(" [%s]", fields[i]);
        }
        printf("\n");
        split_free(fields, count);
    }
    return 0;
}
```

```output for=ex4.c
4: [red] [green] [] [blue]
1: []
```
:::
:::

::: challenge 5 The accountant
Write a small checker that finds leaks and double frees *without* Valgrind. It keeps a list of all addresses that are in use at the moment:

- `void *my_malloc(size_t size, int line)` asks for memory and notes down the address, the size, and the line.
- `void my_free(void *p, int line)` looks for the address. If it is there, it is freed and crossed out. If not, it prints `line 12: not in use` and does *not* free.
- `void report(void)` prints for each piece that is still there: `line 7: 20 bytes lost`.

A fixed list with 100 places is enough. The line number comes from the caller. For this, C has the word `__LINE__` (with two underscores on each side). The compiler replaces it by the number of the line in which it stands.

Test it with this `main`. The line numbers must fit to *your* file, so write everything that is new *below* `main`, also your arrays, and change nothing above it. Then the output is the one below.

```c file=ex5-starter.c starter
#include <stdio.h>
#include <stdlib.h>

void *my_malloc(size_t size, int line);
void my_free(void *p, int line);
void report(void);

int main(void)
{
    int *a = my_malloc(4, __LINE__);
    char *b = my_malloc(20, __LINE__);
    double *c = my_malloc(8, __LINE__);

    my_free(a, __LINE__);
    my_free(a, __LINE__);
    my_free(c, __LINE__);
    (void)b;
    report();
    return 0;
}
```

```
line 15: not in use
line 11: 20 bytes lost
```

::: hint
Three `static` arrays with the same index: addresses, sizes and lines. An address `NULL` means: this place is free.
:::

::: hint
With `my_malloc`, look for the first free place. If there is none, print a warning, and hand back the memory all the same. It is only not noted down. And think of `my_free(NULL, ...)`: like `free(NULL)`, it does nothing.
:::

::: solution
```c file=ex5.c sanitize-off="one piece is lost on purpose"
#include <stdio.h>
#include <stdlib.h>

void *my_malloc(size_t size, int line);
void my_free(void *p, int line);
void report(void);

int main(void)
{
    int *a = my_malloc(4, __LINE__);
    char *b = my_malloc(20, __LINE__);
    double *c = my_malloc(8, __LINE__);

    my_free(a, __LINE__);
    my_free(a, __LINE__);
    my_free(c, __LINE__);
    (void)b;
    report();
    return 0;
}

enum { PLACES = 100 };

static void *addresses[PLACES];
static size_t sizes[PLACES];
static int lines[PLACES];

/* The place with this address, or PLACES if there is none. */
static size_t find(const void *p)
{
    size_t i = 0;

    while (i < PLACES && addresses[i] != p) {
        i++;
    }
    return i;
}

void *my_malloc(size_t size, int line)
{
    void *p = malloc(size);
    size_t i = find(NULL);

    if (p == NULL) {
        return NULL;
    }
    if (i == PLACES) {
        printf("line %d: the list is full\n", line);
        return p;
    }
    addresses[i] = p;
    sizes[i] = size;
    lines[i] = line;
    return p;
}

void my_free(void *p, int line)
{
    if (p == NULL) {
        return;
    }

    size_t i = find(p);

    if (i == PLACES) {
        printf("line %d: not in use\n", line);
        return;
    }
    addresses[i] = NULL;
    free(p);
}

void report(void)
{
    for (size_t i = 0; i < PLACES; i++) {
        if (addresses[i] != NULL) {
            printf("line %d: %zu bytes lost\n", lines[i], sizes[i]);
        }
    }
}
```

```output for=ex5.c
line 15: not in use
line 11: 20 bytes lost
```

Tools such as `dmalloc` work in this way. With macros, which come in [Part 9](09-10-macros.md), one can even replace every `malloc` in a program by such a version without changing a single line of it.
:::
:::

## Quiz [Core]

```quiz
Q: What does "ownership" of a piece of memory mean?
- [ ] That the variable was declared with a special word :: C has no such word.
- [ ] The right to write to it :: You can also write to something that you have only borrowed.
- [x] The responsibility for giving it back exactly once :: Yes. It is an agreement that you have to write down.
why: The question is always: who calls `free`?

Q: Valgrind reports "definitely lost", and names a line. What does this line show?
- [x] The place where the lost memory was requested :: Yes. From there, you follow the path of the address yourself.
- [ ] The place where `free` is missing :: No tool can know that.
- [ ] The place where the address was lost :: That would be nice, but it shows something else.
why: Creating leaves a trace. Forgetting does not.

Q: Why does the form with `goto cleanup` set all pointers to `NULL` at the beginning?
- [x] So that `free` at the end is right for each one, whether it was requested or not :: Yes, because `free(NULL)` does nothing.
- [ ] Because `malloc` demands it :: `malloc` does not know the pointers.
- [ ] So that the compiler does not warn :: It would warn, too, but that is not the main reason.
why: One place for tidying up, and it fits for every case.

Q: A list contains 10 words, each from its own `malloc`. The list itself is from `calloc`. How many calls of `free` are needed?
- [x] 11, first the words and then the list :: Yes. The other way round, you would read the addresses from memory that has already been freed.
- [ ] 1 :: Then the 10 words are lost.
- [ ] 10 :: Then the list is still there.
why: For each request, one `free`, from the inside to the outside.
```

## Summary [Core]

::: summary
- Every piece from the heap has exactly one owner, who must free it. Functions borrow, give away or take.
- The four classics: leak, use after free, double free, beyond the edge.
- If a program crashes in `malloc` or `free`, the damage was done before.
- `valgrind --leak-check=full` shows where lost memory was created. The goal: 0 errors, 0 lost.
- In functions with many ways out: pointers to `NULL`, one label `cleanup`, and everything freed there.

| To do this | Write this |
|---|---|
| look for leaks | `valgrind --leak-check=full ./program` |
| write down the owner | `/* The caller must free the result. */` |
| replace a text by a new one | first create the new one, then free the old one, then store the new address |
| free a list of texts | first each `list[i]`, and then `list` |
| one way out | `goto cleanup;` with all the `free`s there |
:::

You now know both areas from the outside: the stack, which takes care of itself, and the heap, which you take care of. In the next two chapters, you look inside. First the stack: what exactly happens when a function is called?
