# Ending a program

A program finds 256 mistakes in a file. Its author wants to report this number, and writes `return mistakes;` at the end of `main`. The script that started the program looks at the exit status, sees 0, and reports: everything is fine.

How can 256 mistakes become none? And what happens in general in the short moment between the last line of your program and the prompt of the shell? Who writes the text that is still in the buffer? Who deletes the temporary files? Does anybody do it at all if the program ends in the middle of a function?

There are six ways to end a program on purpose. They differ in how much time they leave for cleaning up. In this chapter, you learn which one is right when. At the end comes a function that has nothing to do with ending, but lives in the same corner of the library: `system` starts other programs. It is comfortable, and dangerous.

::: goals
- Say what `exit` does, step by step
- Register functions that clean up at the end, with `atexit`
- Choose between `exit`, `abort`, `quick_exit` and `_Exit`
- Use `system` without giving strangers a shell
:::

## exit: the normal end [Core]

You know two ways to end a program normally. `return` in `main` hands a number to the system. And `exit(number)` from `stdlib.h` does the same from *any* function, however deep:

```c file=deep.c exit=1
#include <stdio.h>
#include <stdlib.h>

static void read_settings(void)
{
    printf("reading settings\n");
    fprintf(stderr, "no settings, giving up\n");
    exit(EXIT_FAILURE);
}

static void start(void)
{
    read_settings();
    printf("never printed\n");
}

int main(void)
{
    start();
    printf("never printed either\n");
    return EXIT_SUCCESS;
}
```

```output for=deep.c
reading settings
no settings, giving up
```

Neither `start` nor `main` gets back control. `exit` never returns. (`return` in `main` is in fact only another way of writing it: it has the same effect as calling `exit` with this value, with one small exception that you will see in the mistakes.)

`EXIT_SUCCESS` and `EXIT_FAILURE` are the two names that the standard knows for the result. On Linux, they are 0 and 1. For a finer distinction, use small numbers of your own, as with 2 for "used wrongly".

### What happens on the way out

`exit` does not simply switch off the light. It works through a list, always in this order:

```flow alt="exit calls the atexit functions, last one first. Then it writes out and closes all streams. Then it deletes files from tmpfile. Then the operating system takes back memory and everything else, and the exit status goes to whoever started the program."
exit(n) -> atexit functions, last one first -> write out and close all streams -> delete files from tmpfile -> the system takes back memory, passes n on
```

That is why text that is still in a buffer is not lost. The operating system then takes back everything that belongs to the process, including memory that you have not freed.

### Only eight bits arrive

Now to the 256 mistakes. On Linux, only the lowest 8 bits of the number are handed on, so 0 to 255:

```c file=status.c quiet args="0"
#include <stdio.h>
#include <stdlib.h>

int main(int argc, char *argv[])
{
    if (argc != 2) {
        fprintf(stderr, "Usage: status NUMBER\n");
        return 2;
    }
    exit((int)strtol(argv[1], NULL, 10));
}
```

```console setup="gcc -std=c17 status.c -o status"
$ ./status 3; echo $?
3
$ ./status 256; echo $?
0
$ ./status -1; echo $?
255
```

256 is `1 0000 0000` in binary. The 1 falls off, and what is left is 0: success. So the exit status is not a place for *numbers*, only for a small set of *answers*. Print the count, and return 1 if it is not 0:

`return mistakes == 0 ? EXIT_SUCCESS : EXIT_FAILURE;`

::: tip Three answers are often better than two
Look at how the search tool `grep` does it: 0 means "found", 1 means "not found", and 2 means "something went wrong", for example because the file does not exist. `diff` does the same: 0 for equal, 1 for different, 2 for trouble. A script can then tell a "no" from an accident. If your program answers a question, copy this pattern.
:::

## atexit: do this at the end [Core]

A program creates a temporary file. At the end, it should be gone, whether the program succeeds or gives up. If there are five places with `exit`, you would have to remember to delete it five times.

With `atexit(function)`, you ask once: "call this function when the program ends normally."

```c file=order.c
#include <stdio.h>
#include <stdlib.h>

static void close_shop(void)
{
    printf("3. the door is locked\n");
}

static void clean_up(void)
{
    printf("2. everything is tidy\n");
}

int main(void)
{
    if (atexit(close_shop) != 0 || atexit(clean_up) != 0) {
        fprintf(stderr, "too many functions\n");
        return EXIT_FAILURE;
    }
    printf("1. main is finished\n");
    return EXIT_SUCCESS;
}
```

