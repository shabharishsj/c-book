# Variadic functions

What does this program print?

```c file=missing.c broken varying-output
#include <stdio.h>

int main(void)
{
    printf("%d apples and %d pears\n", 3);
    return 0;
}
```

```output for=missing.c
3 apples and -874599400 pears
```

```output for=missing.c tool=compiler
missing.c: In function ‘main’:
missing.c:5:28: warning: format ‘%d’ expects a matching ‘int’ argument [-Wformat=]
    5 |     printf("%d apples and %d pears\n", 3);
      |                           ~^
      |                            |
      |                            int
```

Three apples, that is right. But where does the number of the pears come from? Nobody has written it down anywhere. If you start the program again, it can be a different one.

`printf` has read a second argument that does not exist. It could not notice this, because C does not tell a function how many arguments it was given. `printf` only believes what the text says. That GCC warns here is a special service: it knows `printf` by name.

A function with a changing number of arguments is called **variadic**. In this chapter, you write some of your own. The most useful one is a function for messages, which can do everything that `printf` can. You will also see how this belief has already been used to break into computers.

::: goals
- Write a function that takes any number of arguments
- Say why it can never find out by itself how many there are
- Build your own `printf` with `vprintf`, `vfprintf` and `vsnprintf`
- Let the compiler check the calls, with the attribute `format`
- Never use a text from outside as a format
:::

## Three dots [Core]

The header `stdarg.h` has one type and three macros that belong together. Here is a sum of as many numbers as you like:

```c file=sum.c
#include <stdarg.h>
#include <stdio.h>

static int sum(int count, ...)
{
    va_list args;
    int total = 0;

    va_start(args, count);
    for (int i = 0; i < count; i++) {
        int value = va_arg(args, int);

        total += value;
    }
    va_end(args);
    return total;
}

int main(void)
{
    printf("%d\n", sum(2, 10, 20));
    printf("%d\n", sum(5, 1, 2, 3, 4, 5));
    printf("%d\n", sum(0));
    return 0;
}
```

```output for=sum.c
30
15
0
```

| Line | What it does |
|---|---|
| `int count, ...` | after at least one named parameter, three dots: "and then anything may come" |
| `va_list args;` | a variable that remembers where you are in the list |
| `va_start(args, count);` | begin directly after `count`. The second argument is always the *last named parameter* |
| `va_arg(args, int)` | fetch the next one. **You** say which type it has |
| `va_end(args);` | finished. It must stand in the same function as `va_start` |

Follow the first call:

```step-through for=sum.c vars="i, value, total"
13 | the first number has been fetched | i = 0 ; value = 10 ; total = 0
10 | on to the next turn | i = -138002061 ; value = - ; total = 0
13 | va_arg moves on by itself: now it is the second one | i = 0 ; value = 1 ; total = 0
16 | count turns are over, nobody fetches a third one | i = - ; value = - ; total = 15
```

::: mental-model A conveyor belt with parcels
The arguments arrive on a conveyor belt, one after the other, all in the same brown paper. There is no writing on them, and there is no sign "last parcel". `va_arg(args, int)` means: take the next one, and unpack it as an `int`.

If you unpack a `double` as an `int`, you get nonsense. If you reach for a parcel after the last one, your hand catches whatever happens to lie there. The belt itself says nothing.

**Where this breaks down:** on a real belt, you could look into a parcel first. `va_arg` gives you no way to look, and no way back. If you want to go through the list twice, you need a second `va_list`, as you will see below.
:::

### How does the function know when to stop?

It must learn it from its arguments. There are three usual ways:

| Way | Example | Danger |
|---|---|---|
| a number in front | `sum(3, 10, 20, 30)` | the number is wrong |
| a text that describes the list | `printf("%d %s\n", n, name)` | text and list do not match |
| a special value at the end | `join(out, "a", "b", (char *)NULL)` | the end is forgotten |

In all three cases, the *caller* is responsible. If they make a mistake, the behaviour is undefined, and the compiler usually sees nothing.

### Small types do not arrive as small types

For the arguments in the place of the dots, there is no prototype that names a type. So C applies the *default argument promotions*:

| You hand over | It arrives as | You write |
|---|---|---|
| `char`, `short`, `bool` | `int` | `va_arg(args, int)` |
| `float` | `double` | `va_arg(args, double)` |
| `int`, `long`, `double`, pointers | unchanged | `va_arg(args, long)` and so on |

