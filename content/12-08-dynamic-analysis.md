# Dynamic analysis

Here is a small weather station. It gets three temperatures, 12, 9 and 14 degrees, and prints the lowest.

```c file=station.c part
#include <stdio.h>
#include <stdlib.h>

struct station {
    int count;
    int lowest;
};

static struct station *station_new(void)
{
    struct station *s = malloc(sizeof *s);

    if (s != NULL) {
        s->count = 0;
    }
    return s;
}

static void station_add(struct station *s, int value)
{
    if (value < s->lowest) {
        s->lowest = value;
    }
    s->count++;
}

int main(void)
{
    struct station *s = station_new();

    if (s == NULL) {
        return EXIT_FAILURE;
    }
    station_add(s, 12);
    station_add(s, 9);
    station_add(s, 14);
    printf("%d values, lowest: %d\n", s->count, s->lowest);
    free(s);
    return EXIT_SUCCESS;
}
```

```console match="lowest: 0"
$ gcc -std=c17 -Wall -Wextra -g station.c -o station
$ ./station
3 values, lowest: 0
```

Zero degrees? You do what you have learned, and build it with the sanitizers:

```console match="lowest: -?\d+"
$ gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined station.c -o watched
$ ./watched
3 values, lowest: -1094795586
```

Not a single report. But now the result is about minus one thousand million degrees.

There is a mistake with memory here, and both sanitizers say nothing about it. They are not broken. Each tool watches over certain things, and not over others. This chapter shows which one watches over what, and how to get everything out of their reports that is in them.

::: goals
- Choose the right tool for a mistake
- Read a sanitizer report from the top to the bottom
- Find where a value comes from that was never set
- Let the tools take part in your tests
- Know the mistakes that none of them sees
:::

## Watching, not reading [Core]

The tools of the [last chapter](12-07-static-analysis.md) read your program. The tools of this chapter let it run, and watch. This is called **dynamic analysis**. You already know three of them: AddressSanitizer (short: ASan), UndefinedBehaviorSanitizer (short: UBSan) and Valgrind.

| | Static analysis | Dynamic analysis |
|---|---|---|
| looks at | the source text | one run of the program |
| sees | also ways that are never taken | only what really happens |
| a report is | perhaps a false alarm | nearly always a real mistake |
| needs | nothing | an input that leads to the mistake |

The last line is the important one. A tool that watches is only as good as the runs that you give it. So it belongs together with [unit tests](12-05-unit-testing.md) and [fuzzing](12-06-coverage-and-fuzzing.md): they provide the runs, and the tools look on.

::: mental-model Three guards in a museum
Three guards look after a museum, and each one has another task.

- The first one stands at the ropes and doors. Whoever reaches over a rope is stopped at once. This is **ASan**: it guards the *borders* in memory.
- The second one knows the house rules by heart. Whoever breaks a rule is reported. This is **UBSan**: it checks *single operations*, such as an addition or a shift.
- The third one follows each visitor closely, and keeps a record of everything that they touch. With this guard, a visit takes all day. This is **Valgrind**: it knows for *every bit* whether somebody has ever written it.

If something is missing in the evening, it makes sense to ask all three.

**Where this breaks down:** human guards also notice things that do not belong to their task. These three do not. What is not on their list, they do not see, even if it happens right in front of them.
:::

## Eight mistakes, three tools [Core]

Which tool finds what? We do not have to look it up. We can try it. This program contains eight mistakes, and the number on the command line chooses one:

```c file=bugs.c part
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

struct person {
    char name[4];
    int age;
};

static int table[4] = {1, 2, 3, 4};
static volatile int one = 1;    /* the compiler must not know the value */

static void run(int number)
{
    int local[4] = {0};
    int *heap = malloc(4 * sizeof *heap);
    struct person ada = {"Ada", 36};
    char *letters = ada.name;
    int big = INT_MAX;

    if (heap == NULL) {
        exit(EXIT_FAILURE);
    }
    switch (number) {
    case 1:
        printf("heap: one behind the end\n");
        heap[3 + one] = 7;
        break;
    case 2:
        printf("heap: used after free\n");
        free(heap);
        heap[one] = 7;
        return;
    case 3:
        printf("heap: never freed\n");
        heap = NULL;
        break;
    case 4:
        printf("heap: read before written\n");
        if (heap[one] == 7) {
            printf("seven\n");
        }
        break;
    case 5:
        printf("stack: one behind the end\n");
        local[3 + one] = 7;
        break;
    case 6:
        printf("global: one behind the end\n");
        table[3 + one] = 7;
        break;
    case 7:
        printf("overflow of an int\n");
        big += one;
        break;
    case 8:
        printf("inside a structure\n");
        letters[3 + one] = 'x';         /* this is already ada.age */
        break;
    default:
        break;
    }
    if (big == ada.age || local[0] == 1) {
        printf("never\n");
    }
    free(heap);
}

int main(int argc, char *argv[])
{
    run(argc > 1 ? atoi(argv[1]) : 0);
    return 0;
}
```

(`one` is always 1. But because of `volatile`, the compiler must not rely on that. Otherwise it could see some of the mistakes itself, and warn or change the program.)

And this script builds it three times, runs all mistakes with all tools, and looks only at the exit status. `ask` is a function of the shell: it runs the command that stands behind it (`"$@"`), and prints `found` if that ended with a failure. ASan always ends the program with a failure after a report. UBSan does this only with `-fno-sanitize-recover=all`, and Valgrind only with `--error-exitcode=1`:

```sh file=which.sh
gcc -std=c17 -g bugs.c -o plain
gcc -std=c17 -g -fsanitize=address bugs.c -o asan
gcc -std=c17 -g -fsanitize=undefined -fno-sanitize-recover=all bugs.c -o ubsan

ask() {                         # ask COMMAND...: did it end with a failure?
    if "$@" > /dev/null 2>&1; then echo "-"; else echo "found"; fi
}

printf '%-28s %-6s %-6s %-6s %s\n' MISTAKE alone ASan UBSan Valgrind
for i in 1 2 3 4 5 6 7 8; do
    printf '%-28s %-6s %-6s %-6s %s\n' "$(./plain $i | head -n 1)" \
        "$(ask ./plain $i)" "$(ask ./asan $i)" "$(ask ./ubsan $i)" \
        "$(ask valgrind -q --leak-check=full --error-exitcode=1 ./plain $i)"
done
```