```output for=order.c
1. main is finished
2. everything is tidy
3. the door is locked
```

Look at the order: `clean_up` was registered last, and is called first. That is practical. Whatever was set up last usually depends on what was there before, so it must be taken down first.

There are strict rules for these functions:

- They have no parameters, and hand back nothing. What they need must be in a global or `static` variable.
- `atexit` hands back 0 if it worked. At least 32 functions are possible.
- They must not call `exit` themselves. This would be undefined behaviour.

::: mental-model Leaving a holiday home
`atexit` is a list on the inside of the door: "before leaving, turn off the water, close the windows". Whenever you arrive and open something, you write the matching line on top. When you leave, you read the list from the top.

- `exit` is a normal departure: you go through the list, then take the letters out of the letter basket to the post (the buffers), and lock up.
- `quick_exit` means: the taxi is waiting. There is a second, much shorter list for this case.
- `_Exit` means: out of the door at once, no list.
- `abort` is the fire alarm: out, and somebody should come and see what has happened.

**Where this breaks down:** a house stays as you left it. After a program, the operating system comes, takes everything back and restores the empty state. Only what is *outside* stays: files, and messages that you have sent.
:::

Here is the case with the temporary file. The file is deleted, although the program ends deep inside a function:

```c file=temporary.c quiet exit=1
#include <stdio.h>
#include <stdlib.h>

static const char *temporary = NULL;

static void remove_temporary(void)
{
    if (temporary != NULL && remove(temporary) == 0) {
        printf("%s removed\n", temporary);
    }
}

static void give_up(const char *reason)
{
    fprintf(stderr, "error: %s\n", reason);
    exit(EXIT_FAILURE);
}

int main(void)
{
    if (atexit(remove_temporary) != 0) {
        return EXIT_FAILURE;
    }

    FILE *file = fopen("work.tmp", "wx");       /* x: only if it is new */

    if (file == NULL) {
        give_up("no temporary file");
    }
    temporary = "work.tmp";
    fclose(file);
    give_up("something went wrong in the middle");
}
```

```console setup="gcc -std=c17 temporary.c -o temporary"
$ ./temporary
error: something went wrong in the middle
work.tmp removed
$ ls work.tmp
ls: cannot access 'work.tmp': No such file or directory
```

`ls` no longer finds the file. The variable `temporary` is `NULL` at first, and gets its value only when there really is something to delete. And the `x` in `"wx"` lets `fopen` fail if the file already exists. That way, the program never overwrites or deletes a file that belongs to somebody else.

## abort: something is badly wrong [Core]

`exit` is for ends that you have planned, including planned failures: a missing file, a wrong option. But what if the program finds out that *it itself* is broken? A pointer that can never be `NULL` is `NULL`. A counter is negative. Then its own data is no longer to be trusted, and cleaning up could do more harm: imagine that it "saves" the broken data over the good file.

For this, there is `abort()`:

```c file=broken-state.c exit=SIGABRT
#include <stdio.h>
#include <stdlib.h>

static void say_goodbye(void)
{
    printf("goodbye\n");
}

int main(void)
{
    int stock = -3;

    if (atexit(say_goodbye) != 0) {
        return EXIT_FAILURE;
    }
    if (stock < 0) {
        fprintf(stderr, "stock is %d, this cannot be\n", stock);
        abort();
    }
    return EXIT_SUCCESS;
}
```

```output for=broken-state.c
stock is -3, this cannot be
```

There is no "goodbye": the `atexit` functions are not called. The program sends itself the signal `SIGABRT`, and the system treats this as a crash. That is intended. In a debugger, the program stops exactly at this place, with all its variables, and on many systems, a memory image is written that you can examine later.

You have used `abort` for a long time without knowing it: a failed `assert` prints its message, and then calls it.

| Situation | Right end |
|---|---|
| finished | `return EXIT_SUCCESS;` in `main` |
| the *world* is not as expected: file missing, wrong input, network gone | message on `stderr`, then `return` or `exit` with 1 or another small number |
| the *program* is wrong: something that can never happen has happened | `assert` or `abort()` |

```quiz
Q: A settings file is missing. How should the program end?
- [ ] with `abort()` :: This says "I am broken". But the program is fine, only a file is missing.
- [x] with a message on `stderr` and `exit(EXIT_FAILURE)` :: Yes. This is a planned failure.
- [ ] with `assert(file != NULL)` :: With `NDEBUG`, the check would disappear.
why: `abort` and `assert` are for mistakes of the programmer, not for the state of the world.
```