Now you also know why `%f` in `printf` stands for `float` *and* `double`: a `float` never arrives there. For `scanf`, this does not help, because it gets addresses, and an address of a `float` is not promoted. That is why it needs `%f` and `%lf`.

```quiz
Q: `sum(3, 1, 2)` is called with the function from above. What happens?
- [ ] The compiler reports an error :: The dots allow any number of arguments.
- [ ] The result is 3, because only two numbers are there :: The function fetches three.
- [x] The behaviour is undefined :: Yes. The third `va_arg` fetches something that nobody has handed over.
why: The function believes the number in front.
```

## A printf of your own [Core]

Messages of a program should all look the same: first the name, then the severity, then the text. It would be nice to write `log_line("WARN", "battery at %d%%", 8)`. But how do you hand the dots on to `printf`? `printf(format, ...)` does not work.

For this, each function of the `printf` family has a sister with a `v` in front. It takes a finished `va_list` in place of the dots:

| With dots | With `va_list` |
|---|---|
| `printf(format, ...)` | `vprintf(format, args)` |
| `fprintf(stream, format, ...)` | `vfprintf(stream, format, args)` |
| `snprintf(out, size, format, ...)` | `vsnprintf(out, size, format, args)` |
| `scanf`, `fscanf`, `sscanf` | `vscanf`, `vfscanf`, `vsscanf` |

```c file=log.c
#include <stdarg.h>
#include <stdio.h>

__attribute__((format(printf, 2, 3)))
static void log_line(const char *level, const char *format, ...)
{
    va_list args;

    printf("[%-5s] ", level);
    va_start(args, format);
    vprintf(format, args);
    va_end(args);
    printf("\n");
}

int main(void)
{
    log_line("INFO", "started");
    log_line("WARN", "battery at %d%%", 8);
    log_line("ERROR", "%s: %.1f degrees is too hot", "kitchen", 61.25);
    return 0;
}
```

```output for=log.c
[INFO ] started
[WARN ] battery at 8%
[ERROR] kitchen: 61.2 degrees is too hot
```

```flow alt="The call log_line with dots. va_start makes a va_list out of the dots. vprintf takes the format and the va_list and prints."
log_line(level, format, ...) -> va_start: the dots become a va_list -> vprintf(format, args) -> va_end
```

You can use everything that `printf` can do, and have not programmed any of it. The pattern always stays the same: your own beginning, then `va_start`, the `v` function, `va_end`, your own end.

### Let the compiler check it

In front of the function stands a line that you do not know yet:

`__attribute__((format(printf, 2, 3)))`

An **attribute** gives the compiler additional information about a function. This one says: "parameter 2 is a format as for `printf`, and the arguments for it begin with number 3." From now on, GCC checks each call of `log_line` as strictly as one of `printf`:

```c file=checked.c broken varying-output
#include <stdarg.h>
#include <stdio.h>

__attribute__((format(printf, 1, 2)))
static void say(const char *format, ...)
{
    va_list args;

    va_start(args, format);
    vprintf(format, args);
    va_end(args);
}

int main(void)
{
    say("%d degrees\n", 21.5);
    return 0;
}
```

```output for=checked.c tool=compiler
checked.c: In function ‘main’:
checked.c:16:11: warning: format ‘%d’ expects argument of type ‘int’, but argument 2 has type ‘double’ [-Wformat=]
   16 |     say("%d degrees\n", 21.5);
      |          ~^             ~~~~
      |           |             |
      |           int           double
      |          %f
```

```output for=checked.c
818158168 degrees
```

The line is an extension of GCC, and Clang knows it, too. It is not in the C standard. Other compilers may not understand it. In portable projects, it is therefore put into a macro, which is empty for them, as you know it from [Conditional compilation](09-12-conditional-compilation.md).

::: tip Always write this line
A variadic function without this attribute is a function without type checking. Write the line directly when you create such a function, not later. If you have miscounted, and the numbers in `format(printf, 2, 3)` do not fit your parameters, GCC usually tells you at once.
:::

### Building text with vsnprintf

In the same way, you make a function that writes into an array. What it hands back, it takes over from `vsnprintf`: the length that the text would have had.

```c file=build.c
#include <stdarg.h>
#include <stdbool.h>
#include <stdio.h>

/* false if the text did not fit. Then it is cut off. */
__attribute__((format(printf, 3, 4)))
static bool build(char *out, size_t size, const char *format, ...)
{
    va_list args;

    va_start(args, format);

    int length = vsnprintf(out, size, format, args);

    va_end(args);
    return length >= 0 && (size_t)length < size;
}

int main(void)
{
    char name[12] = "";

    for (int number = 9; number <= 2000; number *= 11) {
        bool ok = build(name, sizeof name, "photo%d.jpg", number);

        printf("%-12s %s\n", name, ok ? "" : "(cut off)");
    }
    return 0;
}
```

