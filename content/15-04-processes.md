# Processes

Around 1970, at Bell Labs in the United States, a few people were building the first Unix. In the beginning, their system could only run one program for each terminal. The *shell* is the program that reads your commands. If somebody typed a command, the shell loaded the wanted program over itself, into the same memory. When this program had finished, the shell was loaded again.

Then Ken Thompson added something new: a running program could make a copy of itself. From now on, the shell stayed in memory. It made a copy for each command, and only the copy turned into the wanted program. The new function was called `fork`, and it consisted of just 27 lines of assembly. Everybody was delighted.

Shortly afterwards, they noticed that one command had stopped working: `chdir`, with which one changes the current folder (today `cd`). It ran without any error, and afterwards, one was still in the old folder. They read through the code again and again, and wondered how `fork` could have broken it.

In truth, `chdir` worked perfectly. It was a small program of its own, and changed the current folder of the process in which it was running. Before, this was always the same process as the shell, because one was loaded over the other. But now, `chdir` was running in a *copy* of the shell. The copy changed its own folder, and ended. The shell itself had noticed nothing of it.

The solution has remained the same to this day: `cd` is not a program. The shell has to do it by itself. In this chapter, you will see why, and at the end, you will write a small shell with exactly this command.

::: goals
- Explain what belongs to a process, and what a copy of it inherits
- Start a second process with `fork`, and tell both apart
- Start another program with `exec`
- Wait for a process, and find out how it ended
- Recognise zombies, and avoid them
:::

## A process is a running program [Core]

A program is a file on the disk. A **process** is a program that is being executed right now. If you start the same program three times, you have one file and three processes. Each of them has:

| Belongs to the process | Known from |
|---|---|
| a number, the **PID** | `ps` shows it |
| its own memory: variables, stack, heap | Part 7 |
| the table of open files | [System calls](15-01-system-calls-and-file-descriptors.md) |
| the current folder, the umask | [Files and folders](15-03-files-and-folders-on-linux.md) |
| the environment variables | [Arguments and environment](09-20-arguments-and-environment.md) |
| a **parent**: the process that has started it | this chapter |

A process can ask for its own PID with `getpid()`, and for that of its parent with `getppid()`. The most important word in this table is *own*. A process cannot see the memory of another one. If it has a wrong pointer, only this one crashes, and all others go on.

## fork: one goes in, two come out [Core]

The classic way to create a new process is that an existing one doubles itself, with `fork`. This function is unlike any other. It is called once, and returns **twice**: once in the old process, the parent, and once in the new one, the **child**.

```c file=twice.c std=gnu17
#include <stdio.h>
#include <sys/wait.h>
#include <unistd.h>

int main(void)
{
    int number = 10;

    printf("before fork: one process\n");
    fflush(stdout);

    pid_t child = fork();

    if (child == -1) {
        perror("fork");
        return 1;
    }
    if (child == 0) {
        number = number + 1;
        printf("child:  number = %d\n", number);
        return 0;
    }
    wait(NULL);                         /* until the child has ended */
    printf("parent: number = %d\n", number);
    return 0;
}
```

```output for=twice.c
before fork: one process
child:  number = 11
parent: number = 10
```

`wait(NULL)` waits until a child has ended. We will look at it more closely in a moment. Read the last two lines. The child has increased `number`, and the parent still has 10. Each has a variable of its own.

How does each process know which one it is? From the return value. (`pid_t` is an integer type for PIDs.) Otherwise, both continue with the same code and the same data:

| `fork` returns | Who am I? |
|---|---|
| 0 | the child |
| a positive number | the parent. The number is the PID of the child |
| -1 | no copy was made, see `errno` |

```memory-diagram title="Two processes after fork"
# Directly after fork: the child is a copy, only the return value differs
[parent]
number | 1000 | 10
child | 1004 | 4712
[child]
number | 1000 | 10
child | 1004 | 0
# After number = number + 1 in the child
[parent]
number | 1000 | 10
child | 1004 | 4712
[child]
number | 1000 | 11
child | 1004 | 0
```

Both have the same addresses, and yet there are two different variables. The addresses that a program sees are only valid inside of its own process. The kernel and the processor translate them to different places in the real memory.

