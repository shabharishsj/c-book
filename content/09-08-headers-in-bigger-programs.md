# Headers in bigger programs

A school program. A teacher has a room, and a room has a teacher. Two header files, both with a proper guard:

```c file=teacher-v1.h
#ifndef TEACHER_V1_H
#define TEACHER_V1_H

#include "room-v1.h"

struct teacher {
    const char *name;
    struct room home;
};

#endif
```

```c file=room-v1.h
#ifndef ROOM_V1_H
#define ROOM_V1_H

#include "teacher-v1.h"

struct room {
    int number;
    struct teacher *in_charge;
};

void room_give_to(struct room *r, struct teacher *t);

#endif
```

```c file=school-v1.c should-fail
#include "room-v1.h"

int main(void)
{
    struct room r = {.number = 12};

    return r.number;
}
```

```output for=school-v1.c tool=compiler
In file included from room-v1.h:4,
                 from school-v1.c:1:
teacher-v1.h:8:17: error: field ‘home’ has incomplete type
    8 |     struct room home;
      |                 ^~~~
```

"field `home` has incomplete type", in a file that you have not even named in the program. Every file by itself looks fine. What has gone wrong?

Do it like the preprocessor, line by line:

1. `room-v1.h` begins, and sets its guard.
2. Next comes its `#include` line. It stands *above* `struct room`. So first, the text of `teacher-v1.h` is fetched.
3. `teacher-v1.h` wants `room-v1.h` in turn. But the guard is already set, so *nothing* comes.
4. So `struct teacher` is described, with a whole `struct room` in it.
5. Only after that would `struct room` be described.

Without the guards, this is the text that the compiler gets:

```c part should-fail
struct teacher {
    const char *name;
    struct room home;           /* what is a struct room? */
};

struct room {
    int number;
    struct teacher *in_charge;
};
```

The compiler reads from top to bottom. In the third line, it does not know yet how large a `struct room` is.

The two files go round in a circle. In this chapter, you learn how to break such circles, and how to keep the header files of a larger program so that they do not turn into a tangle.

::: goals
- Break a circle between header files with a forward declaration
- Write header files that stand on their own
- Say why `math.h` alone is not enough for `sqrt`
- Keep the number of dependencies small
:::

## Announce in place of include [Core]

What does `room.h` have to know about a teacher? Look closely: there is only a **pointer** to it, `struct teacher *in_charge`. You know from [Hiding the details](08-08-hiding-the-details.md): for a pointer, the announcement is enough, `struct teacher;`. This is also called a **forward declaration**.

```c file=room.h
#ifndef ROOM_H
#define ROOM_H

struct teacher;                         /* only announced */

struct room {
    int number;
    struct teacher *in_charge;
};

void room_give_to(struct room *r, struct teacher *t);

#endif
```

```c file=teacher.h
#ifndef TEACHER_H
#define TEACHER_H

#include "room.h"                       /* needed: a whole room is in here */

struct teacher {
    const char *name;
    struct room home;
};

#endif
```

```c file=room.c part
#include "room.h"

void room_give_to(struct room *r, struct teacher *t)
{
    r->in_charge = t;
}
```

```c file=school.c with="room.c"
#include <stdio.h>
#include "room.h"
#include "teacher.h"

int main(void)
{
    struct teacher ada = {.name = "Ada", .home = {.number = 3}};
    struct room lab = {.number = 12};

    room_give_to(&lab, &ada);
    printf("room %d: %s, from room %d\n",
           lab.number, lab.in_charge->name, lab.in_charge->home.number);
    return 0;
}
```

```output for=school.c
room 12: Ada, from room 3
```

The circle is broken: `teacher.h` needs `room.h`, but `room.h` no longer needs `teacher.h`. And now one can include them in any order.

So for each type that comes from another header file, ask: what do I need of it?

| In the header file is | You need |
|---|---|
| `struct teacher *t` as a member or parameter | only `struct teacher;` |
| `struct teacher f(struct teacher t);` in a prototype | only `struct teacher;` |
| `struct teacher t;` as a member | the `#include` |
| `t->name` in a `static inline` function | the `#include` |
| `enum colour c` | the `#include` (an enum cannot be announced in C17) |

The second row is surprising. But for a *prototype*, the compiler does not need the size yet. The size is needed only where the function is called or written.

The full description is then included by the `.c` files that need the size or the members.