## Quick ways out [Core]

Two more functions leave earlier than `exit`:

- **`quick_exit(n)`** calls only those functions that were registered with `at_quick_exit`. The streams are not written out. It is meant for programs that must stop quickly, or that do several things at the same time and can no longer stop all of them in an orderly way.
- **`_Exit(n)`** does nothing at all. It goes straight to the operating system. You will meet its POSIX twin `_exit` with processes in [15-04](15-04-processes.md).

This program ends in the way that you ask for:

```c file=ways.c quiet args="exit"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void slow_list(void)
{
    printf("[atexit] ");
}

static void short_list(void)
{
    fprintf(stderr, "[at_quick_exit] ");
}

int main(int argc, char *argv[])
{
    const char *way = argc == 2 ? argv[1] : "return";

    if (atexit(slow_list) != 0 || at_quick_exit(short_list) != 0) {
        return EXIT_FAILURE;
    }
    printf("text in the buffer ");
    if (strcmp(way, "exit") == 0) {
        exit(0);
    }
    if (strcmp(way, "quick") == 0) {
        quick_exit(0);
    }
    if (strcmp(way, "_Exit") == 0) {
        _Exit(0);
    }
    if (strcmp(way, "abort") == 0) {
        abort();
    }
    return 0;
}
```

```console setup="gcc -std=c17 ways.c -o ways"
$ for way in return exit quick _Exit; do echo "$way: $(./ways $way 2>&1)"; done
return: text in the buffer [atexit] 
exit: text in the buffer [atexit] 
quick: [at_quick_exit] 
_Exit: 
```

(`for ... done` is a loop of the shell: it runs the line once for each of the four words. `$( ... )` runs a command and puts its output into the line. `2>&1` takes `stderr` along as well.)

The text without `\n` was still in the buffer. With `quick` and `_Exit`, it has disappeared without a trace. If you need one of these ways, call `fflush(stdout)` before. All of them at a glance:

| Way | Functions called | Buffers written out | For |
|---|---|---|---|
| `return n;` in `main` | `atexit` | yes | the normal case |
| `exit(n)` | `atexit` | yes | the end from any function |
| `quick_exit(n)` | `at_quick_exit` | no | leaving in a hurry |
| `_Exit(n)` | none | no | special cases with processes |
| `abort()` | none | not on Linux | the program is broken |
| crash, `kill -9`, power cut | none | no | not on purpose |

(`kill -9` is a command that ends another process at once, without asking it.) The last row matters: **cleaning up at the end is a courtesy, not a guarantee.** Nobody calls your functions when somebody pulls the plug. (Ctrl+C does not call them either, unless the program takes care of it. This comes in [13-09](13-09-signals.md).) So a program must also be able to start if the last run ended badly. The safe way of replacing a file from [Binary files and positions](09-18-binary-files-and-positions.md) is made for this.

## system: let somebody else do it [Core]

`system(command)` hands a line of text to the shell, waits until it has finished, and hands back how it went:

```c file=list.c quiet std=gnu17
#include <stdio.h>
#include <stdlib.h>
#include <sys/wait.h>

static void run(const char *command)
{
    int status = system(command);

    if (status == -1) {
        perror("system");
    } else if (WIFEXITED(status)) {
        printf("exit status %d\n", WEXITSTATUS(status));
    } else {
        printf("ended by a signal\n");
    }
}

int main(void)
{
    printf("counting:\n");
    fflush(stdout);
    run("ls *.c | wc -l");
    run("test -f nothing.txt");
    run("no-such-program 2> /dev/null");
    return 0;
}
```

```console setup="mkdir d; cp list.c deep.c order.c d; cd d; gcc -std=gnu17 list.c -o list"
$ ./list
counting:
3
exit status 0
exit status 1
exit status 127
```

- The first command counts the C files: `|` passes the output of `ls` on to `wc -l`, which counts lines.
- What `system` hands back is implementation-defined. On Linux, it contains more than the exit status, so you take it apart with the macros `WIFEXITED` and `WEXITSTATUS` from `sys/wait.h`.
- 127 means that the shell has not found the program.
- Call `fflush(stdout)` before. Otherwise, the other program's text may appear *in front of* your own.

This is enough for small helpers on your own computer. But as soon as a part of the line comes from *outside*, `system` becomes one of the most dangerous functions of the library.

### The line belongs to the shell

This program is meant to show how many lines a file has. The user gives the name:

```c file=count-lines.c build-only std=gnu17
#include <stdio.h>
#include <stdlib.h>

int main(int argc, char *argv[])
{
    char command[200] = "";

    if (argc != 2) {
        return 2;
    }
    snprintf(command, sizeof command, "wc -l < %s", argv[1]);    /* BROKEN */
    return system(command) == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
```

```console setup="gcc -std=gnu17 count-lines.c -o count-lines; printf 'a\nb\n' > notes.txt"
$ ./count-lines notes.txt
2
$ ./count-lines "notes.txt; echo I can do anything here"
2
I can do anything here
```

For the shell, a semicolon ends a command, and a new one begins. It cannot know that this text was meant as a file name. In place of `echo`, there could be anything: delete files, send passwords, install a program. This attack is called **command injection**.

::: bug-story A semicolon in the address
A router is the small box that connects your home to the internet. It is a little computer, and it has a web page of its own, on which you can change its settings. If you open an address such as `http://192.168.1.1/cgi-bin/name`, a program on the router looks at the word after `cgi-bin/`, and does something with it.

In December 2016, it became known that several routers of the maker Netgear had a dangerous mistake in this program. It put the word from the address into a line of text, and handed this line to a shell. You have just seen what a shell does with a semicolon. So with this address, everybody could run any command on the router:

`http://<router>/cgi-bin/;COMMAND`

The router did not ask for a password.

Normally, only somebody who is at home, in the same network, can reach the router's page. But the attacker did not have to be there:

1. The attacker puts a picture into some web page of their own. As the address of the picture, they write the address of the router, with a command in it.
2. You open this web page at home.
3. Your browser wants to load the picture. So it calls the address, and this is *your* router.
4. The router runs the command.

You do not notice anything, except perhaps that a picture is missing. Netgear had to repair the software of a whole list of devices, and every owner had to install the new version.
:::

How do you protect yourself?

1. **Do without `system`.** Most things that one could give to the shell, C can do itself: `remove`, `rename`, opening and counting lines. It is also faster.
2. **If it must be another program**, start it *without* a shell, with a list of arguments. In [15-04](15-04-processes.md), you learn how: `fork` and `execvp`. Then a semicolon is just a character.
3. **If it must be `system`**, use only fixed texts that are in your source code. If something has to be put in, allow only a short list of harmless characters, as with `strspn` in [Testing characters and text](10-02-testing-characters-and-text.md).

::: in-firmware Where should main return to?
On a chip without an operating system, there is nobody who started `main`, and nobody to whom an exit status could go. `main` contains an endless loop, and must never end. The startup code usually places another endless loop behind it, in case it happens after all.

There is also no `exit`, no `atexit` and no `system`. But the question behind `abort` is all the more important: what does the device do when it notices that it is broken? The answer is in two steps. First, bring everything outside into a **safe state**: heating off, motor off, valve closed. Then restart. "Print a message and stop" would be the worst solution for a heating that is switched on at this moment.
:::

## Mistakes everyone makes [Core]

::: mistake A clean-up function that needs something from main
```c file=gone.c broken varying-output
#include <stdio.h>
#include <stdlib.h>

static const char *name = NULL;

static void report(void)
{
    printf("finished: %s\n", name);
}

int main(void)
{
    char text[] = "backup of my photos";

    name = text;
    if (atexit(report) != 0) {
        return EXIT_FAILURE;
    }
    return EXIT_SUCCESS;
}
```

```output for=gone.c
finished:
```

**What you see:** perhaps the right text, perhaps nonsense. The behaviour is undefined.

**Why:** `report` runs *after* `main` has returned. At that time, the local array `text` no longer exists, and `name` points to nowhere. With `exit(EXIT_SUCCESS)` in place of `return`, `main` would not have ended yet, and it would be allowed. This is one of the few differences between the two.

**Fixed:** `static char text[] = ...`. Static variables live until the very end.

**How to avoid it:** an `atexit` function may only use things that live at least as long as the program.
:::

::: mistake exit in a function that others use
```c
int parse_number(const char *text)
{
    /* ... */
    if (*end != '\0') {
        fprintf(stderr, "not a number\n");
        exit(1);
    }
    /* ... */
}
```

**What you see:** it works well in the first small program. Then you use the same function in the thermostat. One typing mistake by the user, and the heating control is gone.

**Why:** the function has decided something that it cannot judge: how bad this is.

**Fixed:** hand back `false`, and let the caller decide, as you know it from [Errno and reporting errors](09-15-errno-and-reporting-errors.md).

