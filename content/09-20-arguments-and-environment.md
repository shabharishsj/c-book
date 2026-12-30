# Arguments and environment

A folder contains two small text files. You want to see both, so you ask `cat` to print everything:

```console setup="mkdir box; cd box; printf 'buy milk\n' > shopping.txt; printf 'call Eva\n' > ./-n"
$ ls
-n  shopping.txt
$ cat *
     1	buy milk
```

Where is the note about Eva? And why does the line about the milk have a number?

The second file is called `-n`. The shell replaced `*` with the two names, and `cat` received exactly the same texts as if you had typed `cat -n shopping.txt`. To `cat`, `-n` means "number the lines". So it took this text as an instruction, and never opened the file with this name. It has no way of knowing that this `-n` came from a file name.

A program does not see what you typed. It sees a list of texts, and has to decide for itself what each one means. In this chapter, you learn to write the part of a program that does this. After that, you meet a second list that every program receives as well, although nobody typed it: the environment.

::: goals
- Say what the shell does to a line before your program sees it
- Read options, values and names in any sensible order, and refuse the rest with a useful message
- Read environment variables, and know when they are missing
- Decide which setting wins if there are several
:::

## What arrives in the program [Core]

You know `argc` and `argv` from [Pointers to pointers](06-06-pointers-to-pointers.md). This program shows them with brackets, so that you can see where each text begins and ends:

```c file=show.c args="one two"
#include <stdio.h>

int main(int argc, char *argv[])
{
    for (int i = 1; i < argc; i++) {
        printf("%d [%s]\n", i, argv[i]);
    }
    return 0;
}
```

```output for=show.c
1 [one]
2 [two]
```

The loop begins at 1, because `argv[0]` is the name of the program. Now try some more difficult lines:

```console setup="gcc -std=c17 show.c -o show; touch a.txt b.txt"
$ ./show one    two
1 [one]
2 [two]
$ ./show "one    two"
1 [one    two]
$ ./show *.txt
1 [a.txt]
2 [b.txt]
$ ./show "*.txt"
1 [*.txt]
$ ./show ""
1 []
$ ./show $((3 + 4)) 5 > out.txt
$ cat out.txt
1 [7]
2 [5]
```

Look at each pair. The shell works on the line first:

- It splits the line at spaces. Several spaces count as one.
- Quotes keep a text together, and are then removed. The program never sees them. Single quotes, `'one two'`, do the same as double ones, and are even stricter: between them, the shell changes nothing at all.
- `*.txt` becomes the list of matching files. In quotes, it stays as it is.
- `""` is an argument too: an empty one. Your program must be able to live with it.
- `$((3 + 4))` is calculated by the shell. The program gets the result, 7.
- `> out.txt` is not an argument at all. The shell has opened the file, and connected `stdout` to it.

::: mental-model A secretary opens the post
You dictate a line. The shell is the secretary: it cuts the line into separate slips of paper, looks up abbreviations such as `*`, and puts the slips on the desk of the program, one behind the other. The program gets only the slips. It cannot ask what you said word for word.

**Where this breaks down:** a good secretary would notice that a slip looks strange. The shell passes on everything, also a file name that looks like an option.
:::

::: tip Not sure what a program gets?
Put `./show` in front of the rest of the line. It is a real tool for finding mistakes: many problems "in the program" turn out to be quotes that are missing in the shell.
:::

## The usual language of options [Core]

C has no rule about what arguments mean. But nearly all programs on Linux follow the same habits, and people expect them:

| Form | Meaning | Example |
|---|---|---|
| `-v` | short option, a switch: on or off | `ls -l` |
| `-n 3` | short option with a value | `head -n 3` |
| `--help` | long option, easier to read | `gcc --help` |
| `--name=value` | long option with a value | `ls --width=40` |
| `name.txt` | everything else: what to work on | `cat name.txt` |
| `--` | end of the options; whatever follows is a name | `cat -- -n` |

The last line is the way out of the problem at the start:

```console setup="mkdir box; cd box; printf 'buy milk\n' > shopping.txt; printf 'call Eva\n' > ./-n"
$ cat -- *
call Eva
buy milk
$ cat ./*
call Eva
buy milk
```

The second command works as well. `./-n` means the same file, but does not begin with a dash.

## Reading options step by step [Core]

Here is a small program that prints texts. `-n NUMBER` repeats them, `-u` turns them into capital letters, and `--` ends the options:

```c file=say.c args="-n 2 -u hello"
#include <ctype.h>
#include <errno.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { MAX_TIMES = 100, WRONG_USE = 2 };

struct options {
    int times;
    bool upper;
};

/* Only a whole number from low to high counts. */
static bool parse_int(const char *text, int low, int high, int *result)
{
    char *end = NULL;

    errno = 0;
    long value = strtol(text, &end, 10);

    if (end == text || *end != '\0' || errno != 0 || value < low || value > high) {
        return false;
    }
    *result = (int)value;
    return true;
}

/* Hands back the index of the first text that is not an option, or -1. */
static int read_options(int argc, char *argv[], struct options *o)
{
    int i = 1;

    while (i < argc && argv[i][0] == '-' && argv[i][1] != '\0') {
        if (strcmp(argv[i], "--") == 0) {
            return i + 1;
        }
        if (strcmp(argv[i], "-u") == 0) {
            o->upper = true;
        } else if (strcmp(argv[i], "-n") == 0) {
            i++;                                /* the value is the next text */
            if (i >= argc || !parse_int(argv[i], 1, MAX_TIMES, &o->times)) {
                fprintf(stderr, "say: -n needs a number from 1 to %d\n", MAX_TIMES);
                return -1;
            }
        } else {
            fprintf(stderr, "say: unknown option %s\n", argv[i]);
            return -1;
        }
        i++;
    }
    return i;
}

static void print_text(const char *text, bool upper)
{
    for (; *text != '\0'; text++) {
        putchar(upper ? toupper((unsigned char)*text) : *text);     /* from ctype.h */
    }
    putchar('\n');
}

int main(int argc, char *argv[])
{
    struct options o = {.times = 1};
    int first = read_options(argc, argv, &o);

    if (first < 0 || first >= argc) {
        fprintf(stderr, "Usage: say [-n NUMBER] [-u] [--] TEXT...\n");
        return WRONG_USE;
    }
    for (int round = 0; round < o.times; round++) {
        for (int i = first; i < argc; i++) {
            print_text(argv[i], o.upper);
        }
    }
    return 0;
}
```