```flow alt="A header file uses struct teacher from another module. Does it use members of it? If yes, include teacher.h. If no: does it contain a whole struct teacher as a member? If yes, include teacher.h. If no, a forward declaration is enough."
Does your header use its members, such as `t->name`? -yes-> `#include "teacher.h"`
Does your header use its members, such as `t->name`? -no-> Does it contain a whole `struct teacher`, not only a pointer? -no-> An announcement is enough: `struct teacher;`
Does it contain a whole `struct teacher`, not only a pointer? -yes-> Here, too: `#include "teacher.h"`
```

And what if both really need each other *completely*? A teacher contains a room, and the room contains the teacher, both without a pointer? This is not possible at all: they would have to be infinitely large. So for structures, a real circle can always be broken with a pointer.

::: mental-model Business cards
You are writing an address list. For your friend Bob, you note: "works with Cleo". Do you have to write down Cleo's whole life for that? No, the name is enough. Whoever wants to know more about Cleo looks in *her* entry.

An `#include` copies the whole entry. A forward declaration only writes down the name.

**Where this breaks down:** with an address list, you can always look something up later. The compiler reads only once, from top to bottom. If a `.c` file wants to use a member, the full entry must have come before.
:::

## Header files that stand on their own [Core]

```c file=sensor-bad.h
#ifndef SENSOR_BAD_H
#define SENSOR_BAD_H

bool sensor_read(uint16_t *value);

#endif
```

```c file=lucky.c part
#include <stdbool.h>
#include <stdint.h>
#include "sensor-bad.h"

int lucky(void)
{
    uint16_t v = 0;

    return sensor_read(&v) ? v : -1;
}
```

```c file=unlucky.c should-fail
#include "sensor-bad.h"
#include <stdbool.h>
#include <stdint.h>

int main(void)
{
    uint16_t v = 0;

    return sensor_read(&v) ? v : -1;
}
```

```output for=unlucky.c tool=compiler lines=1-6
In file included from unlucky.c:1:
sensor-bad.h:4:1: error: unknown type name ‘bool’
    4 | bool sensor_read(uint16_t *value);
      | ^~~~
sensor-bad.h:1:1: note: ‘bool’ is defined in header ‘<stdbool.h>’; this is probably fixable by adding ‘#include <stdbool.h>’
  +++ |+#include <stdbool.h>
[...]
```

The same three `#include` lines, only in a different order. `lucky.c` can be compiled, and `unlucky.c` cannot. The header file uses `bool` and `uint16_t`, but does not say where they come from. It relies on somebody having included them before.

A good header file is **self-contained**: it includes everything that it needs itself. Then the order does not matter, and nobody has to know any secret. There are two ways to make sure of it:

1. In `sensor.c`, `#include "sensor.h"` is the *very first* line, before all system files. If something is missing in it, this file cannot be translated. You notice it, and not your users.
2. Test it directly. A header file can be translated alone:

```console
$ gcc -std=c17 -fsyntax-only -x c sensor-bad.h 2>&1 | grep error
sensor-bad.h:4:1: error: unknown type name ‘bool’
sensor-bad.h:4:18: error: unknown type name ‘uint16_t’
$ gcc -std=c17 -fsyntax-only -x c room.h && echo "room.h is fine"
room.h is fine
```

(`2>&1 | grep error` shows only the lines with "error". `-fsyntax-only` checks, but produces nothing. `-x c` says: "treat this as C, whatever its name is.")

And the opposite: do not include *too much* either. If `tank.h` includes `stdio.h` only because `tank.c` needs `printf`, then the line belongs into `tank.c`. The question for each `#include` in a header file is: "Does this *header* need it, or only the implementation?"

```quiz
Q: Apart from its guard, `display.h` contains only `void display_tank(const struct tank *t);`. What belongs in front of this line?
- [x] `struct tank;` :: Yes. For a pointer, the name is enough.
- [ ] `#include "tank.h"` :: It works, but makes every user of `display.h` dependent on `tank.h`.
- [ ] Nothing :: Then GCC warns that `struct tank` is declared only inside of the parameter list.
why: As little as possible, but not nothing.
```

## Functions in header files [Core]

You know from [Inline functions](09-06-inline-functions.md): tiny functions may be in a header file as `static inline`. In larger programs, there is one more thing to consider. Such a function sees the inside of the structure:

```c part
static inline int tank_free(const struct tank *t)
{
    return t->capacity - t->litres;
}
```

So `struct tank` must be completely described in the header file, and everybody can see it. If you want to hide the inside, it is not possible with `inline`. So you must choose: a hidden structure, or fast inline functions. For most things, hiding is worth more. If the inside of the structure changes, the files that do not see it need not be compiled again.

And what does not belong into a header file?

- **A `static` function without `inline`.** It works, but each file that does not use it gets the warning "defined but not used".
- **A normal variable.** If two files include it, there is "multiple definition".
- **A `static` variable.** Each file gets its own one, without any message. If one file changes it, the others do not notice.

## Why does math.h need -lm? [Core]

The standard library also follows the pattern of header file and implementation. But here, it becomes visible that these are two different things:

```console continue
$ printf '#include <math.h>\nint main(int argc, char *argv[])\n{\n    (void)argv;\n    return (int)sqrt(argc + 15.0);\n}\n' > root.c
$ gcc -std=c17 -c root.c && echo "translated"
translated
$ gcc root.o -o root
/usr/bin/x86_64-linux-gnu-ld.bfd: root.o: in function `main':
root.c:(.text+0x33): undefined reference to `sqrt'
collect2: error: ld returned 1 exit status
$ gcc root.o -o root -lm && ./root; echo "result $?"
result 4
```

- **`math.h`** is the header file. It contains the prototype `double sqrt(double);`. The compiler needs it. It is only text.
- **`libm.so`** is the library. It contains the machine code. The linker needs it. (`-lm` means: "use the library `libm`".)

`#include` never brings along a library. For `stdio.h`, you simply do not notice it, because GCC always links the C library `libc` by itself. `printf`, `malloc` and `strlen` are in there. For historical reasons, the mathematical functions have a library of their own on Unix, `libm`, so that programs without calculations stayed small. (On Windows and macOS, they are included. There, `-lm` is not necessary.)