::: mental-model The photocopied notebook
You are working with a notebook, in which everything is written down: your notes, and also the line at which you are working. Now you put the whole notebook onto a photocopier, and give the copy to a second person. Both of you go on working at the same line. What one of you writes from now on does not appear in the other notebook.

On the cover of the copy, there is a 0. On your cover, there is the number of the other person. Only in this way do you both know who is who.

**Where this breaks down:** the open files are not copied, only their numbers. If parent and child read from the same descriptor, they share the position, as with `dup`. And no real photocopier works that fast: the kernel only copies a page when one of them writes to it.
:::

### Who comes first?

After `fork`, both processes run at the same time, on several processor cores or in turns. The order is not laid down. In the example above, `wait` makes sure that the parent prints after the child. Without `wait`, it could be the other way round, and different on each run.

::: mistake Everything appears twice
```c file=double.c std=gnu17
#include <stdio.h>
#include <sys/wait.h>
#include <unistd.h>

int main(void)
{
    printf("hello\n");
    if (fork() == 0) {
        return 0;
    }
    wait(NULL);
    return 0;
}
```

In the terminal, everything is fine:

```output for=double.c
hello
```

Now with a pipe, `./double | cat`:

```output for=double.c stream=stdout
hello
hello
```

**Why:** `hello` was printed once. But with a pipe, it was still in the buffer of `printf` when `fork` came. The buffer is normal memory. So it was copied, too. At the end, each of the two processes emptied its own buffer.

**How to avoid it:** `fflush(stdout)` before each `fork`. In the first program of this section, it was there.
:::

## wait: how did it end? [Core]

`wait(&status)` waits until one of the children has ended. It returns its PID, and puts into `status` how it ended. There are two possibilities: the process has ended by itself, with a number, or a signal has killed it.

```c file=ending.c std=gnu17
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/wait.h>
#include <unistd.h>

static void report(pid_t child)
{
    int status = 0;

    if (waitpid(child, &status, 0) == -1) {
        perror("waitpid");
    } else if (WIFEXITED(status)) {
        printf("ended with %d\n", WEXITSTATUS(status));
    } else if (WIFSIGNALED(status)) {
        printf("killed by signal %d\n", WTERMSIG(status));
    }
    fflush(stdout);
}

int main(void)
{
    pid_t child = fork();

    if (child == 0) {
        exit(3);
    }
    report(child);

    child = fork();
    if (child == 0) {
        raise(SIGKILL);                 /* kills itself */
    }
    report(child);
    return 0;
}
```

```output for=ending.c
ended with 3
killed by signal 9
```

- `waitpid(child, &status, 0)` waits for one certain child. The 0 means "no special wishes". `wait(&status)` takes the first one that ends. Whoever is not interested in the status passes `NULL`.
- Both return -1 at once if there is no child (left) for which one could wait. So `while (wait(NULL) != -1)` collects all of them.
- `status` contains several things at once. So never compare it directly, but always use the macros: `WIFEXITED` ("wait: if exited"), and only then `WEXITSTATUS`. In the same way, `WIFSIGNALED` asks whether a signal has killed it, and `WTERMSIG` says which one.
- Only 8 bits arrive. `exit(256)` looks like 0 to the parent, so like success.

This number is what your shell shows with `echo $?`, and what `if` in a shell script looks at. If a signal has killed the program, the shell makes 128 + number out of it. That is where the 139 after a crash comes from: 128 + 11, and 11 is `SIGSEGV`.

## exec: become another program [Core]

`fork` only gives you a copy of yourself. For another program, you need the second half: **`exec`**. It loads another program into the *same* process. The old memory is thrown away, with all variables and all code, and the new program begins with its `main`. PID, open files, current folder and environment variables remain.

There are several versions. The most practical one is `execvp`. It gets the name and an array with the arguments, with `NULL` at the end. This is the `argv` that the new program will see. The `p` means that it searches in the `PATH`, as the shell does.

Together, the three functions give what every shell does:

