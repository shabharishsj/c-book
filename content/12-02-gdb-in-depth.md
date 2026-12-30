# GDB in depth

A small shop sells screws and locks. At the end of the day, the program says that there are *minus four* locks on the shelf:

```c file=stock.c broken
#include <stdio.h>
#include <string.h>

#define ITEMS 5

struct item {
    char name[8];
    int pieces;
    double price;
};

static struct item shelf[ITEMS] = {
    {"screw", 500, 0.05}, {"nut", 300, 0.04}, {"bolt", 120, 0.30},
    {"hinge", 40, 1.99}, {"lock", 12, 14.5}
};

static struct item *find(const char *name)
{
    for (int i = 0; i < ITEMS; i++) {
        if (strcmp(shelf[i].name, name) == 0) {
            return &shelf[i];
        }
    }
    return NULL;
}

static void take(const char *name, int count)
{
    struct item *item = find(name);

    if (item != NULL) {
        item->pieces -= count;
    }
}

int main(void)
{
    const char *orders[] = {"nut", "bolt", "screw", "lock", "nut", "lock", "bolt"};
    const int counts[] = {100, 20, 250, 7, 50, 9, 30};

    for (int i = 0; i < 7; i++) {
        take(orders[i], counts[i]);
    }
    printf("lock: %d pieces\n", find("lock")->pieces);
    return 0;
}
```

```output for=stock.c
lock: -4 pieces
```

Which of the orders was it? With seven orders, one finds it by reading. Imagine that there are seventy thousand. You could step through the program with `next`, and press Enter seventy thousand times. Or you give the debugger a job: "Let it run. Stop at the moment when the number of locks becomes negative. Then show me who it was."

```console match="Old value = 5[\s\S]*New value = -4[\s\S]*#1 .*main"
$ gcc -std=c17 -g stock.c -o stock
$ gdb -q -batch -ex 'break main' -ex run -ex 'watch shelf[4].pieces if shelf[4].pieces < 0' -ex continue -ex backtrace -ex 'frame 1' -ex 'print i' ./stock 2>&1 | tail -n 13
Hardware watchpoint 2: shelf[4].pieces

Hardware watchpoint 2: shelf[4].pieces

Old value = 5
New value = -4
take (name=0x555555556013 "lock", count=9) at stock.c:34
34	}
#0  take (name=0x555555556013 "lock", count=9) at stock.c:34
#1  0x0000555555555301 in main () at stock.c:42
#1  0x0000555555555301 in main () at stock.c:42
42	        take(orders[i], counts[i]);
$1 = 5
```

There is the answer. The number of locks went from 5 to -4 in the function `take`, which was called with `count=9`. The caller is `main`, and its variable `i` has the value 5 there (`$1 = 5`). So it was the sixth order: 9 locks, and only 5 were left. The function `take` does not check whether there are enough.

The most important word in this command was `watch`. You will get to know all the others in this chapter, too.

You know the basic commands from [Find your crash](05-01-find-your-crash.md): `run`, `break`, `next`, `step`, `continue`, `print`, `backtrace`. With them, you follow the program. In this chapter, you learn to let the program come to *you*: it stops only when something interesting happens. Which command is the right one depends on what you know already:

```flow alt="Does the program hang? Yes: Ctrl+C and backtrace. No: do you know which variable is wrong? Yes: watch. No: do you know in which function it happens? Yes: break with a condition. No: halve the program with breakpoints."
Does the program hang? -yes-> Ctrl+C, then `backtrace`
Does the program hang? -no-> Do you know *which variable* is wrong? -yes-> `watch` it
Do you know *which variable* is wrong? -no-> Do you know *in which function* it happens? -yes-> `break` there, with a condition
Do you know *in which function* it happens? -no-> Halve the program, with a breakpoint in the middle
```

::: goals
- Look at any piece of data: structures, arrays, memory
- Stop only when a condition holds, or after a certain number of times
- Let GDB watch a variable, and find out who changes it
- Move through the calls, and try out a repair without translating again
- Let GDB write a log, without changing the program
:::

## How to read this chapter [Core]

Normally, you start GDB, and type one command after the other: `gdb ./stock`. In a book, this looks confusing. So the examples here hand over all commands at once: `-ex 'command'` for each one, and `-batch` for "end when you are finished". You can type the same commands by hand, at the prompt `(gdb)`, without `-ex` and without the quotes. Do that. Reading about a debugger is like reading about swimming.

(`-q` means "quiet", without the greeting. At the start, GDB prints some lines about threads and libraries. In the examples, `tail`, `grep` and `cut` leave out what is not needed. And your addresses will be different.)

Three things make life at the prompt easier:

- **Enter alone** repeats the last command. So for ten steps, type `next` once, and then press Enter nine times.
- **Short forms** are enough, as long as they are clear: `b` for `break`, `r` for `run`, `c` for `continue`, `n`, `s`, `p` for `print`, `bt` for `backtrace`.
- **The Tab key** completes names of functions and variables. And `help watch` explains a command.

With **Ctrl+X, then A**, GDB divides the window. At the top, you see your source text with the present line, and below, you type. The same keys switch it off again. (VS Code shows the same with the mouse. In the background, GDB does the work there, too.)

## Look at everything [Core]

`print` can do much more than show a number. We stop at the first call of `take`:

```console match="pieces = 300[\s\S]*= 120"
$ gcc -std=c17 -g stock.c -o stock
$ gdb -q -batch -ex 'break take' -ex run -ex 'print name' -ex 'print shelf[1]' -ex 'print shelf[1].pieces * 2' -ex 'print sizeof shelf' ./stock 2>&1 | grep '^\$'
$1 = 0x555555556004 "nut"
$2 = {name = "nut\000\000\000\000", pieces = 300, price = 0.040000000000000001}
$3 = 600
$4 = 120
```