**How to avoid it:** `exit` belongs in `main`, or in a few functions close to it. Never in a module that others are meant to use.
:::

Some shorter ones:

- **Reporting a count as the exit status.** 256 becomes 0. See the beginning.
- **`exit(-1)`.** It arrives as 255. Write what you mean.
- **`abort` after a wrong input.** The user gets a crash message, and thinks that your program is broken.
- **Important work in an `atexit` function,** such as saving the user's text. In case of a crash, it is not done. Save as soon as there is something to save.
- **Forgetting that `system` waits.** During this time, your program stands still.

::: wondering
**Must I free all memory before `exit`?** For the system, no: it takes everything back. But if you do it anyway, tools such as Valgrind can show you real leaks, which would otherwise be hidden among the harmless ones.

**What happens if `main` ends without `return`?** Since C99, this counts as `return 0;`. It is so only for `main`.

**May I call `exit` in an endless loop, instead of `break`?** You may. But then nothing can come after the loop any more, not even in a test program that wants to check the result. With `break` or `return`, the caller decides how it goes on.
:::

## The exact rules [Expert]

- Functions registered with `atexit` *while* others are already being called at the end are also called. A function that is registered twice is called twice.
- If `exit` is called more than once, or both `exit` and `quick_exit`, the behaviour is undefined.
- `exit(0)` and `exit(EXIT_SUCCESS)` both mean success. What other values than these and `EXIT_FAILURE` mean is implementation-defined.
- `quick_exit` has existed since C11. macOS did not have it for a very long time, so check before you use it in portable programs.
- `abort` ends the program unless `SIGABRT` is caught by a handler that does not return (13-09, 13-10). Whether buffers are written out is implementation-defined.
- In C11 and C17, `exit`, `abort`, `quick_exit` and `_Exit` are declared with `_Noreturn`. You can write this in front of a function of your own as well, such as `give_up` above: `_Noreturn static void give_up(...)`. Then the compiler knows that nothing comes after it. In C23, it is written `[[noreturn]]`.
- `system(NULL)` asks whether there is a shell at all, and hands back something other than 0 if so.
- While `system` waits on a POSIX system, it ignores Ctrl+C in your program, so that only the started program reacts to it.

## Exercises [Core]

Save your answers in `my-work/10-08/`, and check them from there with
`python3 ../../tools/try.py 10-08 1`.

::: exercise 1 Predict, then change
In which order do the letters appear?

```c file=ex1-start.c
#include <stdio.h>
#include <stdlib.h>

static void a(void)
{
    printf("A");
}

static void b(void)
{
    printf("B");
}

static void work(void)
{
    printf("C");
    exit(EXIT_SUCCESS);
}

int main(void)
{
    if (atexit(a) != 0 || atexit(b) != 0) {
        return EXIT_FAILURE;
    }
    work();
    printf("D");
    return EXIT_SUCCESS;
}
```

```output for=ex1-start.c predict
CBA
```

Save it as `ex1.c`. Change it so that it prints `CDAB` and a new line at the very end. Keep the calls of `atexit`, but you may change their order and add one more function. `a` and `b` stay as they are.

::: hint
`work` must return this time. And whatever is registered *first* is called *last*.
:::

::: solution
```c file=ex1.c
#include <stdio.h>
#include <stdlib.h>

static void a(void)
{
    printf("A");
}

static void b(void)
{
    printf("B");
}

static void new_line(void)
{
    printf("\n");
}

static void work(void)
{
    printf("C");
}

int main(void)
{
    if (atexit(new_line) != 0 || atexit(b) != 0 || atexit(a) != 0) {
        return EXIT_FAILURE;
    }
    work();
    printf("D");
    return EXIT_SUCCESS;
}
```

```output for=ex1.c
CDAB
```
:::
:::

::: exercise 2 Complete the lock file
A program should never run twice at the same time. So it creates a file `ex2.lock` at the start, and deletes it at the end. If the file already exists, somebody else is running. Complete the two marked places, so that the file is deleted at every normal end, but *not* if it belongs to somebody else. Save the program as `ex2.c`.