```output for=build.c
photo9.jpg
photo99.jpg
photo1089.j  (cut off)
```

## Never trust a foreign format [Core]

Look at these two lines. Both print a text that a user has typed:

```c
printf(text);           /* BROKEN - do not copy */
printf("%s", text);
```

As long as the user types `hello`, both do the same. But in the first line, the text is the *format*. What if there is a percent sign in it?

```c file=foreign.c broken varying-output args="'%x %x %x'"
#include <stdio.h>

int main(int argc, char *argv[])
{
    if (argc == 2) {
        printf(argv[1]);
        printf("\n");
    }
    return 0;
}
```

```output for=foreign.c
88ae8698 88ae86b0 a4b12db8
```

```output for=foreign.c tool=compiler
foreign.c: In function ‘main’:
foreign.c:6:9: warning: format not a string literal and no format arguments [-Wformat-security]
    6 |         printf(argv[1]);
      |         ^~~~~~
```

The user has not typed any numbers. `printf` has fetched three arguments that do not exist, and has printed what was lying there: contents of registers and of the stack. There could just as well have been a password.

It gets worse. There is a specifier that does not print, but *writes*: `%n` stores the number of characters printed so far at an address that it takes from the list. The typed text often lies on the stack itself. With enough `%x` in front, `printf` gets as far as this text, and takes its next "address" from there. So the attacker can even choose where to write.

(On Ubuntu, GCC warns without your having to ask. On other systems, you need the option `-Wformat=2`.)

::: bug-story Seven years in the open
FTP is an old way of offering files on the internet. In the year 2000, one of the most widely used programs for this was WU-FTPD. It ran on servers all over the world. On many of them, everybody could log in without a password, in order to download files.

The user sent commands to the server as lines of text. For one of these commands, the server answered by sending the same text back, as a confirmation. For sending answers, WU-FTPD had a function like your `log_line`: first a format, then the arguments. And in one place, the programmer had written the short form:

```c
reply(text);            /* what it was */
reply("%s", text);      /* what it should have been */
```

(The names are simplified here.) So the text of the user was used as the *format*. If somebody sent `hello`, this made no difference. But an attacker could send a text full of `%` signs, with `%n` in it. With it, they could write into the memory of the server, and in the end, run their own commands there, with the highest rights.

According to CERT, a centre for computer security in the United States, the mistake had probably been in the program since 1993. The source code was public, so everybody could have seen it for seven years. But hardly anybody knew that such a line is dangerous. After this case, people searched, and found the same mistake in many other programs.

The repair was five characters long: `"%s",` in front of the text.
:::

The rule is simple, and has no exceptions: **a format is always a string that stands in your source code.** Everything from outside is an argument.

```quiz
Q: Which line is safe if `name` comes from the user?
- [ ] `printf(name);` :: A `%` in the name is enough, and `printf` fetches arguments that do not exist.
- [x] `printf("%s", name);` :: Yes. Here, the format comes from you.
- [ ] `fprintf(stderr, name);` :: The same mistake with another function.
why: `puts(name)` and `fputs(name, stdout)` are also safe. They know no format.
```

::: in-firmware A printf that fits
A complete `printf` needs several kilobytes, and a good deal of stack. That is why many firmware projects have a small version of their own, with only `%d`, `%u`, `%x`, `%s` and `%c`, which sends each character to the serial interface. You will write one in the challenge: about sixty lines.

Some rules for safe firmware, such as MISRA C, forbid variadic functions altogether, because the compiler cannot check the types without help. If you use them only for messages while developing, and with the attribute `format`, you get most of the benefit with little of the risk.
:::

## Mistakes everyone makes [Core]

::: mistake Fetching a type that never arrives
```c file=float.c broken build-only
#include <stdarg.h>
#include <stdio.h>

static double add(int count, ...)
{
    va_list args;
    double total = 0.0;

    va_start(args, count);
    for (int i = 0; i < count; i++) {
        total += va_arg(args, float);
    }
    va_end(args);
    return total;
}

int main(void)
{
    printf("%.1f\n", add(2, 1.5, 2.5));
    return 0;
}
```