Remember it as a pair:

| You use | Header file | Linker option |
|---|---|---|
| `printf`, `malloc`, `strlen` | `stdio.h`, `stdlib.h`, `string.h` | none |
| `sqrt`, `sin`, `pow` | `math.h` | `-lm` |
| your own module | `tank.h` | `tank.c` or `tank.o` in the command |
| a library by others, for example zlib, which compresses data | `zlib.h` | `-lz` |

With each library, there are always these two questions: which header file, and which `-l`?

## Keeping the tangle small [Core]

Every `#include` in a header file is a dependency, and dependencies are inherited. If `a.h` includes `b.h`, and `b.h` includes `c.h`, then every user of `a.h` depends on all three. If `c.h` changes, everything must be translated again.

A good order goes in *one* direction, like floors in a house:

```layers alt="At the top is main. Below it, the modules of the application. Below them, drivers and tools. At the bottom, basic types. Each layer may only include what is below it."
At the top | `main.c` | may use everything below it
Application | `thermostat.h`, `display.h` | may use services and basics
Services | `history.h`, `tank.h` | may use basics
Basics | `fixed.h`, `ring_buffer.h` | use nothing of the program
```

The rule: **include only downwards.** Files on the same floor may include each other if they must, but never in a circle.

And if something at the bottom needs something from the top? Suppose that `tank.c` is to give an alarm when the tank is empty, and the alarm is in `main.c`. Then `tank.h` does not include anything from above. It offers a function `tank_on_empty(void (*alarm)(void))`, and `main` hands its own function down to it, as a [function pointer](06-08-function-pointers.md). `tank.c` calls it without knowing what is behind it.

Three habits that help:

- **Everybody includes what they use.** Not more, and without relying on other header files. If `main.c` uses `struct room`, it includes `room.h`, even if `teacher.h` already brings it along. Otherwise, `main.c` breaks as soon as `teacher.h` no longer needs it.
- **Forward declarations in header files**, wherever they are enough.
- **Split large header files.** `utils.h` with a hundred functions about everything is included by everybody. Then everybody depends on everything.

::: in-firmware The board in one place
In firmware, there is one more floor at the very bottom: the header file of the manufacturer, with names for all the special addresses of the chip. It is huge, and different for each chip. If it is included in every header file, two things happen: every translation takes long, and the whole program is tied to this one chip. That is why good projects include it only in the few `.c` files that control the hardware (the *drivers*). `led.h` says `void led_on(void);`, and only `led.c` knows to which leg of the chip the lamp is connected. If there is a new board one day, only the lowest floor is exchanged.
:::

## Mistakes everyone makes [Core]

::: mistake A type that exists only in the brackets
```c file=lonely.c should-fail
void light_on(struct lamp *l);

struct lamp {
    int brightness;
};

int main(void)
{
    struct lamp l = {5};

    light_on(&l);
    return 0;
}

void light_on(struct lamp *l)
{
    l->brightness = 100;
}
```

```output for=lonely.c tool=compiler
lonely.c:1:22: warning: ‘struct lamp’ declared inside parameter list will not be visible outside of this definition or declaration
    1 | void light_on(struct lamp *l);
      |                      ^~~~
lonely.c: In function ‘main’:
lonely.c:11:14: error: passing argument 1 of ‘light_on’ from incompatible pointer type [-Wincompatible-pointer-types]
   11 |     light_on(&l);
      |              ^~
      |              |
      |              struct lamp *
lonely.c:1:28: note: expected ‘struct lamp *’ but argument is of type ‘struct lamp *’
    1 | void light_on(struct lamp *l);
      |               ~~~~~~~~~~~~~^
lonely.c: At top level:
lonely.c:15:6: error: conflicting types for ‘light_on’; have ‘void(struct lamp *)’
   15 | void light_on(struct lamp *l)
      |      ^~~~~~~~
lonely.c:1:6: note: previous declaration of ‘light_on’ with type ‘void(struct lamp *)’
    1 | void light_on(struct lamp *l);
      |      ^~~~~~~~
```