- A whole **structure** at once, with the names of its members. For a long one, `set print pretty on` puts each member on a line of its own.
- Any **expression** of C. GDB calculates with the present values.
- `$1`, `$2` are the numbers of the results. You can use them later: `print $2.pieces`.

(0.04 is shown as 0.040000000000000001. This is not a mistake of GDB. You know from [How floating point works](04-13-how-floating-point-works.md) that 0.04 has no exact form. GDB prints more digits than `printf`.)

`print counts` would show the whole array here, because GDB knows how long it is. But in a function that has got the array as a parameter, there is only a *pointer*. Then `print *p` shows one single element. With **`@`**, you say how many you want: "from here on, so many". It also works for a part of an array:

```console match="= \{100, 20, 250\}"
$ gcc -std=c17 -g stock.c -o stock
$ gdb -q -batch -ex 'break 42' -ex run -ex 'print *counts@3' -ex 'print *shelf@2' -ex 'info locals' ./stock 2>&1 | tail -n 6 | cut -c 1-150
42	        take(orders[i], counts[i]);
$1 = {100, 20, 250}
$2 = {{name = "screw\000\000", pieces = 500, price = 0.050000000000000003}, {name = "nut\000\000\000\000", pieces = 300, price = 0.040000000000000001}
i = 0
orders = {0x555555556004 "nut", 0x555555556008 "bolt", 0x55555555600d "screw", 0x555555556013 "lock", 0x555555556004 "nut", 0x555555556013 "lock", 0x5
counts = {100, 20, 250, 7, 50, 9, 30}
```

- `*counts@3` means: beginning with the element `*counts` (so `counts[0]`), three elements.
- **`info locals`** shows all local variables of this function at once. **`info args`** does the same for the parameters.

A letter behind a slash chooses the form:

| Command | Shows |
|---|---|
| `print/x n` | hexadecimal |
| `print/t n` | binary ("t" for *two*) |
| `print/d c` | as a decimal number, also for a `char` |
| `print/c n` | as a character |
| `ptype item` | the type, with all members |
| `x/8xb name` | the memory itself: 8 units, in hex, as **b**ytes |
| `x/s name` | the memory as a string |

**`x`** ("examine") is for looking at raw memory, as in a hex dump. After the slash stand a number, the form, and the size: `b` for 1 byte, `h` for 2, `w` for 4, and `g` for 8. What you leave out, GDB chooses by itself.

```console match="0x6e\s+0x75\s+0x74\s+0x00"
$ gcc -std=c17 -g stock.c -o stock
$ gdb -q -batch -ex 'break take' -ex run -ex 'print/x count' -ex 'print/t count' -ex 'x/8xb name' -ex 'x/s name' ./stock 2>&1 | tail -n 4
$1 = 0x64
$2 = 1100100
0x555555556004:	0x6e	0x75	0x74	0x00	0x62	0x6f	0x6c	0x74
0x555555556004:	"nut"
```

In the third line, there are the three letters of `nut`, 0x6e, 0x75 and 0x74, then the end mark 0x00. And behind it, the next string already begins. The compiler has put all these strings directly one after the other.

## Stop only when it matters [Core]

A breakpoint in a function that is called a million times is of little use. So give it a **condition**. Behind `if` stands any expression of C:

```console match="count=250\) at stock\.c"
$ gcc -std=c17 -g stock.c -o stock
$ gdb -q -batch -ex 'break take if count > 200' -ex run -ex backtrace ./stock 2>&1 | tail -n 3
29	    struct item *item = find(name);
#0  take (name=0x55555555600d "screw", count=250) at stock.c:29
#1  0x0000555555555301 in main () at stock.c:42
```

GDB stops at every call, checks the condition, and goes on by itself if it does not hold. You only see the one that you want. (Each check takes a little time. With millions of calls, this becomes slow. Then put the question into the program itself for a moment, for example `if (count > 200) { printf("here\n"); }`, and set an ordinary breakpoint at this `printf`.)

For strings, use a function that GDB knows by itself: `break take if $_streq(name, "lock")`.

More ways to choose the right moment:

| Command | Meaning |
|---|---|
| `break 32` | line 32 of the present file |
| `break list.c:120` | in another file |
| `tbreak main` | stop only *once* ("temporary") |
| `ignore 1 99` | pass over breakpoint 1 the next 99 times |
| `condition 1 count < 0` | give breakpoint 1 a (new) condition |
| `info breakpoints` | list all of them, with the number of hits |
| `disable 1`, `enable 1`, `delete 1` | switch off, on, remove |

`info breakpoints` helps with a trick. Suppose that the program crashes in a loop, but nobody knows in which round. Set a breakpoint in the loop, and `ignore 1 1000000`. Let it crash, and look at `info breakpoints`: "already hit 4711 times". Then `ignore 1 4710` and `run` again. Now the program stops at the last round before the crash.

```quiz
Q: A function `store(int index)` is called 10,000 times. For one call, `index` is negative. How do you find out who makes this call?
- [ ] `break store`, and then `continue` until it is negative :: This works, but you would press Enter up to 10,000 times.
- [x] `break store if index < 0`, `run`, `backtrace` :: Yes. GDB waits for the right call, and `backtrace` names the caller.
- [ ] `print index` in front of `run` :: Before the start, the parameter does not exist.
why: Say *when* you want to stop, and not only where.
```

## Who has changed this? [Core]