```output for=float.c tool=compiler
In file included from float.c:1:
float.c: In function ‘add’:
float.c:11:31: warning: ‘float’ is promoted to ‘double’ when passed through ‘...’
   11 |         total += va_arg(args, float);
      |                               ^
float.c:11:31: note: (so you should pass ‘double’ not ‘float’ to ‘va_arg’)
float.c:11:31: note: if this code is reached, the program will abort
```

**What you see:** GCC warns, and says itself that the program will end if this line is reached.

**Why:** a `float` becomes a `double` on the way. So there can never be a `float` on the belt.

**Fixed:** `va_arg(args, double)`

**How to avoid it:** with `va_arg`, never write `float`, `char`, `short` or `bool`.
:::

::: mistake An int where a double is expected
```c file=int-for-double.c broken varying-output
#include <stdarg.h>
#include <stdio.h>

static double add(int count, ...)
{
    va_list args;
    double total = 0.0;

    va_start(args, count);
    for (int i = 0; i < count; i++) {
        total += va_arg(args, double);
    }
    va_end(args);
    return total;
}

int main(void)
{
    printf("%.1f\n", add(2, 1, 2));     /* 1 and 2 are ints */
    return 0;
}
```

```output for=int-for-double.c
0.0
```

**What you see:** not 3.0, and no warning. The behaviour is undefined.

**Why:** with a normal function, the prototype turns 1 into 1.0. In the place of the dots, there is no prototype that could do this. The 1 arrives as an `int`.

**Fixed:** `add(2, 1.0, 2.0)`

**How to avoid it:** if all arguments have the same type, do not write a variadic function at all, but one that takes an array: `double add(int count, const double *list)`. The call is then `add(2, (double[]){1, 2})`, and in the braces, everything is converted to `double` and checked.
:::

Some shorter ones:

- **Forgetting `va_end`.** With GCC on a PC, nothing happens. Undefined behaviour it is all the same.
- **`NULL` as the end mark.** `NULL` may be a simple `0`, and that is an `int`, not a pointer. Write `(char *)NULL`.
- **Using a `va_list` twice.** After `vprintf(format, args)`, its content is used up. For a second time, you need `va_copy`.
- **`size_t` with `%d`.** It has a different size on the belt. Then the arguments after it are wrong, too.

::: wondering
**Why must there be at least one named parameter?** In C17, `va_start` needs it, so that it knows where the dots begin. C23 has dropped this rule.

**Can I call a variadic function with an array as the list?** No, there is no portable way. That is why good libraries offer two versions: one with dots, and one with a `va_list` or an array.

**What is the difference from the macros with `...`?** In [Clever macros](09-11-clever-macros.md), the preprocessor hands on *text*. Here, the program hands on *values* while it runs. The two work well together: a macro can add `__FILE__` and `__LINE__`, and then call `log_line`.
:::

## Twice through the list: va_copy [Deeper]

How long must an array be so that a text fits exactly? `vsnprintf` with size 0 tells you. But after this first call, the `va_list` is used up. `va_copy` makes a second one beforehand:

```c file=new-text.c
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>

/* The finished text, in memory from malloc. The caller frees it. */
__attribute__((format(printf, 1, 2)))
static char *new_text(const char *format, ...)
{
    va_list args;
    va_list again;

    va_start(args, format);
    va_copy(again, args);

    int length = vsnprintf(NULL, 0, format, args);
    char *text = length < 0 ? NULL : malloc((size_t)length + 1);

    if (text != NULL) {
        vsnprintf(text, (size_t)length + 1, format, again);
    }
    va_end(again);
    va_end(args);
    return text;
}

int main(void)
{
    char *text = new_text("%s has %d messages", "Ada", 12);

    if (text == NULL) {
        return 1;
    }
    printf("[%s]\n", text);
    free(text);
    return 0;
}
```

```output for=new-text.c
[Ada has 12 messages]
```

Each `va_list` needs a `va_end` of its own, also the copied one. The GNU library has exactly this function under the name `asprintf`.

### Which file, which line?

With a macro in front, each message also says where it comes from:

```c file=where.c
#include <stdarg.h>
#include <stdio.h>

#define TRACE(...) trace(__FILE__, __LINE__, __VA_ARGS__)

__attribute__((format(printf, 3, 4)))
static void trace(const char *file, int line, const char *format, ...)
{
    va_list args;

    printf("%s:%d: ", file, line);
    va_start(args, format);
    vprintf(format, args);
    va_end(args);
    printf("\n");
}

int main(void)
{
    TRACE("start");
    TRACE("x = %d, y = %d", 3, 4);
    return 0;
}
```

```output for=where.c
where.c:20: start
where.c:21: x = 3, y = 4
```