**What you see:** a warning about the "parameter list", and then an incomprehensible message: "expected `struct lamp *` but argument is of type `struct lamp *`".

**Why:** if the name `struct lamp` appears for the first time, this counts as an announcement. But an announcement *in* the round brackets of a function holds only there. The `struct lamp` that comes later is a different one for the compiler, although it has the same name.

**Fixed:** `struct lamp;` in front of the prototype.

**How to avoid it:** take the warning "declared inside parameter list" seriously. It always means: something was not announced.
:::

::: mistake Repairing a circle by swapping lines
Somebody has the problem with the teacher and the room, and finds out: if one includes `teacher.h` first, it works!

**What you see:** it works in this file. In the next one, it does not.

**Why:** if `teacher-v1.h` begins, it fetches `room-v1.h` first. So `struct room` is described before `struct teacher`, and all is well. If the next file begins with `room-v1.h`, it is the other way round, and the mistake is back.

**Fixed:** a forward declaration in one of the two header files.

**How to avoid it:** if the order of the `#include` lines matters, something is wrong in a header file. Never repair this in the `.c` file.
:::

Some shorter ones:

- **`typedef` and the announcement.** `struct tank;` and `typedef struct tank Tank;` may both be in several header files (since C11). But if the structure has no tag, `typedef struct { ... } Tank;`, then it cannot be announced.
- **Including `.c` files in order to "save" the header file.** If two files do this, the functions are there twice: "multiple definition".
- **`-lm` in front of the files**: `gcc -lm root.c`. The library must come *behind* those who need it.
- **Using a function whose header one has not included**, because "it works". It only works because another header happens to bring it along.

::: wondering
**Is it bad to include something twice?** No. The guard takes care of it, and it costs practically nothing. Better one time too many than relying on others.

**Is there a tool that finds superfluous `#include` lines?** Yes, *include-what-you-use* and `clang-tidy`. For small programs, thinking is enough.

**Why does C not have an `import`, as other languages do?** Because it is from 1972, and copying text was the simplest solution. Newer languages have learned from it. C++ has had an `import` since 2020, C has not.
:::

::: tip Draw the arrows
Take a sheet of paper, write down all header files, and draw an arrow for each `#include "..."`. If all arrows point downwards, everything is fine. If one points upwards, or if there is a circle, you have found the place where something is divided in the wrong way. For many files, `gcc -MM *.c` gives you a list with one line per `.c` file: first the object file, and behind the colon everything that it depends on.
:::

::: bug-story 2,297 changes against the tangle
The Linux kernel has more than ten thousand header files. For thirty years, more and more `#include` lines had been added to them. Whoever included one small header file got a hundred others with it. The file `kernel/pid.c`, for example, is not large. But after the preprocessor, it was a text with more than 94,000 lines. The compiler had to read all this, and the same again for thousands of other files.

At the end of 2020, Ingo Molnar, one of the most experienced kernel developers, began to clear this up. He expected that 50 to 100 changes would be enough. But the files were so connected that even after 1,000 changes, the kernel was built only about 10 percent faster. He went on. He did the same things that you have learned in this chapter:

- He replaced `#include` lines with forward declarations.
- He moved functions from header files into `.c` files.
- He split large header files into small ones.

On 2 January 2022, after more than a year, he showed his work to the others. The subject of his message spoke of the "dependency hell". There were 2,297 changes, and they touched more than half of all files in the kernel.

The result: the text for `kernel/pid.c` had shrunk to about 36,000 lines. In one of his measurements, building the kernel took 130 seconds in place of 231. And the kernel still did the same as before. Only its header files had been tidied up.

So many changes at once are hard to check, and so they could not simply be taken over as a whole. That is the other half of the lesson: in a small program, a circle is repaired in five minutes. After thirty years, it costs more than one.
:::

## Hidden types with two header files [Deeper]

Sometimes, some files of *your own* module need the inside of a structure, but the users should not see it. Then one takes two header files:

- `tank.h`, for everybody: `struct tank;` and the prototypes.
- `tank_internal.h`, only for the files of the module: the full `struct tank { ... };`.

The second one is in the same folder as the `.c` files, and the first one in `include/`. Whoever only gets `include/` cannot even include the second one by mistake. You will see this division in nearly every large C library.