```c file=run.c std=gnu17
#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

/* Starts a program, and waits for it. Returns its exit status,
   128 + signal if it was killed, or -1 if fork did not work. */
static int run(char *const argv[])
{
    int status = 0;

    fflush(stdout);

    pid_t child = fork();

    if (child == -1) {
        return -1;
    }
    if (child == 0) {
        execvp(argv[0], argv);
        /* We only get here if it has not worked. */
        fprintf(stderr, "%s: %s\n", argv[0], strerror(errno));
        _exit(127);
    }
    while (waitpid(child, &status, 0) == -1) {
        if (errno != EINTR) {
            return -1;
        }
    }
    return WIFEXITED(status) ? WEXITSTATUS(status) : 128 + WTERMSIG(status);
}

int main(void)
{
    char *echo[] = {"echo", "Hello", "from another program", NULL};
    char *fails[] = {"false", NULL};
    char *wrong[] = {"no-such-program", NULL};

    printf("-> %d\n", run(echo));
    printf("-> %d\n", run(fails));
    printf("-> %d\n", run(wrong));
    return 0;
}
```

```output for=run.c
Hello from another program
-> 0
-> 1
no-such-program: No such file or directory
-> 127
```

(`false` is a small program that does nothing, and always returns 1.)

From `fork` on, *both* ways of this picture are taken at the same time, each by one of the two processes:

```flow alt="The shell calls fork. The parent waits with waitpid. The child calls execvp and becomes the new program, which ends with a number. The parent gets this number."
Is this the child? -yes-> `execvp`: becomes the new program -> The program ends with a number -> The parent gets the number [good]
The shell calls `fork` -> Is this the child?
Is this the child? -no-> `waitpid`: the parent waits
```

Look at the code of the child once more:

- **There is no `if` for `execvp`.** If it works, it never returns, because then this program no longer exists here. If the next line is reached, it has failed.
- **After that, there must be `_exit`.** Otherwise, the child would go on in the code of the parent, and suddenly there would be two shells.
- **Why `_exit`, and not `exit`?** `exit` empties the buffers of `printf` and calls the functions from `atexit`. Both belong to the parent, and would happen twice. `_exit` ends at once.
- **127** is the usual number for "command not found".

::: wondering Why two functions, and not simply one "start this program"?
Because of the gap between them. After `fork` and before `exec`, your own code is running in the new process. There, you can prepare everything: open other files, change the folder, give up permissions. The new program knows nothing about it, and simply uses what it finds. The next chapter lives entirely from this gap.

Ritchie wrote later that it was not planned so carefully. The two parts were simply the easiest thing to add to the system that existed.
:::

```quiz
Q: What does the line after a *successful* `execvp` do?
- [ ] It runs when the other program has ended :: The old program no longer exists then.
- [x] Nothing, it is never reached :: Yes. The process now executes another program.
- [ ] It runs at the same time as the other program :: For this, one would need `fork` as well.
why: `exec` does not start a process. It exchanges the program in the present one.
```

## Zombies and orphans [Core]

What happens to a child that has ended, if the parent does not call `wait`? Its memory is freed. But the kernel must keep the result, because the parent might still ask for it. So an entry remains in the list of processes: a number and a status. Such a process is called a **zombie**. It is dead, but still listed.

```c file=zombie.c std=gnu17 build-only
#include <stdio.h>
#include <sys/wait.h>
#include <unistd.h>

int main(void)
{
    pid_t child = fork();

    if (child == 0) {
        _exit(0);                       /* ends at once */
    }
    sleep(1);                           /* the parent does something else */
    printf("now it is collected\n");
    waitpid(child, NULL, 0);
    fflush(stdout);
    sleep(1);
    return 0;
}
```

The `&` starts it in the background, so that the terminal can go on. Half a second later, `ps` lists all processes with the name `zombie`, with their state:

```console setup="gcc -std=gnu17 zombie.c -o zombie"
$ ./zombie & sleep 0.5; ps -C zombie -o stat,comm
STAT COMMAND
S    zombie
Z    zombie
$ sleep 1; ps -C zombie -o stat,comm
now it is collected
STAT COMMAND
S    zombie
```

In the first list, there are two processes. The one with `S` (sleeping) is the parent, and the one with `Z` is the zombie. In the second list, after `waitpid`, the child has disappeared. (Other tools write `<defunct>` beside a zombie.)

A zombie needs hardly any memory. But it occupies a PID, and there is only a limited number of them. A server that starts a process for each request and never calls `wait` works for hours or days. Then `fork` returns -1, and nothing can be started any more.

`kill -9 PID` sends the signal `SIGKILL`, which normally ends every process. But it does not help against a zombie. It is already dead. Only the parent can collect it, or the parent has to end.