```c file=ex2-starter.c starter
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

static const char lock_name[] = "ex2.lock";

static bool exists(const char *name)
{
    FILE *file = fopen(name, "r");

    if (file == NULL) {
        return false;
    }
    fclose(file);
    return true;
}

static void unlock(void)
{
    /* your code here */
}

/* false if another program holds the lock. */
static bool lock(void)
{
    FILE *file = fopen(lock_name, "wx");        /* x: fails if it exists */

    if (file == NULL) {
        return false;
    }
    fclose(file);
    /* your code here */
    return true;
}

static void check(void)
{
    printf("at the end: %s\n", exists(lock_name) ? "still there" : "gone");
}

int main(void)
{
    if (atexit(check) != 0) {
        return EXIT_FAILURE;
    }
    printf("first: %s\n", lock() ? "locked" : "busy");
    printf("second: %s\n", lock() ? "locked" : "busy");
    printf("in between: %s\n", exists(lock_name) ? "there" : "gone");
    exit(EXIT_SUCCESS);
}
```

::: hint
`unlock` deletes the file with `remove`. When should it be registered? Only after the lock has been obtained.
:::

::: solution
```c file=ex2.c
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

static const char lock_name[] = "ex2.lock";

static bool exists(const char *name)
{
    FILE *file = fopen(name, "r");

    if (file == NULL) {
        return false;
    }
    fclose(file);
    return true;
}

static void unlock(void)
{
    remove(lock_name);
}

/* false if another program holds the lock. */
static bool lock(void)
{
    FILE *file = fopen(lock_name, "wx");        /* x: fails if it exists */

    if (file == NULL) {
        return false;
    }
    fclose(file);
    if (atexit(unlock) != 0) {
        unlock();
        return false;
    }
    return true;
}

static void check(void)
{
    printf("at the end: %s\n", exists(lock_name) ? "still there" : "gone");
}

int main(void)
{
    if (atexit(check) != 0) {
        return EXIT_FAILURE;
    }
    printf("first: %s\n", lock() ? "locked" : "busy");
    printf("second: %s\n", lock() ? "locked" : "busy");
    printf("in between: %s\n", exists(lock_name) ? "there" : "gone");
    exit(EXIT_SUCCESS);
}
```

```output for=ex2.c
first: locked
second: busy
in between: there
at the end: gone
```

`check` was registered first, so it is called last, after `unlock`. If the program crashes, the file is left over, and nobody can start it any more until somebody deletes it by hand. Real programs therefore also write their process number into the file, or use a lock of the operating system, which disappears by itself.
:::
:::

::: exercise 3 Repair the checker
`ex3` gets words, and checks whether each one consists only of small letters. At the end, it should report on `stdout` how many are wrong, and hand back 0 if all are right, and otherwise 1. It has four mistakes, all of them about ending. Save it as `ex3.c`.

```c file=ex3-starter.c starter args="ok Bad 7"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int wrong = 0;

static void report(void)
{
    printf("%d wrong", wrong);
    exit(wrong);
}

static void check(const char *word)
{
    if (word[strspn(word, "abcdefghijklmnopqrstuvwxyz")] != '\0') {
        fprintf(stderr, "wrong: %s\n", word);
        wrong++;
        exit(EXIT_FAILURE);
    }
}

int main(int argc, char *argv[])
{
    if (atexit(report) != 0) {
        return EXIT_FAILURE;
    }
    if (argc < 2) {
        abort();
    }
    for (int i = 1; i < argc; i++) {
        check(argv[i]);
    }
    return EXIT_SUCCESS;
}
```

Without any words, the program should print `Usage: ex3 WORD...` on `stderr`, and nothing else, and hand back 2.

::: hint
`check` ends the whole program at the first wrong word. Who should decide about the end?
:::

::: hint
Does this program need `atexit` at all? `main` always reaches its end now, so it can report by itself.
:::

::: solution
```c file=ex3.c args="ok Bad 7" exit=1
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static bool is_good(const char *word)
{
    return word[strspn(word, "abcdefghijklmnopqrstuvwxyz")] == '\0';
}

int main(int argc, char *argv[])
{
    int wrong = 0;

    if (argc < 2) {
        fprintf(stderr, "Usage: ex3 WORD...\n");
        return 2;
    }
    for (int i = 1; i < argc; i++) {
        if (!is_good(argv[i])) {
            fprintf(stderr, "wrong: %s\n", argv[i]);
            wrong++;
        }
    }
    printf("%d wrong\n", wrong);
    return wrong == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
```

```output for=ex3.c
wrong: Bad
wrong: 7
2 wrong
```

```output for=ex3.c args="all fine" exit=0
0 wrong
```

```output for=ex3.c args="" exit=2
Usage: ex3 WORD...
```

The four: `exit` in an `atexit` function (undefined); a count as the exit status; `exit` at the first wrong word, deep in a helper; and `abort` for a mistake of the *user*. The new line was missing, too.
:::
:::