Another technique for large projects: **precompiled headers**. If many files include the same huge header, GCC can store its intermediate state (`gcc -c huge.h` produces `huge.h.gch`). This helps with the time, but does not clear up any tangle.

## The exact rules [Expert]

- A tag that appears for the first time in a parameter list has *prototype scope*: it ends with the prototype. That is why the structure in the mistake above is a different type. (Outside of round brackets, for example in a member of another structure, the first mention holds for the rest of the file.)
- Strictly speaking, each translation unit has its own `struct tank`. The standard says that two of them count as the same type (they are *compatible*) if they have the same tag and the same members in the same order. With a header file, this is always so, because both get the same text.
- In a function declaration that is not a definition, parameters and the result may have an incomplete type. With the definition and with a call, it must be complete.
- `enum colour;` without its constants is not allowed in C17. C23 permits it if one also says which whole-number type is behind it: `enum colour : int;`.
- The standard guarantees for its own header files: each one is self-contained, may be included several times, and in any order.
- A standard header file may declare names of other ones. What exactly comes along by such a detour is not fixed, and changes from one version to the next. This is a frequent reason why old programs no longer compile with a new compiler.

## Exercises [Core]

Save your answers in `my-work/09-08/`, and check them from there with
`python3 ../../tools/try.py 09-08 1`.

::: exercise 1 Predict, then change
The preprocessor and the guards: which numbers does this program print? Follow each `#include`, and note down which guard is already set.

```c file=a.inc.h
#ifndef A_INC_H
#define A_INC_H
#include "b.inc.h"
1,
#endif
```

```c file=b.inc.h
#ifndef B_INC_H
#define B_INC_H
#include "a.inc.h"
2,
#endif
```

```c file=ex1-start.c
#include <stdio.h>

static const int order[] = {
#include "a.inc.h"
#include "b.inc.h"
    3
};

int main(void)
{
    for (size_t i = 0; i < sizeof order / sizeof order[0]; i++) {
        printf("%d ", order[i]);
    }
    printf("\n");
    return 0;
}
```

```output for=ex1-start.c predict
2 1 3
```

Save it as `ex1.c`, together with the two small files. Change one line of `ex1.c` so that the output is `1 2 3`.

::: hint
`a` begins and sets its guard. Then it fetches `b`. What does `b` get when it wants to fetch `a`?
:::

::: hint
Which file must begin so that the other one finishes first?
:::

::: solution
```c file=ex1.c
#include <stdio.h>

static const int order[] = {
#include "b.inc.h"
#include "a.inc.h"
    3
};

int main(void)
{
    for (size_t i = 0; i < sizeof order / sizeof order[0]; i++) {
        printf("%d ", order[i]);
    }
    printf("\n");
    return 0;
}
```

```output for=ex1.c
1 2 3
```

With a circle, the result depends on who begins. That is exactly the reason why one does not want any.
:::
:::

::: exercise 2 Complete with as little as possible
`order.h` (an order in a shop) is missing its beginning. Write in what is needed, but no `#include` of `customer.h` or `product.h`, because pointers are enough here. Make a folder `ex2`, and save the files there as `order.h`, `customer.h`, `product.h`, `order.c` and `main.c` (this is `ex2.c`). In the `#include` lines, too, leave out the `ex2-` that this book puts in front of the names.

`order.h` so far:

```c part
/* your code here: guard, and what the lines below need */

struct order {
    const struct customer *customer;
    const struct product *product;
    uint16_t count;
};

long order_price(const struct order *o);        /* in cents */
bool order_is_large(const struct order *o);
```

The other files are finished:

```c file=ex2-customer.h
#ifndef CUSTOMER_H
#define CUSTOMER_H

struct customer {
    const char *name;
    int discount;               /* percent */
};

#endif
```

```c file=ex2-product.h
#ifndef PRODUCT_H
#define PRODUCT_H

struct product {
    const char *name;
    int cents;
};

#endif
```

```c file=ex2-order.c part
#include "ex2-order.h"

#include "ex2-customer.h"
#include "ex2-product.h"

long order_price(const struct order *o)
{
    return (long)o->product->cents * o->count * (100 - o->customer->discount) / 100;
}

bool order_is_large(const struct order *o)
{
    return order_price(o) > 10000;
}
```

```c file=ex2.c with="ex2-order.c"
#include <stdio.h>
#include "ex2-order.h"
#include "ex2-customer.h"
#include "ex2-product.h"

int main(void)
{
    struct customer ada = {"Ada", 10};
    struct product lamp = {"lamp", 2500};
    struct order o = {.customer = &ada, .product = &lamp, .count = 5};

    printf("%s: %d x %s, %ld cents, %s\n", o.customer->name, o.count, o.product->name,
           order_price(&o), order_is_large(&o) ? "large" : "small");
    return 0;
}
```