## The exact rules [Expert]

- If `va_arg` names a type that is not compatible with the real one (after the promotions), the behaviour is undefined. There are two exceptions: signed and unsigned versions of the same type, if the value fits into both, and `void *` with a pointer to a character type.
- The last named parameter must not be an array or a function, and not of a type that is changed by the promotions. So `static void f(char c, ...)` is wrong.
- A variadic function must have a prototype that is visible at the call. Otherwise, the behaviour is undefined.
- If you hand a `va_list` to a function that uses `va_arg` on it, nobody knows afterwards how far it has got. The only thing allowed is `va_end`. If you hand over its *address*, you may go on using it.
- On x86-64 under Linux, the first arguments are in registers, and the rest on the stack. `va_start` therefore creates a small structure that keeps track of both. The caller also hands over, in a register, how many floating-point registers it has used. A normal call does not do this. So calling a variadic function without its prototype can go wrong in surprising ways.
- In C23, `va_start(args)` needs only one argument, and `void f(...)` without a named parameter is allowed.
- GCC also has `__attribute__((sentinel))`: it warns if a list does not end with a null pointer.
- The `%n` specifier is switched off or restricted in some libraries, for example in Microsoft's.

## Exercises [Core]

Save your answers in `my-work/10-10/`, and check them from there with
`python3 ../../tools/try.py 10-10 1`.

::: exercise 1 Predict, then change
What does this program print?

```c file=ex1-start.c
#include <stdarg.h>
#include <stdio.h>

static int mystery(int first, ...)
{
    va_list args;
    int result = 0;

    va_start(args, first);
    for (int n = first; n != 0; n = va_arg(args, int)) {
        result = n;
    }
    va_end(args);
    return result;
}

int main(void)
{
    printf("%d\n", mystery(4, 9, 2, 0));
    printf("%d\n", mystery(5, 0, 7, 0));
    return 0;
}
```

```output for=ex1-start.c predict
2
5
```

Save it as `ex1.c`. Change the function so that it hands back the *largest* number, and rename it to `largest`. The two calls stay the same (except for the name), and the program prints `9` and `5`.

::: hint
In which of the three ways does this function know where the list ends?
:::

::: solution
```c file=ex1.c
#include <stdarg.h>
#include <stdio.h>

/* The largest of the numbers. The list ends with 0. */
static int largest(int first, ...)
{
    va_list args;
    int result = first;

    va_start(args, first);
    for (int n = first; n != 0; n = va_arg(args, int)) {
        if (n > result) {
            result = n;
        }
    }
    va_end(args);
    return result;
}

int main(void)
{
    printf("%d\n", largest(4, 9, 2, 0));
    printf("%d\n", largest(5, 0, 7, 0));
    return 0;
}
```

```output for=ex1.c
9
5
```

In the second call, the 7 is never read, because the 0 before it already ends the list. This is the weakness of an end mark: it must be a value that cannot occur in the list.
:::
:::

::: exercise 2 Complete the joiner
`join` should join any number of strings into one, with a separator between them. The list ends with `(char *)NULL`. If there is not enough room, it hands back `false`. Complete it, and save the program as `ex2.c`.

```c file=ex2-starter.c starter
#include <assert.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

/* Adds piece to the string in out. false if there is no room. */
static bool add(char *out, size_t size, const char *piece)
{
    size_t used = strlen(out);

    if (strlen(piece) >= size - used) {
        return false;
    }
    strcpy(out + used, piece);
    return true;
}

/* join(out, size, "/", "a", "b", (char *)NULL) gives "a/b". */
static bool join(char *out, size_t size, const char *separator, ...)
{
    /* your code here */
    out[0] = '\0';
    return add(out, size, separator);
}

int main(void)
{
    char out[16] = "";

    assert(join(out, sizeof out, "/", "home", "ada", "notes", (char *)NULL));
    assert(strcmp(out, "home/ada/notes") == 0);
    assert(join(out, sizeof out, ", ", "one", (char *)NULL));
    assert(strcmp(out, "one") == 0);
    assert(join(out, sizeof out, ", ", (char *)NULL));
    assert(strcmp(out, "") == 0);
    assert(!join(out, sizeof out, "-", "much", "too", "long", "text", (char *)NULL));
    printf("All tests passed.\n");
    return 0;
}
```

::: hint
The type for `va_arg` is `const char *`. Go on until it gives `NULL`.
:::

::: hint
The separator comes in front of every piece except for the first one. A `bool first` helps. And do not forget `va_end`, also if there is no room.
:::