A breakpoint watches a place in the *code*. Sometimes you know the opposite: which *variable* is wrong, but not which of 200 lines does it. For that, there is the **watchpoint**. It stops wherever in the program the value changes. (A local variable exists only while its function is running. So one first stops in this function with `break`, and then says `watch`. For a global variable, `break main` is a good habit.)

```console match="Old value = 12[\s\S]*New value = 5[\s\S]*Old value = 5[\s\S]*New value = -4"
$ gcc -std=c17 -g stock.c -o stock
$ gdb -q -batch -ex 'break main' -ex run -ex 'watch shelf[4].pieces' -ex continue -ex continue ./stock 2>&1 | tail -n 13
Hardware watchpoint 2: shelf[4].pieces

Old value = 12
New value = 5
take (name=0x555555556013 "lock", count=7) at stock.c:34
34	}

Hardware watchpoint 2: shelf[4].pieces

Old value = 5
New value = -4
take (name=0x555555556013 "lock", count=9) at stock.c:34
34	}
```

Each time, GDB shows the old and the new value, and the line that would come *next*. The change itself was in the line that was carried out before it, here line 32. A watchpoint can have a condition, too. This is what we did at the beginning of the chapter.

| Command | Stops when somebody |
|---|---|
| `watch x` | *changes* `x` |
| `rwatch x` | *reads* `x` |
| `awatch x` | reads or changes it |
| `watch -l *p` | changes the memory to which `p` points *now* |

The last one is the most useful one for pointers. `watch p->count` also depends on `p`. If `p` later points somewhere else, or the function ends, this expression means something different, and the watchpoint is of no use any more. With `-l` ("location"), GDB works out the *address* once, and keeps watching this place, whatever happens to `p`.

This is the best tool for a certain kind of nightmare: a variable changes its value, although *no line in the program assigns anything to it*. Then somebody is writing beyond the end of an array next to it, or through an old pointer. The watchpoint does not care by what *name* the memory is changed.

```c file=trample.c broken sanitize-off="shows a write beyond an array on purpose"
#include <stdio.h>

struct box {
    int slots[4];
    int limit;
};

static void fill(int *slots, int count)
{
    for (int i = 0; i <= count; i++) {
        slots[i] = i * 10;
    }
}

int main(void)
{
    struct box b = {{0}, 100};

    fill(b.slots, 4);
    printf("limit %d\n", b.limit);
    return 0;
}
```

```output for=trample.c
limit 40
```

The limit was 100, and now it is 40. Nowhere does it say `limit = 40`. (The behaviour is undefined. Here, the value was written into the member that lies behind the array.) The variable `b` belongs to `main`. So we stop in `fill`, go up to `main` with `up`, and set the watchpoint there:

```console match="Old value = 100[\s\S]*New value = 40[\s\S]*fill \("
$ gcc -std=c17 -g trample.c -o trample
$ gdb -q -batch -ex 'break fill' -ex run -ex 'up' -ex 'watch -l b.limit' -ex continue -ex 'print i' ./trample 2>&1 | tail -n 6

Old value = 100
New value = 40
fill (slots=0x7fffffffe510, count=4) at trample.c:10
10	    for (int i = 0; i <= count; i++) {
$1 = 4
```

It was `fill`, with `i = 4`. An array with 4 places has no place number 4.

::: fun-fact Why only four?
GDB says "*Hardware* watchpoint". It does not compare the value after each line. That would be a hundred times slower. The processor does it: it has special registers for this, into which GDB writes the address. If the program then touches this address, the processor stops by itself. So a watchpoint costs no time at all.

On PC processors, there are exactly four such registers, DR0 to DR3, each one for at most 8 bytes. They have been there since the 80386 from 1985. If you want to watch a fifth variable, GDB refuses. If one thing alone is too large for the registers, such as a whole array, GDB carries out the program step by step and compares after each one. This is the slow method. Small chips have such registers, too, often two or four of them.
:::

## Move through the calls [Core]

When the program stands still, a pile of calls is open, as you know from [The stack up close](07-05-the-stack-up-close.md). You can look into each of these functions:

```console match="#1 .*main[\s\S]*= 5"
$ gcc -std=c17 -g stock.c -o stock
$ gdb -q -batch -ex 'break take if count == 9' -ex run -ex 'info args' -ex up -ex 'print i' -ex 'print orders[i]' -ex down -ex finish ./stock 2>&1 | tail -n 9
count = 9
#1  0x0000555555555301 in main () at stock.c:42
42	        take(orders[i], counts[i]);
$1 = 5
$2 = 0x555555556013 "lock"
#0  take (name=0x555555556013 "lock", count=9) at stock.c:29
29	    struct item *item = find(name);
main () at stock.c:41
41	    for (int i = 0; i < 7; i++) {
```

- **`up`** goes to the caller, and **`down`** goes back. With `frame 2`, you jump directly to number 2 of the `backtrace`. The program does not move at all while you do this. Only your view changes.
- **`finish`** lets the present function run to its end, and stops in the caller, directly behind the call. (That is why it shows line 41, the head of the loop, which comes next.) If the function hands back a value, GDB prints it.
- **`until 40`** runs on to line 40. Use it to get out of a loop.
- **`advance find`** runs on until the function `find` is reached.

### Try out a repair

You believe that you know the mistake. Before you change the source text and translate it again, try it out. GDB can change variables, and call functions:

```console match="lock: 5 pieces"
$ gcc -std=c17 -g stock.c -o stock
$ gdb -q -batch -ex 'break take if count == 9' -ex run -ex 'print find("lock")->pieces' -ex 'set var count = 0' -ex continue ./stock 2>&1 | tail -n 3
$1 = 5
lock: 5 pieces
[Inferior 1 (process 8767) exited normally]
```