```output for=ex2.c
Ada: 5 x lamp, 11250 cents, large
```

::: hint
Which types appear in the header? Two from the standard, and two of your own.
:::

::: hint
Test it alone: `gcc -std=c17 -fsyntax-only -x c order.h`
:::

::: solution
```c file=ex2-order.h
#ifndef ORDER_H
#define ORDER_H

#include <stdbool.h>
#include <stdint.h>

struct customer;
struct product;

struct order {
    const struct customer *customer;
    const struct product *product;
    uint16_t count;
};

long order_price(const struct order *o);        /* in cents */
bool order_is_large(const struct order *o);

#endif
```

If somebody adds a telephone number to the customer tomorrow, not every file that has to do with orders must be translated again.
:::
:::

::: exercise 3 Break the circle
A tree has a bird, and a bird sits on a tree. The program should print `robin sits on oak`, and `oak has robin`. Break the circle, without swapping the two `#include` lines in `main.c`. Then two more things are wrong: a function is in a place where it does not belong (you may create a new file `bird.c` for it), and `printf` is used in two places without the right header. Make a folder `ex3`, and save the files there as `bird.h`, `tree.h` and `main.c`. Change the names in the `#include` lines as well.

```c file=ex3-bird-starter.h
#ifndef BIRD_H
#define BIRD_H

#include "ex3-tree-starter.h"

struct bird {
    const char *name;
    struct tree *place;
};

static void bird_print(const struct bird *b)
{
    printf("%s sits on %s\n", b->name, b->place->name);
}

#endif
```

```c file=ex3-tree-starter.h
#ifndef TREE_H
#define TREE_H

#include "ex3-bird-starter.h"

struct tree {
    const char *name;
    struct bird bird;
};

#endif
```

```c file=ex3-starter.c starter
#include "ex3-tree-starter.h"
#include "ex3-bird-starter.h"

int main(void)
{
    struct tree oak = {.name = "oak", .bird = {.name = "robin"}};

    oak.bird.place = &oak;
    bird_print(&oak.bird);
    printf("%s has %s\n", oak.name, oak.bird.name);
    return 0;
}
```

::: hint
Which of the two contains the other one completely, and which one only a pointer?
:::

::: hint
`bird_print` looks into the tree, so it needs the full description. Where does it belong then? And who uses `printf` without saying where it comes from?
:::

::: solution
`bird.h`:

```c file=ex3-bird.h
#ifndef BIRD_H
#define BIRD_H

struct tree;

struct bird {
    const char *name;
    struct tree *place;
};

void bird_print(const struct bird *b);

#endif
```

`tree.h`:

```c file=ex3-tree.h
#ifndef TREE_H
#define TREE_H

#include "ex3-bird.h"

struct tree {
    const char *name;
    struct bird bird;
};

#endif
```

`bird.c`:

```c file=ex3-bird.c part
#include "ex3-bird.h"

#include <stdio.h>
#include "ex3-tree.h"

void bird_print(const struct bird *b)
{
    printf("%s sits on %s\n", b->name, b->place->name);
}
```

`main.c`:

```c file=ex3.c with="ex3-bird.c"
#include <stdio.h>
#include "ex3-tree.h"
#include "ex3-bird.h"

int main(void)
{
    struct tree oak = {.name = "oak", .bird = {.name = "robin"}};

    oak.bird.place = &oak;
    bird_print(&oak.bird);
    printf("%s has %s\n", oak.name, oak.bird.name);
    return 0;
}
```

```output for=ex3.c
robin sits on oak
oak has robin
```

The function went into a `.c` file of its own. There, both header files may be included without a circle. And `main.c` now says itself that it needs `stdio.h`.
:::
:::

::: exercise 4 From an empty file
Write a program `ex4.c` that finds circles in the `#include` lines of a project. Each line of the input names a header file and those that it includes:

```
teacher.h room.h
room.h teacher.h fixed.h
fixed.h
main.h teacher.h
```

Go through the files in the order in which they appear in the input. For each one, look whether a way leads from it back to itself. At the first one for which this is so, print the way round and return 1:

```
teacher.h -> room.h -> teacher.h
```

If there is none, print `no circle` and return 0. Follow the includes from left to right, and print the first way that you find. At most 50 files with at most 10 includes each, and names of at most 31 characters. A file without a line of its own includes nothing.

::: hint
Give each file a number, its place in an array of structures. In the structure, store the numbers of the files that it includes. Then a recursive function `bool search(int from, int target, int path[], int *length)` can go through them: is `target` among the files that `from` includes, or can one get to it from one of them? In `path` and `length`, it collects the way.
:::