```console
$ sh which.sh
MISTAKE                      alone  ASan   UBSan  Valgrind
heap: one behind the end     -      found  -      found
heap: used after free        -      found  -      found
heap: never freed            -      found  -      found
heap: read before written    -      -      -      found
stack: one behind the end    -      found  found  -
global: one behind the end   -      found  found  -
overflow of an int           -      -      found  -
inside a structure           -      -      -      -
```

Take some time for this table. It is the heart of the chapter.

- **Column "alone":** without a tool, not one of the eight mistakes shows itself. All these programs end normally, with exit status 0.
- **ASan** sees all borders: heap, stack and global variables. It does not see values that were never set.
- **Valgrind** sees borders only in the heap. It sees only the finished machine code. Nothing in there says where one local array ends and the next variable begins. But it is the only one that knows about unset values.
- **UBSan** knows the size of an array only if it can be seen in the source text, as with `local[4]`. About the piece to which a pointer like `heap` points, it knows nothing. But it is the only one that sees the overflow.
- **The last line** nobody sees. The write goes from `name` into `age`. Both belong to the same structure, so for ASan, the memory is allowed.

So the usual pair is `-fsanitize=address,undefined`, and in addition, from time to time, one run with Valgrind. (There are two more sanitizers. `-fsanitize=thread` is for programs with [threads](13-11-threads.md). MemorySanitizer looks for unset values, faster than Valgrind, but only the compiler Clang has it, and not GCC.)

```quiz
Q: A program prints a different wrong total at each start. ASan and UBSan say nothing. What do you try next?
- [ ] Nothing, the memory is in order :: The two do not see everything.
- [x] Valgrind :: Yes. "Different each time" often means a value that was never set. Of the three, only Valgrind sees that.
- [ ] Build with `-O2`, then perhaps it goes away :: Perhaps it does. The mistake stays.
why: Ask yourself which guard is responsible for this kind of mistake.
```

## An ASan report from top to bottom [Core]

Most people read the first line of a report and then look at their code. There is much more in it. Here is a hotel that says goodbye to its guests:

```c file=guest.c part
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

struct guest {
    char *name;
    int room;
};

static struct guest *guest_new(const char *name, int room)
{
    struct guest *g = malloc(sizeof *g);

    if (g == NULL) {
        return NULL;
    }
    g->room = room;
    g->name = malloc(strlen(name) + 1);
    if (g->name == NULL) {
        free(g);
        return NULL;
    }
    strcpy(g->name, name);
    return g;
}

static void guest_check_out(struct guest *g)
{
    printf("room %d is free again\n", g->room);
    free(g->name);
    free(g);
}

static void guest_say_goodbye(const struct guest *g)
{
    printf("goodbye, %s\n", g->name);
}

int main(void)
{
    struct guest *g = guest_new("Ada", 12);

    if (g == NULL) {
        return EXIT_FAILURE;
    }
    guest_check_out(g);
    guest_say_goodbye(g);
    return EXIT_SUCCESS;
}
```

The full report has nearly 60 lines. The frames from the C library are left out here, and so is the end:

```console match="heap-use-after-free[\s\S]*freed by[\s\S]*previously allocated"
$ gcc -std=c17 -Wall -Wextra -g -fsanitize=address guest.c -o guest
$ ./guest 2>&1 | grep -E 'ERROR|READ|located|by thread|guest.c' | grep -v SUMMARY
==685==ERROR: AddressSanitizer: heap-use-after-free on address 0x787295be0010 at pc 0x5ca9498e54a7 bp 0x7ffcecbab030 sp 0x7ffcecbab020
READ of size 8 at 0x787295be0010 thread T0
    #0 0x5ca9498e54a6 in guest_say_goodbye ~/12-08-dynamic-analysis/guest.c:36
    #1 0x5ca9498e5511 in main ~/12-08-dynamic-analysis/guest.c:47
0x787295be0010 is located 0 bytes inside of 16-byte region [0x787295be0010,0x787295be0020)
freed by thread T0 here:
    #1 0x5ca9498e5472 in guest_check_out ~/12-08-dynamic-analysis/guest.c:31
    #2 0x5ca9498e5505 in main ~/12-08-dynamic-analysis/guest.c:46
previously allocated by thread T0 here:
    #1 0x5ca9498e52e5 in guest_new ~/12-08-dynamic-analysis/guest.c:12
    #2 0x5ca9498e54e7 in main ~/12-08-dynamic-analysis/guest.c:41
```

It answers five questions, one after the other:

| Question | Where it stands |
|---|---|
| 1. *What* happened? | `heap-use-after-free` |
| 2. *How* was the memory touched? | `READ of size 8`: reading, 8 bytes, so probably a pointer |
| 3. *Where* did it happen? | the first list of calls: `guest_say_goodbye`, called from `main` |
| 4. Which piece was it, and *where in it*? | `located 0 bytes inside of 16-byte region` |
| 5. *Where* was the piece freed, and *where* was it created? | the second and the third list |

Each `#0`, `#1` ... is a frame, as in [After the crash](12-03-after-the-crash.md). Often `#0` lies in the library, in `free` or `strlen`. Then **the first line that names one of your own files** is the one to look at.

Question 4 is the one that most people skip. It is a small calculation. The piece has 16 bytes. This fits `struct guest`: 8 for the pointer, 4 for the `int`, and 4 bytes of padding, as in [Alignment](07-07-alignment.md). "0 bytes inside" is its very first member, `name`. So `g->name` was read, and not `g->room`.

With a step beyond the end, the same line looks like this:

- `0 bytes after 40-byte region`: the first byte behind it. Nearly always `<=` in place of `<`, or a forgotten `+ 1` for the end mark.
- `8 bytes after 40-byte region`: with `int`, this is index 12 of 10 elements.
- `4 bytes before 40-byte region`: index -1.