The opposite case is an **orphan**: the parent ends, and the child goes on running. Then it gets a new parent, normally process number 1, the first process of the system. This one regularly calls `wait` for all of its children. So orphans never become zombies for long.

If your program does not want to wait, but has children, there is `waitpid(-1, &status, WNOHANG)`. The -1 stands for "any child", and `WNOHANG` for "do not wait". It collects one child if one has ended, and returns its PID. If all are still running, it returns 0 at once.

::: mistake fork in a loop
```c
while (true) {
    fork();                             /* never do this */
}
```

**What you see:** nothing more. The computer no longer reacts.

**Why:** each turn doubles the number of processes: 2, 4, 8, and after twenty turns, a million. This is called a *fork bomb*.

**How to avoid it:** in a loop with `fork`, the child must leave the loop, with `exec` or `_exit`. And while you are experimenting, set a limit in your terminal first: `ulimit -u 500` permits at most 500 processes for your user.
:::

::: tip The short way, and its danger
`system("ls -l")` does everything at once: `fork`, `exec` of a shell, and `wait`. For a small tool of your own, this is fine. But never put text from outside into it. If somebody enters `x; rm -rf ~` as a file name, the shell executes both commands. With `execvp`, this cannot happen: each argument is passed on exactly as it is, and no shell reads it.
:::

::: in-firmware Tasks without walls
On a microcontroller, there are normally no processes. An operating system for small chips, such as FreeRTOS, has *tasks*. They are more like threads: all of them see the same memory. So a wrong pointer in one task can destroy the data of any other one. Some chips have a small protection unit (*MPU*) that can at least block certain areas.

On larger devices with Linux, such as routers, one often uses processes on purpose for this reason: one for the network, one for the web page, one for the update. If one of them crashes, a watchdog process sees it with `wait`, and starts it again.
:::

## Why copying is cheap [Deeper]

Imagine a program with 1 gigabyte of memory. It calls `fork`, and directly afterwards `exec`. Is a gigabyte copied, only to be thrown away at once?

No. The kernel only copies the *table* that says where each page of memory lies. The pages themselves (4096 bytes each) are shared at first, and marked as read-only for both. Only when one of the two processes writes to a page does the processor report it to the kernel. The kernel makes a copy of this one page, and the program goes on without noticing. This is called **copy on write**.

This property can also be used on purpose. The database Redis stores its data in memory. To save it to the disk, it calls `fork`. The child sees a frozen picture of all data, exactly as it was at the moment of `fork`, and writes it into a file in peace. In the meantime, the parent goes on answering requests and changing data. Only the changed pages are copied.

The table must be copied, however. With many gigabytes, this alone can take several milliseconds.

## What one should know for real programs [Expert]

- **`fork` and threads do not go well together.** The child contains only the *one* thread that has called `fork`. If another thread was just holding a mutex, for example the one in `malloc`, it stays locked in the child for ever. So in a program with threads, the child may only call async-signal-safe functions until `exec`. (More about them in [Handling signals properly](15-06-handling-signals-properly.md).)
- **`posix_spawn`** does `fork` and `exec` in one step, with a list of preparations. It is a good choice in programs with threads or a lot of memory.
- **Close files on `exec`:** all open files are inherited, also those that are none of the new program's business. With the flag `O_CLOEXEC` in `open`, the kernel closes them during `exec`. In libraries, one should always set it.
- **`clone`** is the system call behind both `fork` and threads on Linux. Flags say what is shared: memory, open files, or even the view of the system. With new *namespaces*, a process sees only its own processes, folders and network. That is how containers such as Docker work: they are no virtual machines, but normal processes with a restricted view.
- **The environment** is inherited, too. `execve` is the actual system call, and gets it as a third argument. All other `exec` functions are built on top of it.
- **Process groups:** Ctrl+C sends `SIGINT` not only to one process, but to the whole group in the foreground. So `a | b | c` ends completely. A shell sets the groups with `setpgid`.

## Exercises [Core]

::: exercise 1 How often?
How many times does this program print `x`? Draw the processes as a tree.

```c file=ex1.c std=gnu17
#include <stdio.h>
#include <sys/wait.h>
#include <unistd.h>

int main(void)
{
    fork();
    fork();
    printf("x\n");
    fflush(stdout);
    while (wait(NULL) != -1) {
        /* go on until there are no children left */
    }
    return 0;
}
```