```output for=say.c
HELLO
HELLO
```

```output for=say.c args="-- -u"
-u
```

```output for=say.c args="-n lots hello" exit=2
say: -n needs a number from 1 to 100
Usage: say [-n NUMBER] [-u] [--] TEXT...
```

Follow `read_options` for `-n 2 -u hello`:

```step-through for=say.c vars="i, argc, o->times, o->upper"
35 | is argv[1], "-n", an option? Yes | i = 1 ; argc = 5 ; o->times = 1 ; o->upper = false
42 | the value stands one place further on, and `parse_int` stores the 2 in `o->times` | i = 1 ; argc = 5 ; o->times = 1 ; o->upper = false
51 | on to the next text | i = 2 ; argc = 5 ; o->times = 2 ; o->upper = false
35 | is argv[3], "-u", an option? Yes | i = 3 ; argc = 5 ; o->times = 2 ; o->upper = false
40 | a switch needs no value | i = 3 ; argc = 5 ; o->times = 2 ; o->upper = false
51 | on to the next text | i = 3 ; argc = 5 ; o->times = 2 ; o->upper = true
35 | "hello" has no dash: the loop ends | i = 4 ; argc = 5 ; o->times = 2 ; o->upper = true
53 | here begin the texts | i = 4 ; argc = 5 ; o->times = 2 ; o->upper = true
```

Four details are worth copying:

- **`i >= argc` is checked after `i++`.** If somebody types only `./say -n`, there is no value.
- **A single `-` is not an option.** The test for `argv[i][1] != '\0'` lets it through as a text. Many programs use `-` for "read from the keyboard, or from whatever is connected to `stdin`".
- **Start values come first.** `struct options o = {.times = 1};` is the behaviour without any option. (`upper` is not named, and so it is `false`.)
- **An unknown option is an error.** If you ignored it, a typing mistake such as `-U` would go unnoticed.

### A message that helps

If the call was wrong, say three things: *who* is speaking (`say:`), *what* is wrong, and *how* it would be right. The **usage line** has a small language of its own: square brackets mean "may be left out", capital letters mean "put your own value here", and three dots mean "one or more".

The message goes to `stderr`, and the program ends with a value that is not 0. Many tools use 2 for "called in the wrong way", and 1 for "called correctly, but it did not work". This is a habit, not a rule. `grep`, for example, gives 1 if it has found nothing.

If the user *asks* for help with `--help`, this is not an error. Then the text belongs on `stdout`, and the program ends with 0.

```quiz
Q: Somebody types `./say -n "2 3" hello`. What does `parse_int` get, and what happens?
- [ ] It gets `2`, and the text is printed twice :: The quotes keep `2 3` together as one text.
- [x] It gets `2 3`, and refuses it :: Yes. After the 2, there is a space and not the end of the text.
- [ ] It gets `"2 3"` with the quotes, and refuses it :: The shell has removed the quotes.
why: Quotes tell the shell what belongs together. The program never sees them.
```

## The environment [Core]

Next to its arguments, every program gets a second list: the **environment**. It consists of texts in the form `NAME=value`, called **environment variables**. The shell hands the list to every program it starts. The command `env` prints it. Here, `grep` picks out the four lines that begin (`^`) with one of these names (`|` means "or"), and `sort` puts them in order:

```console setup="export HOME=/home/ada LANG=C.UTF-8 PATH=/usr/local/bin:/usr/bin:/bin TERM=xterm"
$ env | grep -E '^(HOME|LANG|PATH|TERM)=' | sort
HOME=/home/ada
LANG=C.UTF-8
PATH=/usr/local/bin:/usr/bin:/bin
TERM=xterm
```

Without the `grep`, you see many more. Yours will have other values. `HOME` is your home folder. `PATH` lists the folders in which the shell looks for programs, separated by colons. That is why `ls` works without a path, but your own program needs `./` in front: the current folder is normally not in that list.

In C, `getenv` from `stdlib.h` asks for one value:

```c file=greet.c
#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    const char *name = getenv("GREET_NAME");

    if (name == NULL) {
        printf("GREET_NAME is not set.\n");
    } else if (name[0] == '\0') {
        printf("GREET_NAME is set, but empty.\n");
    } else {
        printf("Hello, %s!\n", name);
    }
    return 0;
}
```

```output for=greet.c
GREET_NAME is not set.
```

`getenv` hands back `NULL` if there is no such variable. "Not set" and "set, but empty" are two different things. Often, you want to treat both in the same way, but decide it on purpose.