- `print find("lock")->pieces` *calls* the function `find`, while the program stands still. Careful: if a function changes something, it really does that.
- **`set var count = 0`** changes the variable. Then the program goes on with this value. It is as if nobody had ordered locks the second time, so 5 are left. Now you know: if `take` refused such an order, the result would be right. The real repair, a check in `take`, belongs in the source text.

You can also go on somewhere else: `return` leaves the present function at once, without doing the rest of it. `return -1` also chooses the value that is handed back.

::: mental-model The stage with frozen actors
In [Find your crash](05-01-find-your-crash.md), the debugger was a film with a pause button. By now, it is more. Imagine a theatre in which you can call "stop". All actors freeze. You walk between them, look into their pockets, and read the letters in their hands. You may even exchange a letter. Then you call "go on", and the play continues with the new letter.

And you can hire a guard: "Stand beside this vase. As soon as somebody touches it, call stop." This is a watchpoint.

**Where this breaks down:** in the real world, time goes on. If the frozen program was talking to another computer, the other side does not wait. It hangs up. And a motor that was running goes on running.
:::

## Let GDB write the log [Core]

You want to see all calls, but not stop. In the program, you would write a `printf`, translate it again, and take it out again afterwards. GDB can do it for you, without changing the program:

```console match="take nut 100[\s\S]*take bolt 30"
$ gcc -std=c17 -g stock.c -o stock
$ gdb -q -batch -ex 'dprintf take,"take %s %d\n", name, count' -ex run ./stock 2>&1 | grep '^take'
take nut 100
take bolt 20
take screw 250
take lock 7
take nut 50
take lock 9
take bolt 30
```

**`dprintf PLACE,"format", values`** ("dynamic printf") prints a line each time, and goes on. The source text stays as it is. This is ideal if translating takes a long time.

If more should happen, you attach **commands** to a breakpoint. They stand between `commands` and `end`, and belong to the breakpoint that was set last. They are carried out at each stop. The easiest way is to write them into a file:

```text file=watch-locks.gdb
break take if $_streq(name, "lock")
commands
  silent
  printf "take %d of %d locks\n", count, shelf[4].pieces
  continue
end
run
```

```console match="7 of 12 locks[\s\S]*9 of 5 locks"
$ gcc -std=c17 -g stock.c -o stock
$ gdb -q -batch -x watch-locks.gdb ./stock 2>&1 | grep -E '^take|^lock'
take 7 of 12 locks
take 9 of 5 locks
lock: -4 pieces
```

- `silent` leaves out the usual message at each stop.
- `continue` as the last command lets the program go on.
- `-x FILE` reads the commands from a file. In GDB itself, `source watch-locks.gdb` does the same.

Such a file is worth keeping. If the mistake comes back in half a year, the tool for finding it is still there. You can also put commands that you always want, such as `set print pretty on`, into the file `~/.gdbinit`. GDB reads it at each start.

## A program that is already running [Core]

Sometimes, a program hangs. It does nothing, and does not end either. Do not kill it! It is a rare chance, because the failure is happening *right now*.

- If you have started it in GDB, press **Ctrl+C**. The program stops, and GDB is there. `backtrace` shows where it is hanging.
- If it runs somewhere else, attach GDB to it: **`gdb -p PID`**. You get the PID from `pgrep name`. When you leave GDB with `detach` and `quit`, the program goes on.

Here is a program that waits for something that never comes. (`usleep(1000)` from `unistd.h` pauses for a thousandth of a second. This function belongs to POSIX, hence `-std=gnu17`.)

```c file=hang.c part
#include <stdio.h>
#include <unistd.h>

static volatile int ready = 0;

static void wait_for_answer(void)
{
    while (!ready) {
        usleep(1000);
    }
}

int main(void)
{
    wait_for_answer();
    printf("done\n");
    return 0;
}
```

```console needs="sudo -n true" not-tested="attaching to another process needs special rights on Ubuntu; the text below explains it"
$ ./hang &
$ sudo gdb -q -p $(pgrep hang) -batch -ex 'backtrace 3'
```

(The `&` starts the program in the background. `kill %1` ends it afterwards.) Ubuntu allows this only to the administrator, or for programs that you have started from GDB itself. Hence the `sudo`. (Otherwise, any bad program could look into the memory of your browser.)

If you start the program from GDB, you need no special rights. Here, `timeout` plays your Ctrl+C. After two seconds, it sends the same signal:

```console match="wait_for_answer \(\) at hang\.c"
$ gcc -std=gnu17 -g hang.c -o hang
$ timeout -s INT 2 gdb -q -batch -ex run -ex backtrace ./hang 2>&1 | grep -o 'wait_for_answer () at hang.c:[0-9]*\|main () at .*'
wait_for_answer () at hang.c:9
main () at hang.c:15
```

::: in-firmware The same commands, over a cable
On a chip, GDB does not start the program itself. A small device, the *debug probe*, is connected to the chip by a cable. A program on your PC, for example OpenOCD, speaks with the probe, and offers a connection to GDB. You type `target remote :3333` (3333 is the number under which OpenOCD can be reached), and after that, everything is as you know it: `break`, `print`, `watch`.

Three differences matter:

- There are only a few **breakpoints**, often six. The program lies in the flash, and cannot simply be changed there. So the chip needs a register for each breakpoint.
- The parts of a chip, such as its pins and timers, are controlled by certain memory addresses. `x/1xw 0x40010800` reads such an address (the number is from a data sheet). You see directly whether the pin is really switched on.
- The chip stands still, but the world does not. If you stop in the middle of controlling a motor, it stays switched on. Good probes can switch off certain parts of the chip while it is stopped.
:::