And question 5 shows the real mistake. Neither line 36, where the program was stopped, nor line 31, where the piece was freed, is wrong. The *order* in `main` is wrong: first check out, then say goodbye. The report cannot say that. But it puts all three places next to each other, and the answer lies between them.

::: tip From the last line to the first question
At the very end stands a line that begins with `SUMMARY`. It contains the kind of mistake, the file, the line and the function. If you have many reports, `grep SUMMARY` gives you a list. Two reports with the same line are nearly always the same mistake.
:::

## Where does this value come from? [Core]

Now back to the weather station. The guard who is responsible is Valgrind:

```console match="Conditional jump or move depends on uninitialised value"
$ gcc -std=c17 -g station.c -o station
$ valgrind -q --track-origins=yes ./station 2>&1 | head -n 8
==689== Conditional jump or move depends on uninitialised value(s)
==689==    at 0x40011D3: station_add (station.c:21)
==689==    by 0x4001224: main (station.c:34)
==689==  Uninitialised value was created by a heap allocation
==689==    at 0x4850858: malloc (vg_replace_malloc.c:447)
==689==    by 0x400119E: station_new (station.c:11)
==689==    by 0x4001201: main (station.c:29)
==689== 
```

(`-q` leaves out the introduction.) "Conditional jump" is how the processor sees an `if`: it jumps to another place, or it does not. So the first line means: a decision depended on a value that nobody has ever written.

Here, too, there are two places, and it is easy to mix them up:

- **Where it was noticed:** in `station_add`, at the `if`.
- **Where it was created:** in `station_new`, at the `malloc`. You only get this part with `--track-origins=yes`.

The mistake is at neither of these lines. Between them, somebody should have written `lowest`, and did not. You have to look for something that is *missing*.

(In this small program, GCC sees it as well, if you switch on the optimiser: `gcc -Wall -O2` warns that `lowest` "may be used uninitialized". For this, it must see both functions together. In a larger program with several files, it cannot.)

Why did the sanitizers not only stay silent, but also print another number? ASan fills new pieces from `malloc` with the byte `0xBE`, so that forgotten values attract attention. Four of them are `0xBEBEBEBE`. The highest bit is 1, so as an `int` this is a negative number, -1094795586. If you see this number in your output, you know at once what has happened. Without ASan, there happened to be zeros in the fresh memory. This is often so at the beginning of a program, but nobody promises it.

What should `station_add` compare the first value with? Not with 0, because then the lowest temperature would never be above 0. There is nothing to compare it with yet. So the first value has to be accepted in any case:

```c file=station-fixed.c
#include <stdio.h>
#include <stdlib.h>

struct station {
    int count;
    int lowest;                 /* has a meaning only if count > 0 */
};

static struct station *station_new(void)
{
    struct station *s = malloc(sizeof *s);

    if (s != NULL) {
        *s = (struct station){0};
    }
    return s;
}

static void station_add(struct station *s, int value)
{
    if (s->count == 0 || value < s->lowest) {
        s->lowest = value;
    }
    s->count++;
}

int main(void)
{
    struct station *s = station_new();

    if (s == NULL) {
        return EXIT_FAILURE;
    }
    station_add(s, 12);
    station_add(s, 9);
    station_add(s, 14);
    printf("%d values, lowest: %d\n", s->count, s->lowest);
    free(s);
    return EXIT_SUCCESS;
}
```

```output for=station-fixed.c
3 values, lowest: 9
```

Two things were repaired. Now `station_new` fills the whole structure. And `station_add` no longer looks at `lowest` as long as `count` is 0, so the 0 in there does no harm. The second change is the important one. If you had only written `calloc` in place of `malloc`, Valgrind would have been satisfied, and the program would still have printed 0.

::: fun-fact The one who hears the grass grow
Julian Seward wrote a tool that notices what goes wrong in memory. At first, it had the name *Heimdall*. In Norse mythology, this is the watchman of the gods. He can see for a hundred miles, and hears the grass grow.

But the name was already taken: a security program was called Heimdal. So shortly before it was published, in 2002, the tool needed another one. The developers stayed with Norse mythology, and took *Valgrind*. This is the main entrance to Valhalla, the hall of the fallen warriors. A wolf, a boar's head and an eagle guard it, and only those who are found worthy may pass.

So the name suits a tool that lets only good programs pass. It is pronounced "val" as in "value", and "grind" with a short "i", so that it rhymes with "tinned". The developers write that nearly everybody gets it wrong at first.
:::

## Which one first? [Core]

```flow alt="Is there a mistake that you can bring about again? No: first look for an input, with tests or a fuzzer. Yes: build with address and undefined, and run it. Is there a report? Yes: read the five answers, repair the cause, run again. No: run it with Valgrind and track-origins. Is there a report now? Yes: read the five answers. No: the memory is probably in order, look at the logic with a debugger or assertions."
Can you bring the mistake about again? -no-> Look for an input: tests, fuzzer [bad]
Can you bring the mistake about again? -yes-> Run it with `-fsanitize=address,undefined` -> Do the sanitizers report anything?
Do the sanitizers report anything? -yes-> Read the report, repair the *cause*, run again [good]
Do the sanitizers report anything? -no-> Run the normal program with Valgrind -> Does Valgrind report anything?
Does Valgrind report anything? -yes-> Read the report, repair the *cause*, run again [good]
Does Valgrind report anything? -no-> Then it is probably the logic: assertions, log, GDB
```

**Repair only the first report, and then run it again.** After a mistake in memory, everything that follows is uncertain. The second report is often only a consequence of the first.

### As part of your tests

If you have to think of the tools, you will forget them. So let your tests run with them, always. For this, every report must become a failure, which means an exit status other than 0:

| Tool | What to do |
|---|---|
| ASan | nothing, it stops with status 1 |
| UBSan | build with `-fno-sanitize-recover=all` |
| Valgrind | `valgrind -q --leak-check=full --error-exitcode=1 ./tests` |

Further settings are given in environment variables. The two most useful ones are:

- `UBSAN_OPTIONS=print_stacktrace=1` adds the list of calls to the reports of UBSan. Otherwise you get only one line, as here for mistake 7:

```console
$ gcc -std=c17 -g -fsanitize=undefined bugs.c -o ubsan
$ ./ubsan 7
overflow of an int
bugs.c:55:13: runtime error: signed integer overflow: 1 + 2147483647 cannot be represented in type 'int'
```

- `ASAN_OPTIONS=detect_leaks=0` switches off the search for leaks, for example if the program is running in GDB, where that search does not work.

With CMake, the options for the sanitizers belong into a *preset* of their own, as in [Options, tests and presets](11-09-cmake-options-tests-presets.md).

::: in-firmware Where no guard fits in
ASan needs two to three times the memory, and Valgrind needs an operating system. Neither of them fits on a small chip. So people do two things.

They build all parts that do not touch hardware for the PC as well, and run the tests there with all tools. That is one more reason to separate calculating from hardware.

And on the chip itself, they build small guards by hand. A known pattern is written behind an important buffer, or at the end of the stack, and the program checks regularly whether it is still there. If it is damaged, somebody has written too far. In exercise 4, you build such a guard.
:::

## Mistakes everyone makes [Core]

::: mistake Repairing the place of the report
The report names line 36: `printf("goodbye, %s\n", g->name);`. So somebody writes in `guest_check_out`, behind `free(g->name);`, the line `g->name = NULL;`, and in line 36 `if (g->name != NULL)`.

**What you see:** the same report again, for the same line. `g` itself was freed as well, so even the question in the `if` reads forbidden memory.

**Why:** the line of the report is where the damage was *noticed*. The cause is somewhere between "created", "freed" and "used".

**Fixed:** in `main`, `guest_say_goodbye(g)` comes before `guest_check_out(g)`.

**How to avoid it:** before you change anything, say in one sentence who did what in the wrong order. "The guest was freed, although we still needed the name."
:::

::: mistake "The sanitizers say nothing, so the memory is in order"
```c file=badge.c quiet
#include <stdio.h>
#include <string.h>

struct badge {
    char name[8];
    char role[8];
};

static void badge_name(struct badge *b, const char *name)
{
    char *p = b->name;

    while (*name != '\0') {
        *p++ = *name++;
    }
    *p = '\0';
}

int main(void)
{
    struct badge b = {"", "guest"};

    badge_name(&b, "Rosalindadmin");
    printf("role: %s\n", b.role);
    return 0;
}
```

```output for=badge.c
role: admin
```

```console
$ gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined badge.c -o badge && ./badge
role: admin
$ gcc -std=c17 -g badge.c -o badge-plain
$ valgrind -q --leak-check=full --error-exitcode=1 ./badge-plain && echo "Valgrind: nothing"
role: admin
Valgrind: nothing
```

**What you see:** a guest has made themselves an administrator, only by a long name. No tool complains.

**Why:** `name` and `role` lie in the same structure. For the tools, it is *one* piece of memory, and the program may write there. It is still undefined behaviour: the pointer belongs to `name`, and must not go beyond its end.

**How to avoid it:** check the length when something is copied, and write a test with a name that is too long. The tools do not replace this check.
:::

Some shorter ones:

- **Forgetting `-g`.** Then the report shows only addresses in place of lines.
- **Running a program with sanitizers in Valgrind.** The two do not go together. Use a normal program for Valgrind.
- **Testing only with a small, tidy input.** The tools see only what happens. Give them the empty list, the full one, and one more.
- **Delivering a program that was built with ASan.** It is slow, needs much memory, and is not meant as protection against attackers.

::: wondering
**Does a program behave differently under these tools?** Yes, and that is an advantage and a disadvantage. Under a tool, the pieces lie at other addresses than usual, and contain other bytes. Sometimes a crash disappears. But a program without mistakes gives the same results everywhere, only more slowly.

**Can such a report be a false alarm?** With ASan and UBSan, this is very rare. Valgrind sometimes complains about code in libraries that does something clever on purpose. For this, there are *suppressions*: a file with reports that it should leave out.

**Should I test with `-O0` or `-O2`?** At first with `-O0` or `-O1`, because then the lines are right. But some mistakes only show themselves when the optimiser has been at work. So it is a good idea to run the tests a second time with the settings of the finished program.
:::

## How ASan knows it so quickly [Deeper]

Would it not be terribly slow to look up for each access whether the address is allowed? ASan has a trick for this. For every 8 bytes of your memory, it keeps *one* byte of its own, in a separate area, the **shadow memory**. This byte says how many of the 8 may be used:

- `00`: all 8 bytes
- `01` to `07`: only the first 1 to 7
- `fa`: nothing, this is a strip around a piece from the heap, a **red zone**
- `fd`: nothing, this piece was freed

Around every piece and every array, ASan puts such red zones. So a step beyond the end does not land in the neighbouring variable, but on forbidden ground.

```memory-map alt="From top to bottom: red zone, forbidden. Then 13 bytes that you have requested, allowed. Then 3 bytes, forbidden. Then the next red zone, forbidden."
free | Red zone | shadow `fa`: no access
heap | Your 13 bytes | shadow `00` and `05`: 8 bytes, and 5 more
free | 3 bytes to fill up the block of 8 | belong to the same `05`: no access
free | Red zone | shadow `fa`: no access
```

This little program calculates the shadow bytes for a piece:

```c file=shadow.c
#include <stdio.h>

static void show(int size)
{
    printf("%2d bytes: fa", size);
    for (int rest = size; rest > 0; rest -= 8) {
        printf(" %02x", rest >= 8 ? 0U : (unsigned)rest);
    }
    printf(" fa\n");
}

int main(void)
{
    show(8);
    show(13);
    show(24);
    return 0;
}
```

```output for=shadow.c
 8 bytes: fa 00 fa
13 bytes: fa 00 05 fa
24 bytes: fa 00 00 00 fa
```

Before each access, the compiler inserts: calculate the address of the shadow byte (divide by 8, and add a fixed number), read it, compare it. That is only a few instructions. And at the end of the full report, you see a piece of exactly this memory, with `=>` in front of the line in question.