::: solution
```c file=ex2.c
#include <assert.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

/* Adds piece to the string in out. false if there is no room. */
static bool add(char *out, size_t size, const char *piece)
{
    size_t used = strlen(out);

    if (strlen(piece) >= size - used) {
        return false;
    }
    strcpy(out + used, piece);
    return true;
}

/* join(out, size, "/", "a", "b", (char *)NULL) gives "a/b". */
static bool join(char *out, size_t size, const char *separator, ...)
{
    va_list args;
    bool ok = true;
    bool first = true;

    out[0] = '\0';
    va_start(args, separator);
    for (const char *piece = va_arg(args, const char *); ok && piece != NULL;
         piece = va_arg(args, const char *)) {
        ok = (first || add(out, size, separator)) && add(out, size, piece);
        first = false;
    }
    va_end(args);
    return ok;
}

int main(void)
{
    char out[16] = "";

    assert(join(out, sizeof out, "/", "home", "ada", "notes", (char *)NULL));
    assert(strcmp(out, "home/ada/notes") == 0);
    assert(join(out, sizeof out, ", ", "one", (char *)NULL));
    assert(strcmp(out, "one") == 0);
    assert(join(out, sizeof out, ", ", (char *)NULL));
    assert(strcmp(out, "") == 0);
    assert(!join(out, sizeof out, "-", "much", "too", "long", "text", (char *)NULL));
    printf("All tests passed.\n");
    return 0;
}
```

```output for=ex2.c
All tests passed.
```
:::
:::

::: exercise 3 Repair the average
The program should print `2.5` and `0.0`. It has five mistakes. Not all of them are in the function. Save it as `ex3.c`.

```c file=ex3-starter.c starter
#include <stdarg.h>
#include <stdio.h>

/* The average of count numbers. 0 if there are none. */
static double average(int count, ...)
{
    va_list args;
    int total = 0;

    va_start(args, count);
    for (int i = 0; i <= count; i++) {
        total += (int)va_arg(args, double);
    }
    return total / (double)count;
}

int main(void)
{
    printf("%.1f\n", average(3, 1, 2.5, 4));
    printf("%.1f\n", average(0));
    return 0;
}
```

::: hint
How often does the loop fetch something? And what is missing at the end of the function?
:::

::: hint
Look at the first call. Which of the three numbers are `double`s? And what is 0 divided by 0?
:::

::: solution
```c file=ex3.c
#include <stdarg.h>
#include <stdio.h>

/* The average of count numbers, all of them double. 0 if there are none. */
static double average(int count, ...)
{
    va_list args;
    double total = 0.0;

    if (count <= 0) {
        return 0.0;
    }
    va_start(args, count);
    for (int i = 0; i < count; i++) {
        total += va_arg(args, double);
    }
    va_end(args);
    return total / count;
}

int main(void)
{
    printf("%.1f\n", average(3, 1.0, 2.5, 4.0));
    printf("%.1f\n", average(0));
    return 0;
}
```

```output for=ex3.c
2.5
0.0
```

The five: `<=` fetches one too many; no `va_end`; the call with `1` and `4`, which are `int`s; the division by 0 without any numbers; and `total` as an `int`, which cut off each number.
:::
:::

::: exercise 4 From an empty file
Often, a text is built piece by piece, and nobody wants to check the room each time. Write `ex4.c` with this structure and this function:

```c
struct text {
    char data[32];
    size_t used;                        /* letters without the end mark */
    bool full;                          /* something did not fit */
};

static void append(struct text *t, const char *format, ...);
```

- `append` adds text at the end, with formats as in `printf`.
- If it does not fit completely, `full` becomes `true`, and the text stays as it was *before* this call. From then on, all further calls do nothing.
- `data` is always a valid string.

This `main` should run with it, without a single warning:

```
int main(void)
{
    struct text t = {.used = 0};

    append(&t, "%d", 1);
    for (int i = 2; i <= 6; i++) {
        append(&t, " + %d", i);
    }
    append(&t, " = %.1f", 21.0);
    printf("[%s] %zu %s\n", t.data, t.used, t.full ? "full" : "ok");
    append(&t, "!");
    append(&t, "?");
    printf("[%s] %zu %s\n", t.data, t.used, t.full ? "full" : "ok");
    return 0;
}
```

The output:

```
[1 + 2 + 3 + 4 + 5 + 6 = 21.0] 28 ok
[1 + 2 + 3 + 4 + 5 + 6 = 21.0!?] 30 ok
```