Then insert a third `fork();` below the second one, and predict again. And how many children does the very first process have then?

::: hint
After the first `fork`, there are two processes. Which of them execute the second `fork`?
:::

::: solution
```output for=ex1.c
x
x
x
x
```

Four times. After the first `fork`, there are two processes, and both execute the second one.

The first process has two children, one from each `fork`. The child from the first `fork` has a child of its own, the grandchild. That makes 1 + 2 + 1 = 4 processes.

With three calls, there are 8 processes, because each call doubles the number. The very first process has three children then.
:::
:::

::: exercise 2 Run and report
Complete `run`. It starts a program, waits for it, and returns its exit status (or 128 + signal). If the program does not exist, the child prints the reason to stderr, and ends with 127. `main` starts what is given as arguments: `./ex2 echo hi`.

```c file=ex2-start.c std=gnu17 starter
#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

static int run(char *argv[])
{
    /* TODO: fork, execvp, waitpid */
    (void)argv;
    return 0;
}

int main(int argc, char *argv[])
{
    if (argc < 2) {
        fprintf(stderr, "Usage: ex2 PROGRAM...\n");
        return 2;
    }
    printf("exit status %d\n", run(argv + 1));
    return 0;
}
```

::: hint
`argv + 1` is already a complete array for `execvp`: the name first, and `NULL` at the end. The C standard guarantees that `argv[argc]` is `NULL`.
:::

::: solution
```c file=ex2.c std=gnu17 args="echo hi there"
#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

static int run(char *argv[])
{
    int status = 0;

    fflush(stdout);

    pid_t child = fork();

    if (child == -1) {
        perror("fork");
        return -1;
    }
    if (child == 0) {
        execvp(argv[0], argv);
        fprintf(stderr, "%s: %s\n", argv[0], strerror(errno));
        _exit(127);
    }
    while (waitpid(child, &status, 0) == -1) {
        if (errno != EINTR) {
            perror("waitpid");
            return -1;
        }
    }
    return WIFEXITED(status) ? WEXITSTATUS(status) : 128 + WTERMSIG(status);
}

int main(int argc, char *argv[])
{
    if (argc < 2) {
        fprintf(stderr, "Usage: ex2 PROGRAM...\n");
        return 2;
    }
    printf("exit status %d\n", run(argv + 1));
    return 0;
}
```

```output for=ex2.c
hi there
exit status 0
```

```output for=ex2.c args="no-such-program"
no-such-program: No such file or directory
exit status 127
```

```output for=ex2.c args="sh -c 'kill -9 $$'"
exit status 137
```

In the last test, a shell kills itself with signal 9.
:::
:::

::: exercise 3 Three workers, too many lines
This program should start three children. Each one prints its number, and at the end, the parent prints `all done`. But many more lines appear. Repair it. The children should work one after the other, so that the order is always the same.

```c file=ex3-start.c std=gnu17 starter
#include <stdio.h>
#include <sys/wait.h>
#include <unistd.h>

int main(void)
{
    for (int i = 1; i <= 3; i++) {
        pid_t child = fork();

        if (child == 0) {
            printf("worker %d\n", i);
            fflush(stdout);
        }
        wait(NULL);
    }
    printf("all done\n");
    return 0;
}
```

::: hint
What does a child do after it has printed its line?
:::

::: solution
```c file=ex3.c std=gnu17
#include <stdio.h>
#include <sys/wait.h>
#include <unistd.h>

int main(void)
{
    for (int i = 1; i <= 3; i++) {
        pid_t child = fork();

        if (child == -1) {
            perror("fork");
            return 1;
        }
        if (child == 0) {
            printf("worker %d\n", i);
            fflush(stdout);
            _exit(0);
        }
        waitpid(child, NULL, 0);
    }
    printf("all done\n");
    return 0;
}
```

```output for=ex3.c
worker 1
worker 2
worker 3
all done
```

The children had stayed in the loop. The first one went on with `i = 2`, and started children itself. In the end, there were 8 processes, and `all done` appeared 8 times.

If the workers are supposed to work *at the same time*, first start all three in one loop, and then wait three times in a second one. Then the order of the lines is random.
:::
:::