From this follows what ASan *cannot* see: a step so large that it jumps over the red zone (at least 16 bytes) and lands in another piece that is allowed. And, as you have seen, steps within one piece.

Valgrind goes to the other extreme. It translates each instruction while the program is running, and keeps for every *bit* whether it has a defined value. Copying an unset value is allowed, and the "unset" is copied with it. It reports only when something depends on the value: an `if`, an address that is calculated from it, or an output, when the value is handed to the operating system. If it complained about every copy, it would complain about the padding bytes of each structure. That is why the report often appears far from the cause.

## The exact rules [Expert]

- The C standard knows none of these tools. A report means: *here, this implementation has noticed undefined behaviour*. No report proves nothing.
- UBSan consists of many single checks, such as `signed-integer-overflow`, `shift`, `bounds`, `alignment` and `null`. Some are not contained in `undefined`, for example `float-divide-by-zero` and `float-cast-overflow`, and have to be named separately.
- After a function has returned, its frame can be watched as well (`stack-use-after-return`). In GCC, this is set at run time, with `ASAN_OPTIONS=detect_stack_use_after_return=1`. Whether it is on by default depends on the version and the system.
- Valgrind is a collection of several tools, chosen with `--tool=`. What you have used is *Memcheck*. *Helgrind* looks for mistakes with threads, *Massif* measures the heap, and *Callgrind* counts instructions.

## Exercises [Core]

Save your answers in `my-work/12-08/`, and check them from there with
`python3 ../../tools/try.py 12-08 1`.

::: exercise 1 Predict, then calculate backwards
This program says what ASan would write in the line with "located". What does it print?

```c file=ex1-start.c
#include <stdio.h>

static void locate(int count, int size, int index)
{
    int region = count * size;
    int offset = index * size;

    if (offset >= region) {
        printf("%d bytes after %d-byte region\n", offset - region, region);
    } else if (offset < 0) {
        printf("%d bytes before %d-byte region\n", -offset, region);
    } else {
        printf("%d bytes inside of %d-byte region\n", offset, region);
    }
}

int main(void)
{
    locate(10, 4, 10);
    locate(10, 4, 12);
    locate(5, 8, -1);
    locate(16, 1, 3);
    return 0;
}
```

```output for=ex1-start.c predict
0 bytes after 40-byte region
8 bytes after 40-byte region
8 bytes before 40-byte region
3 bytes inside of 16-byte region
```

In everyday work, you need the other direction. Save as `ex1.c` a program with the function `static void explain(int after, int region, int size)`. It gets the numbers from the report and the size of one element, and prints how many elements there are, and which index was used. `explain(0, 40, 4)`, `explain(8, 40, 4)` and `explain(16, 24, 8)` should print:

```
10 elements, index 10
10 elements, index 12
3 elements, index 5
```

::: hint
How many bytes lie between the *beginning* of the piece and the forbidden place?
:::

::: solution
```c file=ex1.c flags="-Wshadow -Wconversion"
#include <stdio.h>

static void explain(int after, int region, int size)
{
    printf("%d elements, index %d\n", region / size, (region + after) / size);
}

int main(void)
{
    explain(0, 40, 4);
    explain(8, 40, 4);
    explain(16, 24, 8);
    return 0;
}
```

```output for=ex1.c
10 elements, index 10
10 elements, index 12
3 elements, index 5
```

Index 10 of 10 elements is one step too far: look for a `<=`. Index 12 of 10 is rather a wrong calculation.
:::
:::

::: exercise 2 Complete the report reader
Reports are long, and most lines come from libraries. This program should print only what you need: for each of the lists of calls the first line in *your own* code. Complete `own_frame`. It is true if the line is a frame of your own. Then it has stored the name of the function and the place. Save the program as `ex2.c`.

A frame looks like this: `#1 0x5561 in guest_new guest.c:12`. It is a frame of a library if the place begins with `../` or with `(`.

```c file=ex2-starter.c starter input="heap-use-after-free on address 0x7b10\n#0 0x7f01 in strlen ../sanitizer/strlen.cpp:51\n#1 0x5561 in guest_print guest.c:36\n#2 0x5570 in main guest.c:47\nfreed by thread T0 here:\n#0 0x7f22 in free ../sanitizer/malloc.cpp:51\n#1 0x5564 in guest_check_out guest.c:31\n#2 0x5570 in main guest.c:46\npreviously allocated by thread T0 here:\n#0 0x7f33 in malloc ../sanitizer/malloc.cpp:67\n#1 0x7f34 in strdup (libc.so+0x12)\n#2 0x5561 in guest_new guest.c:12\n"
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

enum { WORD_SIZE = 100 };

/* true if line is a frame in our own code. Then function and place are set. */
static bool own_frame(const char *line, char function[WORD_SIZE],
                      char place[WORD_SIZE])
{
    /* your code here */
    return false;
}

int main(void)
{
    char line[300] = "";
    const char *title = "used";
    bool waiting = true;                /* no own frame in this list yet */

    while (fgets(line, sizeof line, stdin) != NULL) {
        char function[WORD_SIZE] = "";
        char place[WORD_SIZE] = "";

        if (strncmp(line, "freed by", 8) == 0) {
            title = "freed";
            waiting = true;
        } else if (strncmp(line, "previously allocated", 20) == 0) {
            title = "created";
            waiting = true;
        } else if (waiting && own_frame(line, function, place)) {
            printf("%s: %s, %s\n", title, place, function);
            waiting = false;
        }
    }
    return 0;
}
```

For the report

```
heap-use-after-free on address 0x7b10
#0 0x7f01 in strlen ../sanitizer/strlen.cpp:51
#1 0x5561 in guest_print guest.c:36
#2 0x5570 in main guest.c:47
freed by thread T0 here:
#0 0x7f22 in free ../sanitizer/malloc.cpp:51
#1 0x5564 in guest_check_out guest.c:31
#2 0x5570 in main guest.c:46
previously allocated by thread T0 here:
#0 0x7f33 in malloc ../sanitizer/malloc.cpp:67
#1 0x7f34 in strdup (libc.so+0x12)
#2 0x5561 in guest_new guest.c:12
```