Then add a third part to `main`: `append(&t, "%s", "much more text");`, and print the same line once more. The text must be unchanged, and the last word is `full`.

::: hint
`vsnprintf(t->data + t->used, room, format, args)`, with `room = sizeof t->data - t->used`. What does its result say about whether everything did fit?
:::

::: hint
If it did not fit, a part of the new text is already there. How do you remove it again? With one single assignment.
:::

::: solution
```c file=ex4.c
#include <stdarg.h>
#include <stdbool.h>
#include <stdio.h>

struct text {
    char data[32];
    size_t used;                        /* letters without the end mark */
    bool full;                          /* something did not fit */
};

__attribute__((format(printf, 2, 3)))
static void append(struct text *t, const char *format, ...)
{
    size_t room = sizeof t->data - t->used;
    va_list args;

    if (t->full) {
        return;
    }
    va_start(args, format);

    int length = vsnprintf(t->data + t->used, room, format, args);

    va_end(args);
    if (length < 0 || (size_t)length >= room) {
        t->data[t->used] = '\0';        /* take the half piece away again */
        t->full = true;
    } else {
        t->used += (size_t)length;
    }
}

int main(void)
{
    struct text t = {.used = 0};

    append(&t, "%d", 1);
    for (int i = 2; i <= 6; i++) {
        append(&t, " + %d", i);
    }
    append(&t, " = %.1f", 21.0);
    printf("[%s] %zu %s\n", t.data, t.used, t.full ? "full" : "ok");
    append(&t, "!");
    append(&t, "?");
    printf("[%s] %zu %s\n", t.data, t.used, t.full ? "full" : "ok");
    append(&t, "%s", "much more text");
    printf("[%s] %zu %s\n", t.data, t.used, t.full ? "full" : "ok");
    return 0;
}
```

```output for=ex4.c
[1 + 2 + 3 + 4 + 5 + 6 = 21.0] 28 ok
[1 + 2 + 3 + 4 + 5 + 6 = 21.0!?] 30 ok
[1 + 2 + 3 + 4 + 5 + 6 = 21.0!?] 30 full
```

This way of handling errors is very pleasant for the caller: they write ten calls without a single check, and ask only once at the end whether everything went well. Streams with `ferror` work in the same way.
:::
:::

::: challenge 5 A tiny printf
Write `tiny_printf` for a chip that has only one function for output: `static void put(char c)`. (Here, it calls `putchar`.) No other function from `stdio.h` is allowed in it.

It knows `%d` (`int`), `%u` (`unsigned`), `%x` (`unsigned`, hexadecimal with small letters), `%c`, `%s` and `%%`. For anything else after a `%`, it prints the `%` and the character itself. A single `%` at the very end is printed as it is.

Test it with this `main`:

```
int main(void)
{
    tiny_printf("%d %d %d\n", 0, -42, INT_MIN);
    tiny_printf("%u 0x%x\n", 4294967295u, 0xBEEFu);
    tiny_printf("%s, %c, 100%%\n", "text", 'z');
    tiny_printf("%q %\n");
    return 0;
}
```

::: hint
A helper for numbers without a sign: `put_unsigned(unsigned n, unsigned base)`. It collects the digits in a small array, because they come out from back to front.
:::

::: hint
For `INT_MIN`, `-n` is an overflow. Convert first, and then turn the sign round: `0u - (unsigned)n`.
:::

::: hint
Do not give this function the attribute `format`: `%q` would then be reported, and rightly so.
:::

::: solution
```c file=ex5.c
#include <limits.h>
#include <stdarg.h>
#include <stdio.h>

static void put(char c)
{
    putchar(c);
}

static void put_string(const char *s)
{
    while (*s != '\0') {
        put(*s++);
    }
}

static void put_unsigned(unsigned n, unsigned base)
{
    char digits[32] = "";               /* enough for base 2 as well */
    int count = 0;

    do {
        digits[count++] = "0123456789abcdef"[n % base];
        n /= base;
    } while (n != 0);
    while (count > 0) {
        put(digits[--count]);
    }
}

static void put_signed(int n)
{
    if (n < 0) {
        put('-');
        put_unsigned(0u - (unsigned)n, 10);
    } else {
        put_unsigned((unsigned)n, 10);
    }
}

static void tiny_printf(const char *format, ...)
{
    va_list args;

    va_start(args, format);
    for (const char *p = format; *p != '\0'; p++) {
        if (*p != '%' || p[1] == '\0') {
            put(*p);
            continue;
        }
        p++;
        switch (*p) {
        case 'd':
            put_signed(va_arg(args, int));
            break;
        case 'u':
            put_unsigned(va_arg(args, unsigned), 10);
            break;
        case 'x':
            put_unsigned(va_arg(args, unsigned), 16);
            break;
        case 'c':
            put((char)va_arg(args, int));
            break;
        case 's':
            put_string(va_arg(args, const char *));
            break;
        case '%':
            put('%');
            break;
        default:
            put('%');
            put(*p);
            break;
        }
    }
    va_end(args);
}

int main(void)
{
    tiny_printf("%d %d %d\n", 0, -42, INT_MIN);
    tiny_printf("%u 0x%x\n", 4294967295u, 0xBEEFu);
    tiny_printf("%s, %c, 100%%\n", "text", 'z');
    tiny_printf("%q %\n");
    return 0;
}
```