::: bug-story The bug that no debugger could see
In 1996, the game *Crash Bandicoot* was being finished for the first PlayStation. Dave Baggett had written the part that saves the game on a small memory card. Now and then, saving failed, and often everything on the card was lost. Nobody knew why, and most of the time, it worked.

So Baggett made the program small. He threw out one large part of the game, and tried it many times: the failure still came. Then he threw out the next part. In this way, he went on for weeks, a few hours each time. In the end, almost nothing of the game was left. A few lines started the machine and wrote on the card. And still, it failed now and then.

In what was left, one line set the clock of the machine to 1000 ticks per second, in place of the usual 100. Without this line, the failure did not come any more. And there was a second clue: it came more often if somebody moved the controller in their hands. So he wrote a program of about 30 lines that showed the failure, and sent it to the maker, Sony. An engineer there first said that this was impossible. The next day, he called back: it was a mistake in the *hardware*. With the fast clock, the signals for the card and those for the controller disturbed each other.

The finished game avoids this: it sets the clock to the slow speed while something is being saved.

Programmers are right to suspect their own code first. It is the hardware perhaps once in a thousand times. But only a very small program can prove it. A debugger would not have helped here. The method from the last chapter did.
:::

## Mistakes everyone makes [Core]

::: mistake "optimized out"
```console match="optimized out"
$ gcc -std=c17 -g -O2 stock.c -o fast
$ gdb -q -batch -ex 'break take' -ex run -ex 'print count' ./fast 2>&1 | tail -n 1
$1 = <optimized out>
```

**What you see:** GDB jumps back and forth between lines, and does not know many variables.

**Why:** with `-O2`, functions are put into others, and variables disappear, as in [GCC for everyday work](11-02-gcc-for-everyday-work.md).

**Fixed:** build with `-g -O0`, or `-Og`, for example with the preset `debug`.

**How to avoid it:** a separate folder for the debug build. And if the failure appears *only* with `-O2`, use the sanitizers first.
:::

::: mistake The old program
You have corrected the source text, and GDB shows the new lines. But the program behaves as before, or GDB stops in strange places.

**What you see:** sometimes a message, "Source file is more recent than executable".

**Why:** GDB reads the source text only for showing it. What runs is the old program. The line numbers in it belong to the old text.

**Fixed:** build again. In GDB, you can type `make` for that, or `shell cmake --build build`. Then `run` starts the new version, and all your breakpoints are still there.

**How to avoid it:** build and start with one command: `cmake --build build && gdb ./build/program`.
:::

Some shorter ones:

- **`print name = "lock"`** with one `=` *changes* the variable. For comparing: `==`, and for strings `$_streq`.
- **Watching a local variable after the end of its function.** GDB says that the watchpoint is deleted, because the frame is gone.
- **`step` into `printf`.** You land in the C library, without its source text. `finish` brings you back. Use `next` for calls that you trust.
- **Arguments and input.** `run -t "2027-01-15 06:00" < input.txt` works as in the shell. Or start with `gdb --args ./program -t x`.
- **Forgetting `-g`.** `No symbol "count" in current context`. GDB then knows only the names of functions.

::: wondering
**Must I remember all of this?** No. With `break ... if`, `watch`, `backtrace`, `up` and `print`, you get very far. Come back to this page when you need more.

**Is `printf` bad, then?** Not at all. It is often faster, for example if you want to see how a value develops over a thousand rounds. A debugger is better when you do not know yet *what* you want to see. Good programmers use both.

**Can GDB go backwards?** Yes, in a small way. After `record`, GDB notes every instruction. Then `reverse-next` and `reverse-continue` work. This is very slow, and only good for short pieces. The tool `rr` does it for whole programs.
:::

## Going backwards, and types of your own [Deeper]

**Backwards.** You remember `trample.c`, in which the limit became 40. Here, the function `fill` first runs to its end, and is recorded. Then we go *back* to the last change of the limit:

```console match="Old value = 40[\s\S]*New value = 100"
$ gcc -std=c17 -g trample.c -o trample
$ gdb -q -batch -ex 'break fill' -ex run -ex record -ex finish -ex 'watch b.limit' -ex reverse-continue -ex 'print i' ./trample 2>&1 | tail -n 6

Old value = 40
New value = 100
fill (slots=0x7fffffffe510, count=4) at trample.c:11
11	        slots[i] = i * 10;
$1 = 4
```

Look at the values: "old" is 40, and "new" is 100, because time runs backwards. With this, you can ask the question that one really has when debugging: "where does this wrong value *come from*?"

(It does not work with every program. The recording does not understand some modern instructions of the processor, such as those in fast library functions. Then GDB reports it, and stops.)

**Python.** GDB contains the language Python. With it, one can write one's own commands, and teach GDB to print a linked list as a list. Many large projects bring such files along. The step-through tables in this book are also made by GDB with a few lines of Python.

**Several breakpoints with one command.** `rbreak ^list_` sets a breakpoint at every function whose name begins with `list_`.

**Catching events.** `catch syscall openat` stops at every opening of a file, and `catch signal SIGSEGV` at a crash. With `handle SIGUSR1 nostop noprint`, you tell GDB to leave a certain signal alone.

## The exact rules [Expert]

- For a normal breakpoint, GDB replaces the first byte of the instruction by a special one (`int3` on x86). That is why there can be any number of them. When it is hit, GDB puts the old byte back for a moment. `hbreak` uses a register of the processor instead.
- The line of a breakpoint is that of the first instruction *after* the preparation of the stack frame. At `break *take`, with a star, you stop at the very first instruction, and the parameters are not in their places yet.
- `watch` with a condition stops only if the value has changed *and* the condition holds. If the value is changed to the same value, nothing happens.
- `print` can call macros only if the program was translated with `-g3`.
- GDB switches off ASLR for programs that it starts itself, so that the addresses are the same in every run. `set disable-randomization off` switches it on again.
- `next` steps over calls, but a breakpoint *in* the called function still stops.