it should print:

```
used: guest.c:36, guest_print
freed: guest.c:31, guest_check_out
created: guest.c:12, guest_new
```

::: hint
`sscanf` can take the line apart. `%*s` reads a word and throws it away. Do not forget the greatest width for the two words that you keep.
:::

::: solution
```c file=ex2.c flags="-Wshadow -Wconversion" input="heap-use-after-free on address 0x7b10\n#0 0x7f01 in strlen ../sanitizer/strlen.cpp:51\n#1 0x5561 in guest_print guest.c:36\n#2 0x5570 in main guest.c:47\nfreed by thread T0 here:\n#0 0x7f22 in free ../sanitizer/malloc.cpp:51\n#1 0x5564 in guest_check_out guest.c:31\n#2 0x5570 in main guest.c:46\npreviously allocated by thread T0 here:\n#0 0x7f33 in malloc ../sanitizer/malloc.cpp:67\n#1 0x7f34 in strdup (libc.so+0x12)\n#2 0x5561 in guest_new guest.c:12\n"
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

enum { WORD_SIZE = 100 };

/* true if line is a frame in our own code. Then function and place are set. */
static bool own_frame(const char *line, char function[WORD_SIZE],
                      char place[WORD_SIZE])
{
    if (sscanf(line, " #%*s %*s in %99s %99s", function, place) != 2) {
        return false;
    }
    return place[0] != '(' && strncmp(place, "../", 3) != 0;
}

int main(void)
{
    char line[300] = "";
    const char *title = "used";
    bool waiting = true;                /* no own frame in this list yet */

    while (fgets(line, sizeof line, stdin) != NULL) {
        char function[WORD_SIZE] = "";
        char place[WORD_SIZE] = "";

        if (strncmp(line, "freed by", 8) == 0) {
            title = "freed";
            waiting = true;
        } else if (strncmp(line, "previously allocated", 20) == 0) {
            title = "created";
            waiting = true;
        } else if (waiting && own_frame(line, function, place)) {
            printf("%s: %s, %s\n", title, place, function);
            waiting = false;
        }
    }
    return 0;
}
```

```output for=ex2.c
heap-use-after-free on address 0x7b10
#0 0x7f01 in strlen ../sanitizer/strlen.cpp:51
#1 0x5561 in guest_print guest.c:36
used: guest.c:36, guest_print
#2 0x5570 in main guest.c:47
freed by thread T0 here:
#0 0x7f22 in free ../sanitizer/malloc.cpp:51
#1 0x5564 in guest_check_out guest.c:31
freed: guest.c:31, guest_check_out
#2 0x5570 in main guest.c:46
previously allocated by thread T0 here:
#0 0x7f33 in malloc ../sanitizer/malloc.cpp:67
#1 0x7f34 in strdup (libc.so+0x12)
#2 0x5561 in guest_new guest.c:12
created: guest.c:12, guest_new
```

These three lines are the story of the mistake: created here, freed there, and then used after all.
:::
:::

::: exercise 3 Three guards, three mistakes
This program adds up flight times. It contains three mistakes, and not one of our three tools finds all of them. Find them with the tools, and not by reading. Repair the program, and save it as `ex3.c`. It should print `longest: 700 hours` and `total: 2570400000 ms`.

```c file=ex3-starter.c starter quiet
#include <stdio.h>
#include <stdlib.h>

struct log {
    int longest;
    int total_ms;
    int *hours;
};

static struct log *log_new(const int *hours, int count)
{
    struct log *l = malloc(sizeof *l);

    if (l == NULL) {
        return NULL;
    }
    l->total_ms = 0;
    l->hours = malloc((size_t)count * sizeof *l->hours);
    if (l->hours == NULL) {
        free(l);
        return NULL;
    }
    for (int i = 0; i < count; i++) {
        l->hours[i] = hours[i];
        if (hours[i] > l->longest) {
            l->longest = hours[i];
        }
        l->total_ms += hours[i] * 3600 * 1000;
    }
    return l;
}

int main(void)
{
    const int hours[] = {3, 11, 700};
    int count = (int)(sizeof hours / sizeof hours[0]);
    struct log *l = log_new(hours, count);

    if (l == NULL) {
        return EXIT_FAILURE;
    }
    if (hours[count] > 0) {
        printf("there is one more flight\n");
    }
    printf("longest: %d hours\n", l->longest);
    printf("total: %d ms\n", l->total_ms);
    free(l->hours);
    free(l);
    return EXIT_SUCCESS;
}
```

::: hint
Build three programs: one with `-fsanitize=address`, one with `-fsanitize=undefined`, and one without any of them for Valgrind.
:::

::: hint
For the total, `int` is too small. `long long` helps, but only if the *multiplication* is already done in this type.
:::

::: solution
```c file=ex3.c flags="-Wshadow -Wconversion"
#include <stdio.h>
#include <stdlib.h>

struct log {
    int longest;
    long long total_ms;
    int *hours;
};

static struct log *log_new(const int *hours, int count)
{
    struct log *l = malloc(sizeof *l);

    if (l == NULL) {
        return NULL;
    }
    l->longest = 0;
    l->total_ms = 0;
    l->hours = malloc((size_t)count * sizeof *l->hours);
    if (l->hours == NULL) {
        free(l);
        return NULL;
    }
    for (int i = 0; i < count; i++) {
        l->hours[i] = hours[i];
        if (hours[i] > l->longest) {
            l->longest = hours[i];
        }
        l->total_ms += hours[i] * 3600LL * 1000;
    }
    return l;
}

int main(void)
{
    const int hours[] = {3, 11, 700};
    int count = (int)(sizeof hours / sizeof hours[0]);
    struct log *l = log_new(hours, count);

    if (l == NULL) {
        return EXIT_FAILURE;
    }
    printf("longest: %d hours\n", l->longest);
    printf("total: %lld ms\n", l->total_ms);
    free(l->hours);
    free(l);
    return EXIT_SUCCESS;
}
```