```output for=ex5.c
0 -42 -2147483648
4294967295 0xbeef
text, z, 100%
%q %
```

The last line contains `%` and then `\n`. Because the new line is an unknown character after a `%`, both are printed.

Exchange `put` for a function that writes to a register, and you have a `printf` for a microcontroller. You will do this in Part 17.
:::
:::

## Quiz [Core]

```quiz
Q: How does a variadic function find out how many arguments it was given?
- [ ] `va_start` counts them :: `va_start` only knows where they begin.
- [ ] `sizeof` of the `va_list` :: This is the size of the helper variable.
- [x] Not at all. The caller has to tell it in some way :: Yes: by a number, a format or an end mark.
why: C does not hand over any information about it.

Q: You call `f(2, c, x)` with `char c` and `float x`, and `f` is variadic after the first parameter. What does it fetch?
- [ ] `va_arg(args, char)` and `va_arg(args, float)` :: These types never arrive.
- [x] `va_arg(args, int)` and `va_arg(args, double)` :: Yes. Small types are promoted on the way.
- [ ] `va_arg(args, int)` and `va_arg(args, float)` :: The `float` has also been turned into something larger.
why: In the place of the dots, the default argument promotions apply.

Q: What is `vfprintf` for?
- [ ] It checks the format before printing :: No function does this while the program runs.
- [ ] It is a faster `fprintf` :: Both do the same work.
- [x] It takes a `va_list`, so your own variadic function can use it :: Yes.
why: The dots cannot be handed on directly. A `va_list` can.

Q: What does `__attribute__((format(printf, 2, 3)))` do?
- [x] The compiler checks each call like one of `printf` :: Yes. Parameter 2 is the format, and the arguments begin at 3.
- [ ] It turns the function into a copy of `printf` :: The function does what you have written.
- [ ] It limits the function to 2 or 3 arguments :: The numbers are places in the parameter list.
why: It changes nothing in the program, only in the warnings.

Q: A server sends back the text of the user with `fprintf(out, text)`. What is the danger?
- [ ] Only that special characters look strange :: That would be harmless.
- [ ] None, because `text` is only read :: `%n` writes, and `%s` follows addresses that are none.
- [x] A `%x` shows memory, and a `%n` changes it :: Yes. The text becomes a program for `printf`.
why: `fprintf(out, "%s", text)` is right.
```

## Summary [Core]

::: summary
- `...` after a named parameter allows any number of arguments. `va_start`, `va_arg` and `va_end` go through them.
- The function learns neither the number nor the types. The caller must tell it by a number, a format or an end mark.
- `char` and `short` arrive as `int`, `float` as `double`. Nothing else is converted.
- With `vprintf`, `vfprintf` and `vsnprintf`, you build your own functions for messages.
- The attribute `format` lets GCC check the calls.
- A format always comes from your source code, never from outside.
- For a list of equal types, an array is the better choice.

| To do this | Write this |
|---|---|
| declare | `void log_line(const char *format, ...);` |
| start and end | `va_start(args, format);` ... `va_end(args);` |
| fetch the next one | `int n = va_arg(args, int);` |
| hand on to `printf` | `vprintf(format, args);` |
| into an array | `vsnprintf(out, size, format, args);` |
| second time through | `va_copy(again, args);` ... `va_end(again);` |
| let it be checked | `__attribute__((format(printf, 1, 2)))` |
| print a foreign text | `printf("%s", text);` |
:::

Only a few headers of the library are left that you have not seen from the inside. They are rare guests in ordinary programs. But one of them can calculate the square root of -1, another one can tell the processor to round differently, and the third picks the right function for a type all by itself. You will get to know them in the next chapter, and paint one of the most famous pictures of mathematics with them.