::: exercise 4 Try again
Write `ex4.c`. `./ex4 N PROGRAM ARGUMENTS...` starts the program. If it does not return 0, it is started again, at most N times altogether (N from 1 to 10). After each failure, `attempt K: exit status S` appears on standard output. After a success, `ok after K attempts`, and it returns 0. If all attempts have failed, `given up`, and it returns 1. Wrong use: `Usage: ex4 N PROGRAM...` on stderr and 2.

::: hint
You can take over `run` from exercise 2 without any change. What is new is only a loop in `main`.
:::

::: solution
```c file=ex4.c std=gnu17 args="3 false" exit=1
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

static int run(char *argv[])
{
    int status = 0;

    fflush(stdout);

    pid_t child = fork();

    if (child == -1) {
        perror("fork");
        return -1;
    }
    if (child == 0) {
        execvp(argv[0], argv);
        fprintf(stderr, "%s: %s\n", argv[0], strerror(errno));
        _exit(127);
    }
    while (waitpid(child, &status, 0) == -1) {
        if (errno != EINTR) {
            perror("waitpid");
            return -1;
        }
    }
    return WIFEXITED(status) ? WEXITSTATUS(status) : 128 + WTERMSIG(status);
}

int main(int argc, char *argv[])
{
    char *end = NULL;
    long most = argc >= 3 ? strtol(argv[1], &end, 10) : 0;

    if (most < 1 || most > 10 || *end != '\0') {
        fprintf(stderr, "Usage: ex4 N PROGRAM...\n");
        return 2;
    }
    for (long attempt = 1; attempt <= most; attempt++) {
        int result = run(argv + 2);

        if (result == 0) {
            printf("ok after %ld attempts\n", attempt);
            return 0;
        }
        printf("attempt %ld: exit status %d\n", attempt, result);
    }
    printf("given up\n");
    return 1;
}
```

```output for=ex4.c
attempt 1: exit status 1
attempt 2: exit status 1
attempt 3: exit status 1
given up
```

```output for=ex4.c args="5 echo done" exit=0
done
ok after 1 attempts
```

```output for=ex4.c args="x false" exit=2
Usage: ex4 N PROGRAM...
```

A program that succeeds only the second time: `./ex4 5 sh -c 'test -e flag || { touch flag; exit 1; }'`. The first time, the file `flag` is missing. It is created, and the shell returns 1. The second time, it is there.
:::
:::

::: challenge 5 Your own shell
Write `ex5.c`, a small shell. It prints `$ `, reads a line, splits it at the spaces, and starts the program. Then it goes on with the next line. In addition:

- `cd FOLDER` changes the folder, with the function `chdir(name)`, which returns -1 for an error. `exit` ends the shell. Both without a new process. Think of the story at the beginning.
- An empty line does nothing. At most 20 words per line, others are ignored.
- If a program does not return 0, the shell prints `[S]` with its exit status.
- If `cd` fails, `cd: NAME: REASON`. Without a folder: `cd: which folder?` Both on standard output.
- The end of the input ends the shell, too.

::: hint
`fgets` for the line, and `strtok(line, " \n")` for splitting, as in [Building and splitting strings](06-12-building-and-splitting-strings.md). Do not forget the `NULL` behind the last word.
:::

::: hint
Before `fork`, empty the buffer. Otherwise, the prompt `$ ` appears twice in some cases.
:::

::: solution
```c file=ex5.c std=gnu17 input="echo Hello   World\ncd /\npwd\n\ncd /no/such\nfalse\ncd\nexit\n"
#include <errno.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

enum { WORDS = 20, LINE = 1000 };

static int run(char *argv[])
{
    int status = 0;

    fflush(stdout);

    pid_t child = fork();

    if (child == -1) {
        perror("fork");
        return -1;
    }
    if (child == 0) {
        execvp(argv[0], argv);
        fprintf(stderr, "%s: %s\n", argv[0], strerror(errno));
        _exit(127);
    }
    while (waitpid(child, &status, 0) == -1) {
        if (errno != EINTR) {
            perror("waitpid");
            return -1;
        }
    }
    return WIFEXITED(status) ? WEXITSTATUS(status) : 128 + WTERMSIG(status);
}

/* Must run in the shell itself: a child would only change its own folder. */
static void change_folder(const char *name)
{
    if (name == NULL) {
        printf("cd: which folder?\n");
    } else if (chdir(name) == -1) {
        printf("cd: %s: %s\n", name, strerror(errno));
    }
}

/* false: end the shell */
static bool execute(char *line)
{
    char *words[WORDS + 1] = {NULL};
    int count = 0;

    for (char *w = strtok(line, " \n"); w != NULL && count < WORDS; w = strtok(NULL, " \n")) {
        words[count] = w;
        count++;
    }
    if (count == 0) {
        return true;
    }
    if (strcmp(words[0], "exit") == 0) {
        return false;
    }
    if (strcmp(words[0], "cd") == 0) {
        change_folder(words[1]);
        return true;
    }

    int result = run(words);

    if (result != 0) {
        printf("[%d]\n", result);
    }
    return true;
}

int main(void)
{
    char line[LINE];

    do {
        printf("$ ");
        fflush(stdout);
    } while (fgets(line, sizeof line, stdin) != NULL && execute(line));
    return 0;
}
```