::: exercise 4 From an empty file
Some commands fail now and then, for example because of the network. Write `ex4.c`, a program that tries a command several times:

```
./ex4 3 "test -f nothing.txt"
attempt 1: exit status 1
attempt 2: exit status 1
attempt 3: exit status 1
gave up
./ex4 3 "test -d ."
attempt 1: success
```

- The first argument is the number of attempts, from 1 to 10, and the second the command. It is run with `system`. (Here, the text comes from the person who also owns the shell, so nothing dangerous can happen.)
- After the first success, stop, and hand back 0. After the last failure, print `gave up`, and hand back 1.
- If the command was ended by a signal, print `attempt 1: ended by a signal`. This also counts as a failure.
- For wrong arguments, print `Usage: ex4 ATTEMPTS COMMAND` on `stderr`, and hand back 2.

::: hint
`WIFEXITED(status)` and `WEXITSTATUS(status)` come from `sys/wait.h`. Compile with `-std=gnu17`.
:::

::: hint
Call `fflush(stdout)` before `system`, so that the lines stay in the right order if the command prints something itself.
:::

::: solution
```c file=ex4.c args="3 'test -f nothing.txt'" std=gnu17 exit=1
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/wait.h>

static bool attempt(long number, const char *command)
{
    fflush(stdout);

    int status = system(command);

    printf("attempt %ld: ", number);
    if (status == -1 || !WIFEXITED(status)) {
        printf("ended by a signal\n");
        return false;
    }
    if (WEXITSTATUS(status) != 0) {
        printf("exit status %d\n", WEXITSTATUS(status));
        return false;
    }
    printf("success\n");
    return true;
}

int main(int argc, char *argv[])
{
    char *end = NULL;
    long attempts = argc == 3 ? strtol(argv[1], &end, 10) : 0;

    if (attempts < 1 || attempts > 10 || *end != '\0') {
        fprintf(stderr, "Usage: ex4 ATTEMPTS COMMAND\n");
        return 2;
    }
    for (long i = 1; i <= attempts; i++) {
        if (attempt(i, argv[2])) {
            return EXIT_SUCCESS;
        }
    }
    printf("gave up\n");
    return EXIT_FAILURE;
}
```

```output for=ex4.c
attempt 1: exit status 1
attempt 2: exit status 1
attempt 3: exit status 1
gave up
```

```output for=ex4.c args="3 'test -d .'" exit=0
attempt 1: success
```

```output for=ex4.c args="2 'kill -9 $$'" exit=1
attempt 1: ended by a signal
attempt 2: ended by a signal
gave up
```

```output for=ex4.c args="0 ls" exit=2
Usage: ex4 ATTEMPTS COMMAND
```

`kill -9 $$` lets the shell end itself with a signal. A tool like this usually waits a little between two attempts, a bit longer each time.
:::
:::

::: challenge 5 A name that no shell can misunderstand
If a text really must go into a line for the shell, it has to be *quoted*. Between single quotes, the shell takes every character literally: semicolons, `$`, spaces, everything. The only exception is the single quote itself, because it ends the quotation. The usual trick is to replace each `'` in the text by the four characters `'\''`: end the quotation, write a protected quote, and begin a new quotation.

Write `static bool shell_quote(char *out, size_t size, const char *text)`. It writes the quoted text into `out`, and hands back `false` if there is not enough room.

The program `ex5.c` quotes its only argument, prints the result, and then lets the shell print the text with `printf '%s\n' ` and the quoted text:

```
./ex5 "it's; echo hello"
'it'\''s; echo hello'
it's; echo hello
```

If the text is too long for an array of 200 characters, print `too long` on `stderr`, and return 1. Without exactly one argument, print `Usage: ex5 TEXT`, and return 2.

::: hint
Go through the text, and copy piece by piece: either one character, or the string `'\''`. In C, this string is written `"'\\''"`.
:::

::: hint
A small helper makes the check for the room simple: `append(out, size, &used, piece)`. It hands back `false` if the piece and the end mark do not fit.
:::