```output for=ex3.c
longest: 700 hours
total: 2570400000 ms
```

- ASan finds reading behind the end of `hours` in `main`. UBSan finds it as well, because the size of this array can be seen in the source text. The question makes no sense, and is gone.
- Only UBSan finds the overflow in the multiplication.
- Only Valgrind notices that `longest` was never set. Here, 0 is a correct start, because no flight takes less than 0 hours.
:::
:::

::: exercise 4 From an empty file
Build a guard as firmware uses it, without any tool. Write `ex4.c`. It reads a number and a word from the standard input, for example `5 Ada`. It requests a piece of this many *bytes*, copies the word into it with `strcpy`, without checking the length, and afterwards says what the guard has seen:

| Input | Output |
|---|---|
| `5 Ada` | `fine` |
| `3 Ada` | `1 byte too far` (the end mark) |
| `3 Grace` | `3 bytes too far` |

- Write three functions: `void *guard_malloc(size_t size)` requests 8 bytes more than wanted, and fills these last 8 with the pattern `0xA5`. `int guard_check(const void *p, size_t size)` returns how many bytes too far somebody has written: the position of the *last* damaged byte. `int guard_free(void *p, size_t size)` checks, then frees, and returns the result of the check. Only `main` prints.
- Because the 8 bytes really belong to the piece, nothing forbidden happens as long as nobody writes further than that. So you may rely on this: in the input, the word is never more than 7 characters longer than the number.
- The word has at most 99 characters.

::: hint
The pattern lies in `p[size]` to `p[size + 7]`. Use `unsigned char`, otherwise the comparison with `0xA5` fails.
:::

::: hint
Go backwards through the 8 bytes. The first one that is not `0xA5` is the last damaged one.
:::

::: solution
```c file=ex4.c flags="-Wshadow -Wconversion" input="3 Grace\n"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { ZONE = 8, PATTERN = 0xA5 };

/* A piece with a guarded zone behind it. NULL if there is no memory. */
static void *guard_malloc(size_t size)
{
    unsigned char *p = malloc(size + ZONE);

    if (p != NULL) {
        memset(p + size, PATTERN, ZONE);
    }
    return p;
}

/* How many bytes behind the end were written? */
static int guard_check(const void *piece, size_t size)
{
    const unsigned char *zone = (const unsigned char *)piece + size;

    for (int i = ZONE; i > 0; i--) {
        if (zone[i - 1] != PATTERN) {
            return i;
        }
    }
    return 0;
}

static int guard_free(void *piece, size_t size)
{
    int damage = guard_check(piece, size);

    free(piece);
    return damage;
}

int main(void)
{
    char word[100] = "";
    size_t size = 0;

    if (scanf("%zu %99s", &size, word) != 2) {
        fprintf(stderr, "usage: SIZE WORD\n");
        return EXIT_FAILURE;
    }

    char *text = guard_malloc(size);

    if (text == NULL) {
        fprintf(stderr, "no memory\n");
        return EXIT_FAILURE;
    }
    strcpy(text, word);

    int damage = guard_free(text, size);

    if (damage == 0) {
        printf("fine\n");
    } else {
        printf("%d byte%s too far\n", damage, damage == 1 ? "" : "s");
    }
    return EXIT_SUCCESS;
}
```

```output for=ex4.c
3 Grace
3 bytes too far
```

```output for=ex4.c input="3 Ada\n"
3 Ada
1 byte too far
```

```output for=ex4.c input="5 Ada\n"
5 Ada
fine
```

Compare it with ASan. Our guard only notices the damage *later*, when somebody asks, and does not know who did it. It does not notice reading at all. And if somebody happens to write the byte `0xA5`, it sees nothing. But it costs only 8 bytes, and runs on every chip.
:::
:::

::: challenge 5 A small Valgrind
Write `ex5.c`, a tool that watches over the memory of a very simple language. Each line of the input is one instruction. The pieces have names of one small letter:

| Instruction | Means |
|---|---|
| `a x 3` | allocate piece `x` with 3 cells |
| `w x 0` | write into cell 0 of `x` |
| `r x 0` | read cell 0 of `x` |
| `f x` | free `x` |

For each mistake, print the number of the line and one of these messages: `out of bounds`, `use after free`, `never written` (reading a cell that nobody has written), `double free`. If `a` uses a name whose piece has not been freed, the old one can no longer be reached: `leak`. At the end, print one line `end: leak of x` for each piece that is still there, in the order of the alphabet. If nothing was found at all, print `0 mistakes`.

```
a x 3
w x 0
r x 1
r x 3
a y 2
f x
r x 0
f x
```

gives

```
3: never written
4: out of bounds
7: use after free
8: double free
end: leak of y
```

- A line with a mistake has no effect. The exception is `a` with a `leak`: the new piece is created.
- There are at most 100 cells per piece. Each name is allocated before it is used for the first time, and the lines are always well formed.
- With a freed piece, the message is always `use after free`, even if the number is also too large.

::: hint
For each letter, one structure: is it in use, how many cells, and for each cell a `bool` "was written". This is the principle of Valgrind.
:::

::: hint
Read whole lines with `fgets`, and then use `sscanf(line, "%c %c %d", ...)`. For `f`, it returns 2, and for the others 3.
:::