## Exercises [Core]

Save your answers in `my-work/12-02/`, and check them from there with
`python3 ../../tools/try.py 12-02 1`. Use GDB for the first three, even if you see the mistake at once. It is about the tool.

::: exercise 1 Predict, then change
What does this program print? Predict it, and then watch `x` with GDB: `break 7`, `run`, `watch x`, and then `continue` several times. (In line 7, `x` already has its start value.) How often does the value change?

```c file=ex1-start.c
#include <stdio.h>

int main(void)
{
    int x = 5;

    for (int i = 0; i < 4; i++) {
        x = x > 3 ? x - 2 : 3;
    }
    printf("%d\n", x);
    return 0;
}
```

```output for=ex1-start.c predict
3
```

GDB reports a change only if the new value is different from the old one. Now let your program do what GDB has done. Save it as `ex1.c`. It should print a line for each real change of `x`, and at the end, how many assignments and how many changes there were:

```
x: 5 -> 3
x = 3 after 4 assignments, 1 changes
```

::: hint
Remember the old value before the assignment, and compare afterwards.
:::

::: solution
```c file=ex1.c flags="-Wshadow -Wconversion"
#include <stdio.h>

int main(void)
{
    int x = 5;
    int assignments = 0;
    int changes = 0;

    for (int i = 0; i < 4; i++) {
        int old = x;

        x = x > 3 ? x - 2 : 3;
        assignments++;
        if (x != old) {
            printf("x: %d -> %d\n", old, x);
            changes++;
        }
    }
    printf("x = %d after %d assignments, %d changes\n", x, assignments, changes);
    return 0;
}
```

```output for=ex1.c
x: 5 -> 3
x = 3 after 4 assignments, 1 changes
```

In the first round, 5 becomes 3. In the other three, 3 is assigned to a 3. GDB is silent there, because there is nothing to see for it. (At the end of `main`, it also reports that the watchpoint was deleted, because `x` no longer exists.)
:::
:::

::: exercise 2 Complete the watcher
This program has a small memory of eight `int` values. All writing goes through the function `store`. Complete it so that it works like `watch ... if`: if the watched place is changed, and the new value is smaller than `limit`, it prints the place, the old and the new value, and the name of the writer. Then it stores the value in any case. Save the program as `ex2.c`.

```c file=ex2-starter.c starter
#include <stdio.h>

static int memory[8] = {10, 20, 30, 40, 50, 60, 70, 80};

struct watch {
    int place;
    int limit;                  /* report only values below this */
};

static const struct watch guard = {.place = 4, .limit = 0};

static void store(int place, int value, const char *writer)
{
    /* your code here */
}

int main(void)
{
    store(4, 25, "refill");
    store(3, -1, "refill");
    store(4, -5, "sell");
    store(4, -5, "sell");
    store(4, 12, "refill");
    store(4, -1, "repair");
    printf("memory[4] = %d\n", memory[4]);
    return 0;
}
```

It should print:

```
memory[4]: 25 -> -5 by sell
memory[4]: 12 -> -1 by repair
memory[4] = -1
```

::: hint
Three conditions must hold at the same time. Which ones?
:::

::: hint
The second `store(4, -5, "sell")` does not change anything, so there is no message.
:::

::: solution
```c file=ex2.c flags="-Wshadow -Wconversion"
#include <stdio.h>

static int memory[8] = {10, 20, 30, 40, 50, 60, 70, 80};

struct watch {
    int place;
    int limit;                  /* report only values below this */
};

static const struct watch guard = {.place = 4, .limit = 0};

static void store(int place, int value, const char *writer)
{
    int old = memory[place];

    if (place == guard.place && value != old && value < guard.limit) {
        printf("memory[%d]: %d -> %d by %s\n", place, old, value, writer);
    }
    memory[place] = value;
}

int main(void)
{
    store(4, 25, "refill");
    store(3, -1, "refill");
    store(4, -5, "sell");
    store(4, -5, "sell");
    store(4, 12, "refill");
    store(4, -1, "repair");
    printf("memory[4] = %d\n", memory[4]);
    return 0;
}
```

```output for=ex2.c
memory[4]: 25 -> -5 by sell
memory[4]: 12 -> -1 by repair
memory[4] = -1
```

In a chip without a debugger, one sometimes builds exactly such a guard into the program. It works only if everybody really uses `store`. A hardware watchpoint also sees those who go past it.
:::
:::

::: exercise 3 Who writes there?
A game counts lives and points. The player begins with 3 lives, collects five coins of 10 points, and should end with `3 lives, 50 points`. The program prints something else. There is no line that changes `lives`. Find the culprit with `watch -l`. Then repair the cause. There is also a second mistake. Save the program as `ex3.c`.

```c file=ex3-starter.c starter
#include <stdio.h>
#include <string.h>

struct game {
    int last_coins[4];          /* the last four coins */
    int lives;
    int points;
    int collected;
};

static void collect(struct game *g, int value)
{
    g->last_coins[g->collected] = value;
    g->collected++;
    g->points = value;
}

int main(void)
{
    struct game g = {.lives = 3};

    for (int i = 0; i < 5; i++) {
        collect(&g, 10);
    }
    printf("%d lives, %d points\n", g.lives, g.points);
    return 0;
}
```

::: hint
In GDB: `break collect`, `run`, `watch -l g->lives`, `delete 1`, `continue`. Then `print *g`.
:::