::: hint
Mark which files you have already visited in this search. Otherwise, you run round for ever in a circle that does not contain the target.
:::

::: solution
```c file=ex4.c input="teacher.h room.h\nroom.h teacher.h fixed.h\nfixed.h\nmain.h teacher.h\n" exit=1
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

enum { FILES = 50, INCLUDES = 10, NAME = 32 };

struct file {
    char name[NAME];
    int includes[INCLUDES];     /* numbers of other files */
    int include_count;
    bool visited;
};

static struct file files[FILES];
static int file_count;

/* The number of the file, which is created if it is new. -1: too many. */
static int number_of(const char *name)
{
    for (int i = 0; i < file_count; i++) {
        if (strcmp(files[i].name, name) == 0) {
            return i;
        }
    }
    if (file_count == FILES) {
        return -1;
    }
    snprintf(files[file_count].name, NAME, "%s", name);
    file_count++;
    return file_count - 1;
}

static void read_line(char *line)
{
    const char *word = strtok(line, " \n");
    int owner = word != NULL ? number_of(word) : -1;

    while (owner >= 0 && (word = strtok(NULL, " \n")) != NULL) {
        struct file *f = &files[owner];
        int n = number_of(word);

        if (n >= 0 && f->include_count < INCLUDES) {
            f->includes[f->include_count] = n;
            f->include_count++;
        }
    }
}

/* Is there a way from one file back to the target? path collects it. */
static bool search(int from, int target, int path[], int *length)
{
    files[from].visited = true;
    path[*length] = from;
    (*length)++;
    for (int i = 0; i < files[from].include_count; i++) {
        int next = files[from].includes[i];

        if (next == target) {
            return true;
        }
        if (!files[next].visited && search(next, target, path, length)) {
            return true;
        }
    }
    (*length)--;
    return false;
}

int main(void)
{
    char line[512] = "";

    while (fgets(line, sizeof line, stdin) != NULL) {
        read_line(line);
    }
    for (int start = 0; start < file_count; start++) {
        int path[FILES] = {0};
        int length = 0;

        for (int i = 0; i < file_count; i++) {
            files[i].visited = false;
        }
        if (search(start, start, path, &length)) {
            for (int i = 0; i < length; i++) {
                printf("%s -> ", files[path[i]].name);
            }
            printf("%s\n", files[start].name);
            return 1;
        }
    }
    printf("no circle\n");
    return 0;
}
```

```output for=ex4.c exit=1
teacher.h room.h
room.h teacher.h fixed.h
fixed.h
main.h teacher.h
teacher.h -> room.h -> teacher.h
```

```output for=ex4.c input="a.h b.h c.h\nb.h c.h\nc.h\n" exit=0
a.h b.h c.h
b.h c.h
c.h
no circle
```

```output for=ex4.c input="main.h a.h\na.h b.h\nb.h c.h\nc.h a.h\n" exit=1
main.h a.h
a.h b.h
b.h c.h
c.h a.h
a.h -> b.h -> c.h -> a.h
```

In the last example, `main.h` leads into the circle, but is not part of it. That is why the search needs the marks.
:::
:::

::: challenge 5 Who must be translated again?
Extend the idea: the first line of the input names a header file that has changed. After it come lines as in exercise 4, but now also with `.c` files. Print all the `.c` files that have to be translated again, because they include the changed file, directly or through other files, in the order of the input. In the last line, print their number and the number of all `.c` files.

```
fixed.h
main.c teacher.h stdio.h
room.c room.h
lamp.c lamp.h
teacher.h room.h
room.h fixed.h
lamp.h
```

```
main.c
room.c
2 of 3
```

If the changed file is itself a `.c` file, then only this one must be translated.

::: hint
For each `.c` file: is there a way to the changed file? You can take over most of exercise 4.
:::

::: hint
The path is not needed here, only a yes or no: `bool reaches(int from, int target)`. Unlike in exercise 4, the answer is "yes" at once if `from` and `target` are the same file.
:::