```output for=ex5.c
$ echo Hello   World
Hello World
$ cd /
$ pwd
/
$
$ cd /no/such
cd: /no/such: No such file or directory
$ false
[1]
$ cd
cd: which folder?
$ exit
```

After `cd /`, the program `pwd` really prints `/`. The current folder is inherited by the child. So `cd` in the shell works for all commands that follow.

One thing is still missing: `ls > list.txt` and `ls | wc`. Your shell would hand over `>` to `ls` as if it were a file name. What is needed for it comes in the next chapter.
:::
:::

## Quiz [Core]

```quiz
Q: `fork` returns 0. Who is reading this 0?
- [x] the child :: Yes. The parent gets the PID of the child.
- [ ] the parent, because everything went well :: For the parent, success is a positive number.
- [ ] both :: Then one could not tell them apart.
why: The return value is the only difference between the two.

Q: A child sets a global variable to 5. What does the parent see?
- [ ] 5, because global variables are shared :: This is so with threads.
- [ ] 5, but only after `wait` :: `wait` only brings the status.
- [x] the old value :: Yes. Each process has its own memory.
why: From `fork` on, both go separate ways.

Q: Why is `cd` not a program of its own?
- [ ] It would be too slow :: This does not matter.
- [x] It would only change the folder of its own process :: Yes, and this process ends immediately.
- [ ] Only the kernel may change folders :: `chdir` is a system call that everybody may use.
why: What belongs to a process can only be changed by the process itself.

Q: `ps` shows a process with the state `Z`. What is missing?
- [ ] a `kill -9` :: It is already dead.
- [ ] more memory :: A zombie needs nearly nothing.
- [x] a `wait` in its parent :: Yes. The result has not been collected yet.
why: The kernel keeps the status until somebody asks for it.

Q: What must come after a failed `execvp` in the child?
- [x] a message and `_exit` :: Yes. Otherwise, the child goes on with the code of the parent.
- [ ] a second `fork` :: This makes the problem larger.
- [ ] `return` to the caller :: Then the program exists twice from here on.
why: The child is a complete copy, with everything that the program was still going to do.
```

::: summary
- A process is a running program with its own memory, its own table of files, and a PID.
- `fork` doubles the process, and returns twice: 0 in the child, the PID of the child in the parent.
- `exec` replaces the program in the present process. It returns only if it has failed.
- `waitpid` waits, and brings the status. Ask with `WIFEXITED` and `WEXITSTATUS`.
- A child that has ended and was not collected is a zombie. For each `fork`, there must be a `wait`.
- What a child changes in itself, the parent never notices: variables, current folder, environment.

| Task | Code |
|---|---|
| double | `pid_t child = fork();` |
| in the child | `if (child == 0) { ... _exit(0); }` |
| start another program | `execvp(argv[0], argv); ... _exit(127);` |
| wait | `waitpid(child, &status, 0)` |
| the number at the end | `if (WIFEXITED(status)) ... WEXITSTATUS(status)` |
| only look if one has ended | `waitpid(-1, &status, WNOHANG)` |
| who am I, who is my parent? | `getpid()`, `getppid()` |
:::

Two processes have separate memory. So how can they work together? How does the output of `ls` get into `wc`, if you type `ls | wc`? For this, the kernel offers a tube with two ends, and the gap between `fork` and `exec` gets its great moment: [Pipes](15-05-pipes.md).