::: hint
Only the last *four* coins are to be kept. You have built such a ring in [Part 5](05-99-wrap-up.md), with `%`.
:::

::: solution
```c file=ex3.c flags="-Wshadow -Wconversion"
#include <stdio.h>

#define LAST 4

struct game {
    int last_coins[LAST];       /* the last four coins */
    int lives;
    int points;
    int collected;
};

static void collect(struct game *g, int value)
{
    g->last_coins[g->collected % LAST] = value;
    g->collected++;
    g->points += value;
}

int main(void)
{
    struct game g = {.lives = 3};

    for (int i = 0; i < 5; i++) {
        collect(&g, 10);
    }
    printf("%d lives, %d points\n", g.lives, g.points);
    return 0;
}
```

```output for=ex3.c
3 lives, 50 points
```

The fifth coin was written into `last_coins[4]`. There is no such place, and behind the array lies `lives`. So the player suddenly had 10 lives. The second mistake was `=` in place of `+=` for the points. A mistake like the first one can stay unnoticed for a long time, because the players will not complain about too many lives.
:::
:::

::: exercise 4 From an empty file
Write a tiny debugger prompt. The program `ex4.c` has an array `int memory[16]`, in which `memory[i]` is `i * i`. It prints no prompt, and reads commands from the standard input, one in each line:

- `p N` prints `memory[N] = V`.
- `x N COUNT` prints `COUNT` values from place `N` on, in one line, separated by spaces. `COUNT` must be at least 1. Otherwise, it is an unknown command.
- `set N V` stores `V` at place `N`, and prints nothing.
- `q` ends the program. The end of the input does the same.
- An empty line repeats the last command, as in GDB. At the beginning, it does nothing.
- For a place that does not exist (also in the middle of `x`), print `no memory at N`, with the first missing place. For everything else, print `unknown command`.

For

```
p 3
x 4 3
set 3 100
p 3

q
```

the answers are

```
memory[3] = 9
16 25 36
memory[3] = 100
memory[3] = 100
```

::: hint
Keep the last line in an array of its own. If the new line is empty, use the old one.
:::

::: hint
`sscanf(line, "x %d %d", &place, &count) == 2` recognises a command together with its numbers. Take care that `x 4 3` prints nothing if one of the places is missing: check first, then print.
:::

::: solution
```c file=ex4.c flags="-Wshadow -Wconversion" input="p 3\nx 4 3\nset 3 100\np 3\n\nq\n"
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

#define SIZE 16
#define LINE_SIZE 100

static int memory[SIZE];

/* false after a message if one of the places does not exist. */
static bool check(int place, int count)
{
    for (int i = 0; i < count; i++) {
        if (place < 0 || place >= SIZE - i) {
            printf("no memory at %d\n", place < 0 ? place : SIZE);
            return false;
        }
    }
    return true;
}

static void examine(int place, int count)
{
    if (!check(place, count)) {
        return;
    }
    for (int i = 0; i < count; i++) {
        printf("%s%d", i > 0 ? " " : "", memory[place + i]);
    }
    printf("\n");
}

/* false: end the program. */
static bool run(const char *line)
{
    int place = 0;
    int number = 0;

    if (strcmp(line, "q") == 0) {
        return false;
    }
    if (sscanf(line, "p %d", &place) == 1) {
        if (check(place, 1)) {
            printf("memory[%d] = %d\n", place, memory[place]);
        }
    } else if (sscanf(line, "x %d %d", &place, &number) == 2 && number > 0) {
        examine(place, number);
    } else if (sscanf(line, "set %d %d", &place, &number) == 2) {
        if (check(place, 1)) {
            memory[place] = number;
        }
    } else {
        printf("unknown command\n");
    }
    return true;
}

int main(void)
{
    char line[LINE_SIZE] = "";
    char last[LINE_SIZE] = "";

    for (int i = 0; i < SIZE; i++) {
        memory[i] = i * i;
    }
    while (fgets(line, sizeof line, stdin) != NULL) {
        line[strcspn(line, "\n")] = '\0';
        if (line[0] != '\0') {
            strcpy(last, line);
        }
        if (last[0] != '\0' && !run(last)) {
            break;
        }
    }
    return 0;
}
```

```output for=ex4.c
p 3
memory[3] = 9
x 4 3
16 25 36
set 3 100
p 3
memory[3] = 100

memory[3] = 100
q
```

```output for=ex4.c input="\nx 14 3\np 16\np -1\nfly\nx 14 2\n"

x 14 3
no memory at 16
p 16
no memory at 16
p -1
no memory at -1
fly
unknown command
x 14 2
196 225
```

In `check`, the comparison is `place >= SIZE - i`, and not `place + i >= SIZE`. So nothing can overflow, even if somebody types a very large number.
:::
:::

::: challenge 5 A backtrace of your own
Write a program that notes its own calls. The program `ex5.c` contains a small stack of names, with these functions:

- `void enter(const char *name, int value)` puts a call on it.
- `void leave(void)` takes the top one away.
- `void print_calls(void)` prints all open calls like GDB, the innermost one first.

Calculate the factorial of `n` with a recursive function `long factorial(int n)`, which calls `enter` at its beginning and `leave` in front of each `return`. At `n == 1`, before it returns, it calls `print_calls` once. `main` also begins with `enter("main", 0)`. For the argument 4, the output should be:

```
#0 factorial (1)
#1 factorial (2)
#2 factorial (3)
#3 factorial (4)
#4 main (0)
24
depth at the end: 1
```

- There is room for 8 calls. If there are more, they are counted, but not stored. In place of the missing ones, `print_calls` prints one line at the beginning, `(N calls not stored)`. The others keep their right numbers.
- Without an argument from 1 to 20, print `Usage: ex5 N` on `stderr`, and hand back 2.