::: solution
```c file=ex5.c args='"it'"'"'s; echo hello"' std=gnu17
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static bool append(char *out, size_t size, size_t *used, const char *piece)
{
    size_t length = strlen(piece);

    if (length >= size - *used) {
        return false;
    }
    memcpy(out + *used, piece, length + 1);
    *used += length;
    return true;
}

/* 'text', with every ' replaced by '\''. false if there is no room. */
static bool shell_quote(char *out, size_t size, const char *text)
{
    size_t used = 0;

    if (!append(out, size, &used, "'")) {
        return false;
    }
    for (; *text != '\0'; text++) {
        const char one[2] = {*text, '\0'};

        if (!append(out, size, &used, *text == '\'' ? "'\\''" : one)) {
            return false;
        }
    }
    return append(out, size, &used, "'");
}

int main(int argc, char *argv[])
{
    char quoted[200] = "";
    char command[240] = "";

    if (argc != 2) {
        fprintf(stderr, "Usage: ex5 TEXT\n");
        return 2;
    }
    if (!shell_quote(quoted, sizeof quoted, argv[1])) {
        fprintf(stderr, "too long\n");
        return EXIT_FAILURE;
    }
    printf("%s\n", quoted);
    fflush(stdout);
    snprintf(command, sizeof command, "printf '%%s\\n' %s", quoted);
    return system(command) == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
```

```output for=ex5.c
'it'\''s; echo hello'
it's; echo hello
```

```output for=ex5.c args="'$HOME; ls'"
'$HOME; ls'
$HOME; ls
```

```output for=ex5.c args="" exit=2
Usage: ex5 TEXT
```

`size - *used` cannot wrap round, because `used` is always smaller than `size`.

This is right for the shells of Linux and macOS. On Windows, other rules hold, and that is the real lesson: the best solution is a call that needs no shell at all.
:::
:::

## Quiz [Core]

```quiz
Q: In which order are functions called that were registered with `atexit`?
- [ ] In the order of their registration :: It is the other way round.
- [x] The last one first :: Yes. What was set up last is taken down first.
- [ ] In no particular order :: The standard fixes it.
why: As with a pile of plates.

Q: After `printf("saved")` without `\n`, the program calls `_Exit(0)`. What appears on the screen?
- [ ] `saved` :: This would be so with `exit`.
- [x] Probably nothing :: Yes. The text was in the buffer, and `_Exit` does not write it out.
- [ ] An error message :: `_Exit` says nothing at all.
why: `_Exit` goes straight to the operating system.

Q: A program ends with `exit(512)`. What does `echo $?` print on Linux?
- [x] 0 :: Yes. Only the lowest 8 bits are handed on, and in 512 they are all 0.
- [ ] 512 :: Only 0 to 255 fit.
- [ ] 1 :: This would be `EXIT_FAILURE`.
why: That is why a count is not suitable as an exit status.

Q: When is `abort()` right?
- [ ] When the user has typed something wrong :: This is an ordinary situation. Ask again, or end with a message.
- [ ] When a file is missing :: The program is in order. Report it, and end with `exit(EXIT_FAILURE)`.
- [x] When the program's own data is in a state that is not possible :: Yes. Then nothing should be cleaned up or saved.
why: `abort` says: here is a mistake in the *program*.

Q: `sprintf(line, "ping %s", address); system(line);` The address comes from a web page. What is the problem?
- [ ] `ping` could take too long :: This is annoying, but not the real problem.
- [x] The address can contain a second command :: Yes. `; rm -rf ...`, for example.
- [ ] `system` cannot start `ping` :: It can start everything that you can type into a shell.
why: The shell cannot tell apart what comes from you and what comes from the stranger. In addition, `sprintf` has no limit.
```

## Summary [Core]

::: summary
- `return` in `main` and `exit` clean up: `atexit` functions, buffers, files from `tmpfile`.
- `atexit` functions are called in the opposite order. They may use only things that still live after `main`.
- Only 0 to 255 arrive as the exit status. It is an answer, not a count.
- `abort` is for a broken program, `exit` for a failure that you have foreseen.
- `quick_exit` and `_Exit` do not write out the buffers.
- Nothing is certain at a crash. Save early, and do not rely on the end.
- Never put a text from outside into a line for `system`.

| To do this | Write this |
|---|---|
| end from any function | `exit(EXIT_FAILURE);` |
| do something at the end | `if (atexit(clean_up) != 0) { ... }` |
| this can never happen | `assert(...)` or `abort();` |
| leave without cleaning up | `fflush(NULL); _Exit(1);` |
| start a fixed command | `fflush(stdout); system("ls");` |
| its exit status (Linux) | `WIFEXITED(s) ? WEXITSTATUS(s) : -1` |
:::

Two chapters ago, you saw that a computer in Kolkata and one in New York show different times for the same moment. There is more that differs from country to country: the point in 21.5, the names of the weekdays, the order of the alphabet, and even the question of what the capital letter of `i` is. A program that ignores this works well, until somebody in Istanbul starts it.