Now set the variable, in three ways:

```console setup="gcc -std=c17 greet.c -o greet"
$ GREET_NAME=Ada ./greet
Hello, Ada!
$ ./greet
GREET_NAME is not set.
$ GREET_NAME=Alan
$ ./greet
GREET_NAME is not set.
$ export GREET_NAME
$ ./greet
Hello, Alan!
$ unset GREET_NAME
$ ./greet
GREET_NAME is not set.
```

Go through it from the top:

1. `NAME=value` *in front of* a command holds for this one command only. The next call knows nothing of it.
2. `GREET_NAME=Alan` as a line of its own creates a variable of the *shell*. Your program does not see it.
3. `export` puts it into the environment. From now on, every program that this shell starts gets it, until you close the terminal or use `unset`. You can also do both in one line: `export GREET_NAME=Alan`.

### Everybody gets a copy

The program that starts another one hands over a *copy* of its environment. After that, the two have nothing to do with each other any more. If a program changes its environment, the shell that started it never hears of it.

To watch this, you need one more piece of the language of the shell: `$CITY` in a line is replaced by the value of the variable `CITY`, also between double quotes. The program below changes its own copy, and then starts a second shell that prints the value:

```c file=change.c std=gnu17 quiet
#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    if (setenv("CITY", "Paris", 1) != 0) {          /* 1: replace an old value */
        perror("setenv");
        return 1;
    }
    printf("in the program: %s\n", getenv("CITY"));
    return system("echo \"in a new program: $CITY\"") == 0 ? 0 : 1;
}
```

```console setup="gcc -std=gnu17 change.c -o change"
$ export CITY=Rome
$ ./change
in the program: Paris
in a new program: Paris
$ echo "in the shell: $CITY"
in the shell: Rome
```

`setenv(name, value, replace)` sets a variable. If the last number is 0, a value that exists already stays as it is. It returns 0 if it worked.

The program saw Paris, and so did the new shell that it started with `system`. (This function from `stdlib.h` hands a line to a shell and waits until it has finished.) But your shell still says Rome. Copies are passed down, and nothing comes back up.

`setenv` and `unsetenv` belong to POSIX and not to standard C. That is why this file is compiled with `-std=gnu17`: C17 together with the usual additions of Linux. You know this from [Conditional compilation](09-12-conditional-compilation.md).

The same is true for the folder in which one is at the moment, the *working directory*. Each program has its own, and gets it as a copy from the one that starts it. This explains why `cd` cannot be an ordinary program. A program that changed it would change only its own. So the shell has to do it itself.

## Which setting wins? [Core]

A setting can come from several places: an argument, an environment variable, a settings file, or a fixed value in the program. If two of them disagree, there is a usual order. The closer it is to this one call, the stronger:

```layers alt="Four places for a setting, strongest first: argument, environment variable, settings file, start value in the program."
Argument, the strongest | `-n 3` | for this one call
Environment | `SAY_TIMES=3` | for this terminal, or this script
Settings file | `times = 3` | for this user or this computer
Start value, the weakest | `.times = 1` | if nobody has said anything
```

In the program, you go through it from the bottom to the top. Each step may overwrite the one before. Look at `times` in the next program. It begins with 1. If the variable has a good value, `parse_int` writes this value into `times`. After that, the argument does the same. If a value is wrong, `parse_int` changes nothing. (This small program has no settings file. It would come in between, before the variable.)

```c file=order.c env="SAY_TIMES=5" args="3"
#include <errno.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

static bool parse_int(const char *text, int low, int high, int *result)
{
    char *end = NULL;

    errno = 0;
    long value = strtol(text, &end, 10);

    if (end == text || *end != '\0' || errno != 0 || value < low || value > high) {
        return false;
    }
    *result = (int)value;
    return true;
}

int main(int argc, char *argv[])
{
    int times = 1;                                      /* the start value */
    const char *text = getenv("SAY_TIMES");

    if (text != NULL && !parse_int(text, 1, 100, &times)) {
        fprintf(stderr, "order: SAY_TIMES=%s is not usable, ignored\n", text);
    }
    if (argc > 1 && !parse_int(argv[1], 1, 100, &times)) {
        fprintf(stderr, "order: %s is not a number from 1 to 100\n", argv[1]);
        return 2;
    }
    printf("times: %d\n", times);
    return 0;
}
```

```output for=order.c
times: 3
```

```output for=order.c env="SAY_TIMES=5" args=""
times: 5
```

```output for=order.c env="SAY_TIMES=many" args=""
order: SAY_TIMES=many is not usable, ignored
times: 1
```

A wrong *argument* ends the program, because the user is sitting there and can correct it at once. A wrong *variable* was perhaps set months ago. Here, the program says so and goes on. For a dangerous setting, stopping would be better.

What belongs where? What changes from call to call is an argument. What belongs to the surroundings (the language, the folder for temporary files, "this is the test system") fits an environment variable. Anything you would like to keep belongs in a file. Give your variables a name with the program in front, such as `SAY_TIMES`. All programs share these names.

## Texts from outside [Core]

Arguments and environment variables come from outside, like the files of the last chapter. Whoever starts your program decides about both. So the same rule holds: check the length and the content before using them.

::: bug-story A variable that gave orders
On 24 September 2014, a security hole in the shell `bash` became public. It was soon called **Shellshock**. Stéphane Chazelas had found it and reported it twelve days earlier.