::: solution
```c file=ex5.c input="fixed.h\nmain.c teacher.h stdio.h\nroom.c room.h\nlamp.c lamp.h\nteacher.h room.h\nroom.h fixed.h\nlamp.h\n"
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

enum { FILES = 50, INCLUDES = 10, NAME = 32 };

struct file {
    char name[NAME];
    int includes[INCLUDES];
    int include_count;
    bool visited;
};

static struct file files[FILES];
static int file_count;

static int number_of(const char *name)
{
    for (int i = 0; i < file_count; i++) {
        if (strcmp(files[i].name, name) == 0) {
            return i;
        }
    }
    if (file_count == FILES) {
        return -1;
    }
    snprintf(files[file_count].name, NAME, "%s", name);
    file_count++;
    return file_count - 1;
}

/* Hands back the number of the first file in the line, or -1. */
static int read_line(char *line)
{
    const char *word = strtok(line, " \n");
    int owner = word != NULL ? number_of(word) : -1;

    while (owner >= 0 && (word = strtok(NULL, " \n")) != NULL) {
        struct file *f = &files[owner];
        int n = number_of(word);

        if (n >= 0 && f->include_count < INCLUDES) {
            f->includes[f->include_count] = n;
            f->include_count++;
        }
    }
    return owner;
}

static bool reaches(int from, int target)
{
    if (from == target) {
        return true;
    }
    files[from].visited = true;
    for (int i = 0; i < files[from].include_count; i++) {
        int next = files[from].includes[i];

        if (!files[next].visited && reaches(next, target)) {
            return true;
        }
    }
    return false;
}

static bool is_source(const char *name)
{
    size_t length = strlen(name);

    return length > 2 && strcmp(name + length - 2, ".c") == 0;
}

int main(void)
{
    char line[512] = "";
    int changed = -1;
    int sources = 0;
    int affected = 0;

    if (fgets(line, sizeof line, stdin) != NULL) {
        changed = read_line(line);
    }
    while (fgets(line, sizeof line, stdin) != NULL) {
        read_line(line);
    }
    if (changed < 0) {
        return 1;
    }
    for (int i = 0; i < file_count; i++) {
        if (!is_source(files[i].name)) {
            continue;
        }
        for (int k = 0; k < file_count; k++) {
            files[k].visited = false;
        }
        sources++;
        if (reaches(i, changed)) {
            printf("%s\n", files[i].name);
            affected++;
        }
    }
    printf("%d of %d\n", affected, sources);
    return 0;
}
```

```output for=ex5.c
fixed.h
main.c teacher.h stdio.h
room.c room.h
lamp.c lamp.h
teacher.h room.h
room.h fixed.h
lamp.h
main.c
room.c
2 of 3
```

```output for=ex5.c input="room.c\nmain.c room.h\nroom.c room.h\nroom.h\n"
room.c
main.c room.h
room.c room.h
room.h
room.c
1 of 2
```

Try what happens if `teacher.h` includes only a forward declaration in place of `room.h`: one file less. In a large project, such a line saves minutes each day.
:::
:::

## Quiz [Core]

```quiz
Q: When is a forward declaration, `struct tank;`, enough in a header file?
- [ ] If the header contains a member `struct tank t;` :: For that, the size must be known.
- [x] If only pointers to it, or prototypes with it, are in the header :: Yes.
- [ ] Always, if `tank.h` is included somewhere :: The header should not rely on others.
why: For an address, the name is enough.

Q: What is a self-contained header file?
- [ ] One that includes no other files :: It may, and often must.
- [ ] One that contains all functions of the module :: The functions belong into the `.c` file.
- [x] One that can be included alone, without anything having to come before it :: Yes.
why: Whoever uses it should not have to know any secret.

Q: `#include <math.h>` is there, and still "undefined reference to `sqrt`". Why?
- [x] The header contains only the prototype, and the machine code is in `libm` :: Yes. `-lm` is missing.
- [ ] The header file is not installed :: Then the message would be a different one, from the preprocessor.
- [ ] `sqrt` must be declared by yourself :: `math.h` has already done this.
why: The compiler needs the header, and the linker the library.

Q: If you swap two `#include` lines, the program no longer compiles. What does this tell you?
- [x] One of the header files is not self-contained, or there is a circle :: Yes. Repair it there.
- [ ] The order must be written down in a comment :: This hides the problem.
- [ ] The include guard is missing :: This shows itself in "redefinition", and in any order.
why: Good header files can stand in any order.
```

## Summary [Core]

::: summary
- For pointers and prototypes, a forward declaration is enough: `struct tank;`. This breaks circles and saves dependencies.
- Every header file includes what it needs itself, and nothing more. Then the order does not matter.
- In `tank.c`, `tank.h` comes first. So one notices if something is missing in it.
- The header file is for the compiler, and the library for the linker. That is why `math.h` needs `-lm` as well.
- Dependencies go in one direction only, from top to bottom.

| To do this | Write this |
|---|---|
| announce a type | `struct teacher;` |
| check a header alone | `gcc -fsyntax-only -x c room.h` |
| list the dependencies | `gcc -MM *.c` |
| mathematical functions | `#include <math.h>` and `-lm` at the end |
:::

Types and functions are now cleanly divided. But what about variables? May two files share one? And what does the standard really mean when it speaks of "linkage"? The words `static` and `extern` have come up again and again. In the next chapter, they finally get their full explanation.