::: hint
Two numbers: how deep are we, and how many places are there? Store only if the depth is smaller than 8.
:::

::: hint
Number 0 is the innermost call. If the depth is 21 and 8 are stored, the stored ones have the numbers 13 to 20.
:::

::: solution
```c file=ex5.c flags="-Wshadow -Wconversion" args="4"
#include <stdio.h>
#include <stdlib.h>

#define ROOM 8

struct call {
    const char *name;
    int value;
};

static struct call calls[ROOM];
static int depth = 0;

static void enter(const char *name, int value)
{
    if (depth < ROOM) {
        calls[depth] = (struct call){name, value};
    }
    depth++;
}

static void leave(void)
{
    depth--;
}

static void print_calls(void)
{
    int stored = depth < ROOM ? depth : ROOM;

    if (depth > stored) {
        printf("(%d calls not stored)\n", depth - stored);
    }
    for (int i = stored - 1; i >= 0; i--) {
        printf("#%d %s (%d)\n", depth - 1 - i, calls[i].name, calls[i].value);
    }
}

static long factorial(int n)
{
    enter("factorial", n);
    if (n == 1) {
        print_calls();
        leave();
        return 1;
    }

    long result = n * factorial(n - 1);

    leave();
    return result;
}

int main(int argc, char *argv[])
{
    char *end = NULL;
    long n = argc == 2 ? strtol(argv[1], &end, 10) : 0;

    if (n < 1 || n > 20 || *end != '\0') {
        fprintf(stderr, "Usage: ex5 N\n");
        return 2;
    }
    enter("main", 0);

    long result = factorial((int)n);

    printf("%ld\n", result);
    printf("depth at the end: %d\n", depth);
    return 0;
}
```

```output for=ex5.c
#0 factorial (1)
#1 factorial (2)
#2 factorial (3)
#3 factorial (4)
#4 main (0)
24
depth at the end: 1
```

```output for=ex5.c args="9"
(2 calls not stored)
#2 factorial (3)
#3 factorial (4)
#4 factorial (5)
#5 factorial (6)
#6 factorial (7)
#7 factorial (8)
#8 factorial (9)
#9 main (0)
362880
depth at the end: 1
```

```output for=ex5.c args="21" exit=2
Usage: ex5 N
```

The last line is a good test: if a `leave` were missing somewhere, the depth would not be 1 at the end. GDB does not need any of this. It reads the real stack, with the return addresses, and the table from `-g` tells it the names.
:::
:::

## Quiz [Core]

```quiz
Q: A variable gets a wrong value, and you do not know where. What do you use?
- [ ] `break` in every function :: You would have to guess in which one it happens.
- [x] `watch` on the variable :: Yes. GDB stops where it is changed, in whatever function.
- [ ] `backtrace` at the end of the program :: This shows only where you are now.
why: Breakpoints watch the code, and watchpoints watch the data.

Q: `int *p` points to 10 values. How do you see all of them?
- [ ] `print p` :: This shows the address.
- [ ] `print *p` :: This shows only the first value.
- [x] `print *p@10` :: Yes: beginning at `*p`, ten elements.
why: A pointer does not know how many elements there are. You have to say it.

Q: What does `up` do?
- [ ] The program goes back to the caller :: The program does not move.
- [x] It shows you the variables of the calling function :: Yes. Only the view changes. `finish` would let the program run up to there.
- [ ] It goes one line up in the source text :: `list` shows other lines.
why: All open functions still have their variables, and you can look at each of them.

Q: You type `print count = 0` in GDB. What happens?
- [ ] GDB compares, and prints 0 or 1 :: This would be `==`.
- [x] `count` is changed to 0, and GDB prints 0 :: Yes. `print` carries out any expression, also an assignment.
- [ ] An error, because `print` may not change anything :: It may.
why: In GDB, `=` and `==` are just as easy to mix up as in C.

Q: Your program hangs. What is the best first step?
- [ ] End it, and start it again with many `printf` :: Then you have to wait until it hangs again.
- [x] Stop it with Ctrl+C in GDB, or attach with `gdb -p`, and look at `backtrace` :: Yes. The failure is there right now.
- [ ] Wait a little longer :: Perhaps. But you can look at it while it is waiting.
why: A hanging program tells you exactly where it is.
```

## Summary [Core]

::: summary
- `print` shows structures, expressions, and with `@` whole arrays. `x` shows raw memory.
- `break PLACE if CONDITION` stops only when it matters.
- `watch` finds out who changes a value. `watch -l` keeps the address.
- `up`, `down` and `frame` move your view. `finish` and `until` move the program.
- `set var` and `return` try out a repair.
- `dprintf` and `commands` write a log without a new translation.
- Build with `-g -O0`, and always look at the *new* program.

| To do this | Type this |
|---|---|
| only one certain call | `break take if count > 200` |
| compare a string | `break take if $_streq(name, "lock")` |
| who changes it? | `watch shelf[4].pieces`, `continue`, `backtrace` |
| three elements | `print *counts@3` |
| all local variables | `info locals` |
| 8 bytes of memory | `x/8xb name` |
| look at the variables of the caller | `up` |
| run on, to the end of this function | `finish` |
| a log line at each call | `dprintf take,"%s %d\n", name, count` |
| commands from a file | `gdb -x FILE ./program` |
| a program that is running | `gdb -p PID` |
:::

For all of this, you must be there when it happens. But programs like to crash at night, at the customer's, or on the first day of your holiday. What is left then? More than one would think. A crashed program can leave behind its whole memory, and you can walk through it days later.