In a shell, too, one can write functions. And `bash` could hand them down to other shells through the environment. The value of the variable was then the text of the function, and it began with `() {`. When a new `bash` started, it looked for values with this beginning and read them in. But it did not stop at the end of the function. Whatever stood behind it was *carried out* as a command.

That sounds harmless: whoever can set variables on your computer can normally run commands anyway. But it was not harmless for web servers, the programs that send out internet pages:

1. If somebody opens a page, their browser also sends its own name.
2. Many web servers started another program to build the page, and gave it this name in an environment variable. Sometimes, this program was written for `bash`, or started one.
3. An attacker did not send a name, but a text such as `() { :; }; command`: an empty function, and a command behind it.
4. The new `bash` found the variable, read the function, and carried out the command, on the server.

The first correction did not cover every case, and further ones followed.

What to take from it: a text from outside is *data*. It becomes dangerous as soon as something reads it as instructions. And the environment is a way in, even if nobody typed anything.
:::

::: in-firmware No shell, no arguments
On a microcontroller, there is no shell that starts your program, and so there is nobody who could hand over arguments. `main` is declared as `int main(void)`, and is not meant to return. There is no environment either: in the usual small C libraries, `getenv` finds nothing.

The same task still exists. Settings come from the memory of the chip, from small switches, or as a line of text over a cable from a PC. That line then arrives as *one* text. The firmware has to do itself what the shell does here: cut the line into words, and make a list of them. Many devices really use the names `argc` and `argv` for it. You will build such a command line in Part 18.
:::

## Mistakes everyone makes [Core]

::: mistake Using the result of getenv without looking
```c file=no-check.c broken
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(void)
{
    if (strcmp(getenv("SPEED_MODE"), "fast") == 0) {
        printf("fast\n");
    } else {
        printf("normal\n");
    }
    return 0;
}
```

```output for=no-check.c tool=sanitizer match="SEGV on unknown address|null pointer passed as argument" lines=1-2
no-check.c:7:9: runtime error: null pointer passed as argument 1, which is declared to never be null
```

**What you see:** on your own computer, everything works, because you have set the variable. On every other one, the program crashes. The compiler does not warn.

**Why:** `getenv` hands back `NULL` if the variable does not exist. `strcmp` wants to read a text there.

**Fixed:**

```c file=with-check.c
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(void)
{
    const char *mode = getenv("SPEED_MODE");

    if (mode != NULL && strcmp(mode, "fast") == 0) {
        printf("fast\n");
    } else {
        printf("normal\n");
    }
    return 0;
}
```

```output for=with-check.c
normal
```

```output for=with-check.c env="SPEED_MODE=fast"
fast
```

**How to avoid it:** store the result in a variable, and check it for `NULL` in the next line. And start your program once with an empty environment: `env -i ./program`.
:::

::: mistake Cutting up the text of getenv
```c file=cut.c broken env="COLOURS=red,green,blue"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(void)
{
    char *list = getenv("COLOURS");

    if (list == NULL) {
        return 1;
    }
    for (char *word = strtok(list, ","); word != NULL; word = strtok(NULL, ",")) {
        printf("%s\n", word);
    }
    printf("COLOURS is now \"%s\"\n", getenv("COLOURS"));
    return 0;
}
```

```output for=cut.c
red
green
blue
COLOURS is now "red"
```

**What you see:** the list is printed correctly. But afterwards, the variable itself is damaged. No tool reports it.

**Why:** `getenv` does not hand back a copy, but the address of the original. `strtok` writes `'\0'` into it. The C standard forbids programs to change this text.

**Fixed:** first copy the text into an array of your own, and then cut the copy:

```c part
char copy[100] = "";
int length = snprintf(copy, sizeof copy, "%s", list);

if (length < 0 || (size_t)length >= sizeof copy) {
    return 1;                               /* too long */
}
for (char *word = strtok(copy, ","); word != NULL; word = strtok(NULL, ",")) {
    printf("%s\n", word);
}
```


**How to avoid it:** always write `const char *value = getenv(...)`. Then the compiler complains as soon as you hand it to `strtok`.
:::

Some shorter ones:

- **Passwords as arguments.** On many systems, every user can see the arguments of all running programs. (The command `ps -ef` lists them.) The shell also remembers the lines that you have typed, and stores them in a file. Read secrets from a file, or from `stdin`.
- **`argv[1]` without looking at `argc`.** Without an argument, `argv[1]` is `NULL`.
- **`if (argv[1] == "-v")`** compares two addresses, and not two texts. Use `strcmp`.
- **Keeping the result of `getenv` for later.** `getenv` hands back an address. If somebody changes the environment, or even at the next call of `getenv`, there may be another text at this address. If you need the value for longer, copy it.
- **Usage message on `stdout`.** With `./say > list.txt`, nobody sees it, and it stands in the file.

::: wondering
**Why does nobody tell the program that `-n` was a file?** Because the shell hands over only texts, without their history. This is why careful people write `./*` or `--`, above all in a **script**, a file with commands that the shell carries out one after the other.

**Is `main(int argc, char *argv[])` better than `main(void)`?** Neither is better. If your program takes no arguments, write `void`. Arguments that somebody types anyway are then ignored.

**Where do variables such as `HOME` come from in the first place?** From the program that logged you in. It hands them to your terminal, the terminal to the shell, and the shell to everything you start. Settings of your own can go into a file that the shell reads at its start, for `bash` that is `~/.bashrc`.
:::

## Let the library do it: getopt [Deeper]

POSIX has a function for short options. It also understands `-un2` as `-u -n 2`, so options that are written together:

```c file=with-getopt.c std=gnu17 args="-un2 hello"
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

int main(int argc, char *argv[])
{
    const char *times = "1";
    bool upper = false;
    int option = 0;

    while ((option = getopt(argc, argv, "n:u")) != -1) {
        switch (option) {
        case 'n':
            times = optarg;             /* the value of the option */
            break;
        case 'u':
            upper = true;
            break;
        default:                        /* getopt has already printed a message */
            fprintf(stderr, "Usage: %s [-n NUMBER] [-u] TEXT...\n", argv[0]);
            return 2;
        }
    }
    printf("times %s, upper %d\n", times, (int)upper);
    for (int i = optind; i < argc; i++) {
        printf("text %s\n", argv[i]);
    }
    return 0;
}
```

```output for=with-getopt.c
times 2, upper 1
text hello
```

```output for=with-getopt.c args="hello -u" 
times 1, upper 1
text hello
```

The text `"n:u"` describes the options. A colon means that a value follows. `getopt` hands back one letter for each call, and -1 at the end. Two global variables from `unistd.h` belong to it: `optarg` points to the value, and `optind` is the index of the first text that is not an option.

In the second run, the option comes *after* the text, and is still recognised. This is an addition of the C library of Linux: `getopt` moves the pointers in `argv`, so that the texts come last. The POSIX rule is to stop at the first text that is not an option, and other systems do so. A script that is meant to work everywhere puts the options first.

For long options such as `--size=3`, there is `getopt_long` in `getopt.h`. It is an extension that is not part of POSIX, but Linux and macOS have it.

## One program, many names [Deeper]

`argv[0]` is normally the name under which the program was started. A program can look at it and behave differently:

```c file=many.c
#include <stdio.h>
#include <string.h>

int main(int argc, char *argv[])
{
    if (argc < 1) {                         /* very rare, but allowed */
        return 1;
    }

    const char *slash = strrchr(argv[0], '/');
    const char *name = slash != NULL ? slash + 1 : argv[0];

    if (strcmp(name, "bye") == 0) {
        printf("Goodbye.\n");
    } else {
        printf("Hello.\n");
    }
    return 0;
}
```

```output for=many.c
Hello.
```

```console setup="gcc -std=c17 many.c -o many"
$ ln -s many bye
$ ./many
Hello.
$ ./bye
Goodbye.
$ ls -l bye | cut -c1
l
```

(`strrchr` finds the *last* `/`, so `name` is only the part behind it.) `ln -s` creates a *symbolic link*: a small file that only says "look at `many`". If one starts it, the program `many` runs, but `argv[0]` is `./bye`. `cut -c1` shows only the first character of the line: `l` stands for link. The program BusyBox works like this. It is a single program that contains small versions of hundreds of commands, `ls`, `cp`, `cat` and many more. It is found in many routers and other small Linux devices, because one common program needs less space than hundreds of separate ones.

Do not use `argv[0]` for anything that has to be secure. Whoever starts the program chooses this text freely.

## The exact rules [Expert]

- The standard says: if `argc` is greater than 0, `argv[0]` stands for the name of the program. It may be an empty text if the name is not available. How the other texts come about is implementation-defined.
- Which names exist in the environment, and how one changes it, is also implementation-defined. Standard C has only `getenv`.
- If a program does several things at the same time (with [threads](13-11-threads.md)), `getenv` is safe only as long as no thread changes the environment. `setenv` in a program with threads is a well-known source of crashes.
- A third parameter, `int main(int argc, char *argv[], char *envp[])`, is a common extension. POSIX offers the global variable `extern char **environ;` in its place, a list with `NULL` at the end.
- Arguments and environment lie together at the upper end of the stack when the program starts. Their total size is limited. `getconf ARG_MAX` shows a limit in bytes. If it is exceeded, the shell reports `Argument list too long`, for example for `rm *` in a folder with a huge number of files.
- On Linux, you can read the arguments of a running process in `/proc/PID/cmdline`, separated by null characters. This is where `ps` gets them from:

```console
$ tr '\0' '\n' < /proc/self/cmdline
tr
\0
\n
```

`tr` exchanges characters, here each null character for a new line. `/proc/self` always means the process that opens it. Here, the shell first creates a new process. This one opens the file, and then becomes `tr`. So `tr` sees its own arguments. The shell removed the quotes, but `\0` was handed over as two characters: only `tr` turns it into the null character.

## Exercises [Core]

Save your answers in `my-work/09-20/`, and check them from there with
`python3 ../../tools/try.py 09-20 1`.

::: exercise 1 Predict, then change
The program is started with `./ex1 -v one "two three" ""`. What does it print?

```c file=ex1-start.c args="-v one 'two three' ''"
#include <stdio.h>
#include <string.h>

int main(int argc, char *argv[])
{
    size_t letters = 0;

    for (int i = 1; i < argc; i++) {
        letters += strlen(argv[i]);
    }
    printf("%d arguments, %zu letters\n", argc, letters);
    return 0;
}
```

```output for=ex1-start.c predict
5 arguments, 14 letters
```

Save it as `ex1.c`. Change it so that it counts correctly: without the name of the program, and with options (everything that begins with `-`) counted separately. The letters are counted only for texts that are not options:

```
1 options, 3 texts, 12 letters
```

::: hint
`argv[i][0]` is the first character of the text. For an empty text, it is `'\0'`, so you may always look at it.
:::