::: solution
```c file=ex5.c flags="-Wshadow -Wconversion" input="a x 3\nw x 0\nr x 1\nr x 3\na y 2\nf x\nr x 0\nf x\n"
#include <stdbool.h>
#include <stdio.h>

enum { MAX_CELLS = 100, LETTERS = 26 };

struct piece {
    bool alive;
    int size;
    bool written[MAX_CELLS];
};

/* Allocates. Returns the message for a mistake, or NULL. */
static const char *do_allocate(struct piece *p, int size)
{
    const char *message = p->alive ? "leak" : NULL;

    *p = (struct piece){.alive = true, .size = size};
    return message;
}

static const char *do_free(struct piece *p)
{
    if (!p->alive) {
        return "double free";
    }
    p->alive = false;
    return NULL;
}

static const char *do_access(struct piece *p, int cell, bool write)
{
    if (!p->alive) {
        return "use after free";
    }
    if (cell < 0 || cell >= p->size) {
        return "out of bounds";
    }
    if (write) {
        p->written[cell] = true;
    } else if (!p->written[cell]) {
        return "never written";
    }
    return NULL;
}

int main(void)
{
    static struct piece pieces[LETTERS];
    char line[100] = "";
    int number = 0;
    int mistakes = 0;

    while (fgets(line, sizeof line, stdin) != NULL) {
        char what = ' ';
        char name = 'a';
        int value = 0;
        const char *message = NULL;

        number++;
        if (sscanf(line, "%c %c %d", &what, &name, &value) < 2
            || name < 'a' || name > 'z') {
            continue;
        }

        struct piece *p = &pieces[name - 'a'];

        if (what == 'a' && value <= MAX_CELLS) {
            message = do_allocate(p, value);
        } else if (what == 'f') {
            message = do_free(p);
        } else if (what == 'r' || what == 'w') {
            message = do_access(p, value, what == 'w');
        }
        if (message != NULL) {
            printf("%d: %s\n", number, message);
            mistakes++;
        }
    }
    for (int i = 0; i < LETTERS; i++) {
        if (pieces[i].alive) {
            printf("end: leak of %c\n", 'a' + i);
            mistakes++;
        }
    }
    if (mistakes == 0) {
        printf("0 mistakes\n");
    }
    return 0;
}
```

```output for=ex5.c
a x 3
w x 0
r x 1
3: never written
r x 3
4: out of bounds
a y 2
f x
r x 0
7: use after free
f x
8: double free
end: leak of y
```

```output for=ex5.c input="a x 2\nw x 1\na x 1\nw x 0\nr x 0\nf x\n"
a x 2
w x 1
a x 1
3: leak
w x 0
r x 0
f x
```

```output for=ex5.c input="a z 1\nw z 0\nr z 0\nf z\n"
a z 1
w z 0
r z 0
f z
0 mistakes
```

This is the idea of Memcheck in 100 lines: for each piece, whether it is alive, and for each cell, whether it was written. The real difficulty lies in watching a program that knows nothing about it. (The addition `'a' + i` relies on the small letters lying next to each other. The standard does not promise this, but it is so in ASCII.)
:::
:::

## Quiz [Core]

```quiz
Q: What can none of the tools of this chapter do?
- [ ] Name the line in which memory was freed :: ASan and Valgrind both do that.
- [x] Find a mistake in a function that is never called in this run :: Yes. They see only what happens. Your tests decide what that is.
- [ ] Notice a mistake that has no visible consequence :: This is exactly their strength.
why: Dynamic analysis watches one run. Everything outside of it stays in the dark.

Q: The report says `WRITE of size 1 ... located 0 bytes after 6-byte region`. The piece was created with `malloc(strlen(word))`. What is wrong?
- [x] The end mark had no room :: Yes. One byte, directly behind the end: this is the classic missing `+ 1`.
- [ ] The word contains a letter that is too large :: Letters have no such effect.
- [ ] `free` was forgotten :: This would be reported as a leak at the end.
why: Size, distance and the size of the region together often show the mistake before you open the file.

Q: Valgrind reports an uninitialised value in an `if` in line 80. Line 80 is correct. Where do you look?
- [ ] At the `else` of this `if` :: The value was wrong before.
- [x] With `--track-origins=yes`, for the place where the value was created, and then for the missing write :: Yes. You are looking for something that is not there.
- [ ] In the library :: It could be, but it is rare.
why: Valgrind reports only when a decision depends on the value. This can be long after its creation.

Q: A program prints -1094795586, but only with ASan. What does this tell you?
- [ ] ASan calculates wrongly :: It does not calculate anything for your program.
- [x] A value from the heap was used before it was written :: Yes. This is `0xBEBEBEBE`, the filling of ASan.
- [ ] An `int` has overflowed :: UBSan would report that.
why: Fresh pieces are filled with 0xBE on purpose, so that this attracts attention.

Q: Why does ASan not see the write from `name` into `role` in the same structure?
- [ ] Because it only watches over the heap :: It also watches over the stack and global variables.
- [x] Because there is no red zone between members :: Yes. If it inserted one, `sizeof` and the layout of the structure would change.
- [ ] Because `char` is too small :: It sees single bytes very well.
why: The borders that ASan knows are those of whole pieces and variables.
```

## Summary [Core]

::: summary
- Dynamic analysis watches a run. It sees only what happens, but there it sees very exactly.
- ASan guards borders and freed pieces, UBSan single operations, and Valgrind values that were never set.
- An ASan report answers five questions: what, how, where, in which piece, and where that was created and freed.
- The line of a report is the place where it was *noticed*. The cause is often elsewhere.
- Repair the first report, and then run it again.
- Steps within one structure are seen by nobody. Check lengths yourself.
- Run your tests with the tools always, and let every report become a failure.

| To do this | Write this |
|---|---|
| the usual pair | `gcc -g -fsanitize=address,undefined x.c -o x` |
| stop at every report | `-fno-sanitize-recover=all` |
| unset values, with their origin | `valgrind -q --track-origins=yes ./x` |
| Valgrind in a test | `valgrind -q --leak-check=full --error-exitcode=1 ./x` |
| list of calls from UBSan | `UBSAN_OPTIONS=print_stacktrace=1 ./x` |
| only the short form | `./x 2>&1 \| grep SUMMARY` |

| Mistake | Tool |
|---|---|
| beyond the end, heap | ASan, Valgrind |
| beyond the end, stack or global | ASan, often UBSan |
| after `free`, double `free`, leak | ASan, Valgrind |
| never set | Valgrind |
| overflow, shift, `NULL`, alignment | UBSan |
| threads | `-fsanitize=thread` |
| inside a structure | none: check it yourself |
:::

You now have a full tool box: a method, the debugger, core files, assertions, tests, a fuzzer, and tools that read and watch. In the [wrap-up](12-99-wrap-up.md), you need all of it: somebody has hidden mistakes in the thermostat.