::: solution
```c file=ex1.c args="-v one 'two three' ''"
#include <stdio.h>
#include <string.h>

int main(int argc, char *argv[])
{
    size_t letters = 0;
    int options = 0;
    int texts = 0;

    for (int i = 1; i < argc; i++) {
        if (argv[i][0] == '-') {
            options++;
        } else {
            texts++;
            letters += strlen(argv[i]);
        }
    }
    printf("%d options, %d texts, %zu letters\n", options, texts, letters);
    return 0;
}
```

```output for=ex1.c
1 options, 3 texts, 12 letters
```

```output for=ex1.c args=""
0 options, 0 texts, 0 letters
```
:::
:::

::: exercise 2 Complete the options
`line` prints a line of characters. `-w NUMBER` is the width (1 to 60, normally 10), and `-c CHARACTER` the character (exactly one, normally `-`). After the options, nothing more may follow. Complete `read_options`, and save the program as `ex2.c`.

```c file=ex2-starter.c starter args="-w 5 -c x"
#include <errno.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

struct options {
    int width;
    char character;
};

static bool parse_int(const char *text, int low, int high, int *result)
{
    char *end = NULL;

    errno = 0;
    long value = strtol(text, &end, 10);

    if (end == text || *end != '\0' || errno != 0 || value < low || value > high) {
        return false;
    }
    *result = (int)value;
    return true;
}

/* false if anything is wrong. */
static bool read_options(int argc, char *argv[], struct options *o)
{
    for (int i = 1; i < argc; i += 2) {
        /* your code here: argv[i] is the option, argv[i + 1] its value */
    }
    return true;
}

int main(int argc, char *argv[])
{
    struct options o = {.width = 10, .character = '-'};

    if (!read_options(argc, argv, &o)) {
        fprintf(stderr, "Usage: line [-w NUMBER] [-c CHARACTER]\n");
        return 2;
    }
    for (int i = 0; i < o.width; i++) {
        putchar(o.character);
    }
    putchar('\n');
    return 0;
}
```

::: hint
Both options have a value. So first check whether `argv[i + 1]` exists at all: `i + 1 < argc`.
:::

::: hint
A text has exactly one character if its `strlen` is 1.
:::

::: solution
```c file=ex2.c args="-w 5 -c x"
#include <errno.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

struct options {
    int width;
    char character;
};

static bool parse_int(const char *text, int low, int high, int *result)
{
    char *end = NULL;

    errno = 0;
    long value = strtol(text, &end, 10);

    if (end == text || *end != '\0' || errno != 0 || value < low || value > high) {
        return false;
    }
    *result = (int)value;
    return true;
}

/* false if anything is wrong. */
static bool read_options(int argc, char *argv[], struct options *o)
{
    for (int i = 1; i < argc; i += 2) {
        if (i + 1 >= argc) {
            return false;
        }

        const char *value = argv[i + 1];

        if (strcmp(argv[i], "-w") == 0) {
            if (!parse_int(value, 1, 60, &o->width)) {
                return false;
            }
        } else if (strcmp(argv[i], "-c") == 0) {
            if (strlen(value) != 1) {
                return false;
            }
            o->character = value[0];
        } else {
            return false;
        }
    }
    return true;
}

int main(int argc, char *argv[])
{
    struct options o = {.width = 10, .character = '-'};

    if (!read_options(argc, argv, &o)) {
        fprintf(stderr, "Usage: line [-w NUMBER] [-c CHARACTER]\n");
        return 2;
    }
    for (int i = 0; i < o.width; i++) {
        putchar(o.character);
    }
    putchar('\n');
    return 0;
}
```

```output for=ex2.c
xxxxx
```

```output for=ex2.c args=""
----------
```

```output for=ex2.c args="-w" exit=2
Usage: line [-w NUMBER] [-c CHARACTER]
```

```output for=ex2.c args="-c ab" exit=2
Usage: line [-w NUMBER] [-c CHARACTER]
```

```output for=ex2.c args="-w 61" exit=2
Usage: line [-w NUMBER] [-c CHARACTER]
```
:::
:::

::: exercise 3 Repair the volume
This program should find the volume: from the argument, or else from the variable `VOLUME`, or else 5. Only 0 to 10 is allowed. For a wrong argument, it prints a usage line on `stderr` and returns 2. A wrong or empty variable is ignored without a word. There are four mistakes. Save it as `ex3.c`.

```c file=ex3-starter.c starter args="7" env="VOLUME=3"
#include <errno.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

/* Only a whole number from 0 to 10 counts. */
static bool parse_volume(const char *text, int *volume)
{
    char *end = NULL;

    errno = 0;
    long value = strtol(text, &end, 10);

    if (errno != 0 || value < 0 || value > 10) {
        return false;
    }
    *volume = (int)value;
    return true;
}

int main(int argc, char *argv[])
{
    int volume = 5;
    const char *text = getenv("VOLUME");

    if (argc > 0 && !parse_volume(argv[1], &volume)) {
        fprintf(stderr, "Usage: volume [0-10]\n");
        return 2;
    }
    if (text[0] != '\0') {
        parse_volume(text, &volume);
    }
    printf("volume %d\n", volume);
    return 0;
}
```

::: hint
Try it without an argument, without the variable, with both, and with `7up`.
:::

::: hint
The stronger setting has to be read *last*. And what does `end` say after `strtol`, if something was left over, or if there was no number at all?
:::

::: solution
```c file=ex3.c args="7" env="VOLUME=3"
#include <errno.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

/* Only a whole number from 0 to 10 counts. */
static bool parse_volume(const char *text, int *volume)
{
    char *end = NULL;

    errno = 0;
    long value = strtol(text, &end, 10);

    if (end == text || *end != '\0' || errno != 0 || value < 0 || value > 10) {
        return false;
    }
    *volume = (int)value;
    return true;
}

int main(int argc, char *argv[])
{
    int volume = 5;
    const char *text = getenv("VOLUME");

    if (text != NULL) {
        parse_volume(text, &volume);        /* a wrong value changes nothing */
    }
    if (argc > 1 && !parse_volume(argv[1], &volume)) {
        fprintf(stderr, "Usage: volume [0-10]\n");
        return 2;
    }
    printf("volume %d\n", volume);
    return 0;
}
```

```output for=ex3.c
volume 7
```

```output for=ex3.c args="" env="VOLUME=3"
volume 3
```

```output for=ex3.c args="" env=""
volume 5
```

```output for=ex3.c args="7up" env="" exit=2
Usage: volume [0-10]
```

```output for=ex3.c args="" env="VOLUME="
volume 5
```

The four: `argc > 0` in place of `argc > 1`, no check for `NULL`, the wrong order, and no look at `end`. (This one needs both tests: `*end` finds the rest in `7up`, and `end == text` finds the empty text.)
:::
:::

::: exercise 4 From an empty file
Write `ex4.c`, a program that joins texts: `./ex4 [-s SEPARATOR] [--] TEXT...`

- It prints all texts in one line, with the separator between them.
- The separator is one space. The variable `JOIN_SEPARATOR` can change it, and `-s` is stronger than the variable. The separator may be empty, and may be longer than one character.
- `--` ends the options. Any other text at the beginning that starts with `-` is an unknown option, also a single `-`.
- Without a text, or with a wrong option, it prints `Usage: join [-s SEPARATOR] [--] TEXT...` on `stderr` and returns 2.

`./ex4 -s ", " red green blue` prints:

```
red, green, blue
```

::: hint
You need no copies. The separator is a `const char *` that points to the start value, to the environment, or into `argv`.
:::

::: hint
Print the separator *before* each text except for the first one.
:::

::: solution
```c file=ex4.c args="-s ', ' red green blue"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Hands back the index of the first text, or -1. */
static int read_options(int argc, char *argv[], const char **separator)
{
    int i = 1;

    while (i < argc && argv[i][0] == '-') {
        if (strcmp(argv[i], "--") == 0) {
            i++;
            break;
        }
        if (strcmp(argv[i], "-s") != 0 || i + 1 >= argc) {
            return -1;
        }
        *separator = argv[i + 1];
        i += 2;
    }
    return i < argc ? i : -1;
}

int main(int argc, char *argv[])
{
    const char *separator = " ";
    const char *from_environment = getenv("JOIN_SEPARATOR");

    if (from_environment != NULL) {
        separator = from_environment;
    }

    int first = read_options(argc, argv, &separator);

    if (first < 0) {
        fprintf(stderr, "Usage: join [-s SEPARATOR] [--] TEXT...\n");
        return 2;
    }
    for (int i = first; i < argc; i++) {
        printf("%s%s", i > first ? separator : "", argv[i]);
    }
    printf("\n");
    return 0;
}
```

```output for=ex4.c
red, green, blue
```

```output for=ex4.c args="a b c" env="JOIN_SEPARATOR=-"
a-b-c
```

```output for=ex4.c args="-s '' a b c" env="JOIN_SEPARATOR=-"
abc
```

```output for=ex4.c args="-- -s x"
-s x
```

```output for=ex4.c args="-s" exit=2
Usage: join [-s SEPARATOR] [--] TEXT...
```

```output for=ex4.c args="-s , --" exit=2
Usage: join [-s SEPARATOR] [--] TEXT...
```

```output for=ex4.c args="-x a" exit=2
Usage: join [-s SEPARATOR] [--] TEXT...
```
:::
:::

::: challenge 5 A program with commands
Programs such as `git` have commands of their own: `git add`, `git commit`. Write `ex5.c`, a calculator with the commands `sum`, `max` and `help`:

```
./ex5 sum 2 3 4       prints 9
./ex5 max 2 30 4      prints 30
./ex5 help            lists the commands
```

- Put name, help text and function into a table, as in the thermostat of [Part 8](08-99-wrap-up.md). Each function gets the rest of the arguments: `int run(int count, char *texts[])`. What it returns is the exit status.
- `sum` and `max` need at least one number. Numbers are `int`s from -1000 to 1000. For anything else, print `calc: not a number: ` and the text on `stderr`, and return 1.
- `help` prints one line per command with `"%-5s %s\n"`, on `stdout`: `sum add numbers`, `max find the largest number`, `help show this list`.
- Without a command, or with an unknown one, print `Usage: calc sum|max|help [NUMBER...]` on `stderr`, and return 2.

::: hint
`argv + 2` is the address of the first text behind the command, and `argc - 2` is how many there are.
:::

::: hint
Negative numbers begin with a dash, too. But there are no options here, so nothing can be confused.
:::

::: solution
```c file=ex5.c args="sum 2 3 4"
#include <errno.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { LARGEST = 1000, FAILED = 1, WRONG_USE = 2 };

struct command {
    const char *name;
    const char *help;
    int (*run)(int count, char *texts[]);       /* the exit status */
};

static bool parse_int(const char *text, int low, int high, int *result)
{
    char *end = NULL;

    errno = 0;
    long value = strtol(text, &end, 10);

    if (end == text || *end != '\0' || errno != 0 || value < low || value > high) {
        return false;
    }
    *result = (int)value;
    return true;
}

static bool read_number(const char *text, int *number)
{
    if (!parse_int(text, -LARGEST, LARGEST, number)) {
        fprintf(stderr, "calc: not a number: %s\n", text);
        return false;
    }
    return true;
}

static int usage(void)
{
    fprintf(stderr, "Usage: calc sum|max|help [NUMBER...]\n");
    return WRONG_USE;
}

static int run_sum(int count, char *texts[])
{
    long sum = 0;

    if (count < 1) {
        return usage();
    }
    for (int i = 0; i < count; i++) {
        int number = 0;

        if (!read_number(texts[i], &number)) {
            return FAILED;
        }
        sum += number;
    }
    printf("%ld\n", sum);
    return 0;
}

static int run_max(int count, char *texts[])
{
    int largest = -LARGEST;

    if (count < 1) {
        return usage();
    }
    for (int i = 0; i < count; i++) {
        int number = 0;

        if (!read_number(texts[i], &number)) {
            return FAILED;
        }
        largest = number > largest ? number : largest;
    }
    printf("%d\n", largest);
    return 0;
}

static int run_help(int count, char *texts[]);

static const struct command commands[] = {
    {"sum", "add numbers", run_sum},
    {"max", "find the largest number", run_max},
    {"help", "show this list", run_help}
};

enum { COMMANDS = sizeof commands / sizeof commands[0] };

static int run_help(int count, char *texts[])
{
    (void)count;
    (void)texts;
    for (int i = 0; i < COMMANDS; i++) {
        printf("%-5s %s\n", commands[i].name, commands[i].help);
    }
    return 0;
}

int main(int argc, char *argv[])
{
    if (argc < 2) {
        return usage();
    }
    for (int i = 0; i < COMMANDS; i++) {
        if (strcmp(argv[1], commands[i].name) == 0) {
            return commands[i].run(argc - 2, argv + 2);
        }
    }
    return usage();
}
```

```output for=ex5.c
9
```

```output for=ex5.c args="max -2 -30 -4"
-2
```

```output for=ex5.c args="help"
sum   add numbers
max   find the largest number
help  show this list
```

```output for=ex5.c args="sum 2 x" exit=1
calc: not a number: x
```

```output for=ex5.c args="max" exit=2
Usage: calc sum|max|help [NUMBER...]
```

```output for=ex5.c args="" exit=2
Usage: calc sum|max|help [NUMBER...]
```
:::
:::

## Quiz [Core]

```quiz
Q: In a folder are the files `a.c` and `b.c`. You type `./prog *.c`. What is `argc`?
- [ ] 2 :: That would be so if `*.c` arrived as one text.
- [x] 3 :: Yes. The name of the program, `a.c` and `b.c`.
- [ ] It depends on whether the program understands `*` :: The shell has already replaced it.
why: The shell replaces `*.c` with the matching names before it starts the program.

Q: What does `getenv("COLOUR")` hand back if nobody has set `COLOUR`?
- [ ] An empty text :: That is what you get if it is set, but empty.
- [ ] The text `"COLOUR"` :: This is only the name you ask for.
- [x] `NULL` :: Yes. So check before you use it.
why: "Not there" and "empty" are two different cases.

Q: A program calls `setenv("CITY", "Paris", 1)` and ends. What does `echo $CITY` show in your shell afterwards?
- [x] The same as before the program :: Yes. The program only had a copy.
- [ ] `Paris` :: The change does not go back up.
- [ ] An error, because the variable now belongs to the program :: Each process has its own list.
why: The environment is copied from the one who starts to the one who is started.

Q: `-n 3` was typed, and the variable says 5. Which one should the program take?
- [ ] 5, because the variable was there first :: The order in time does not matter.
- [ ] Neither, because the two disagree :: This happens all the time, and it is intended.
- [x] 3, because the argument was typed for exactly this call :: Yes.
why: The closer a setting is to this one call, the stronger it is.

Q: Where does the message about a wrong option go, and what does the program return?
- [ ] To `stdout`, with 0 :: Then a script believes that everything went well.
- [x] To `stderr`, with a value that is not 0 :: Yes. Often 2.
- [ ] To `stderr`, with 0 :: The text would be seen, but a script would not notice anything.
why: The text is for people, and the exit status is for programs.
```

## Summary [Core]

::: summary
- The shell splits the line, removes quotes, and replaces `*`. The program gets only the finished texts.
- Go through the options in a loop. An option with a value needs a check whether the value is there.
- An unknown option is an error: a message and a usage line on `stderr`, exit status 2.
- `getenv` hands back `NULL` if the variable is not set. The text belongs to the environment: do not change it.
- Each program gets a copy of the environment. Changes never go back to the shell.
- Argument beats environment, environment beats file, file beats start value.
- Both lists come from outside. Check them like a file from a stranger.

| To do this | Write this |
|---|---|
| all arguments | `for (int i = 1; i < argc; i++)` |
| compare an option | `strcmp(argv[i], "-n") == 0` |
| end of the options | `--` |
| read a variable | `const char *v = getenv("NAME");` |
| set it for one call | `NAME=value ./program` |
| set it for all that follow | `export NAME=value` |
| start without environment | `env -i ./program` |
:::

This was the last piece. Your programs can now consist of many files, use libraries, remember their settings, and be told from outside what to do. In the wrap-up, the thermostat gets all of it at once.
