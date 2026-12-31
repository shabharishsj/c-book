# GDB cheat sheet

Build with `-g`, best with `-O0` or `-Og`. The method behind it is in [A debugging method](12-01-a-debugging-method.md), and all commands with examples in [GDB in depth](12-02-gdb-in-depth.md).

## Start and stop [Core]

| Command | Short | Meaning |
|---|---|---|
| `gdb ./program` | | start |
| `gdb --args ./program a b` | | start with arguments for the program |
| `gdb ./program core` | | look at a crashed program. The file `core` needs `ulimit -c unlimited` before the crash, see [After the crash](12-03-after-the-crash.md) |
| `gdb -p PID` | | attach to a running one. On Ubuntu only with `sudo` |
| `run`, `run < input.txt` | `r` | start the program |
| `start` | | start, and stop at the beginning of `main` |
| Ctrl+C | | stop it now |
| `kill`, `quit` | `k`, `q` | end the program, end GDB |

## Breakpoints [Core]

| Command | Stops |
|---|---|
| `break main` (`b`) | at the function |
| `break file.c:42` | at the line |
| `break 42 if i == 100` | only if the condition is true |
| `tbreak main` | only once |
| `watch x` | when `x` changes |
| `watch -l p->count` | when this place in memory changes, wherever we are |
| `rwatch x`, `awatch x` | when it is read, when it is read or changed |
| `catch syscall write` | at a system call |
| `info breakpoints` (`i b`) | list of all |
| `delete 2`, `disable 2`, `enable 2` | remove, switch off, switch on |
| `ignore 2 99` | skip the next 99 times |
| `commands 2` ... `end` | do this each time at breakpoint 2 |
| `dprintf 42,"i=%d\n",i` | print something there, and go on |

## Go on [Core]

| Command | Short | Meaning |
|---|---|---|
| `next` | `n` | one line, over functions |
| `step` | `s` | one line, into functions |
| `finish` | `fin` | until the end of this function |
| `until 50` | `u` | until line 50 |
| `continue` | `c` | until the next breakpoint |
| `stepi`, `nexti` | `si`, `ni` | one machine instruction |
| Enter | | the last command once more |

## Look [Core]

| Command | Short | Meaning |
|---|---|---|
| `backtrace`, `bt full` | `bt` | how did we get here? (`full`: with all local variables) |
| `frame 2`, `up`, `down` | `f` | go to another level |
| `list` | `l` | the source around here |
| `info locals`, `info args` | `i lo`, `i ar` | all local variables, all arguments |
| `print x`, `print *p` | `p` | a value |
| `print array`, `print *p@10` | | a whole array, ten elements beginning at the pointer p |
| `print s->name`, `print sizeof(s)` | | every C expression |
| `print/x n`, `/t`, `/c`, `/d` | | hexadecimal, binary, character, decimal |
| `display x` | | show it at each stop. `undisplay 1` ends this |
| `ptype struct node`, `whatis x` | | the type |
| `x/16xb p` | | 16 bytes of memory, hexadecimal |
| `x/4dw p` | | 4 numbers with 32 bits, decimal |
| `x/s p`, `x/5i $pc` | | a string, 5 instructions |
| `info registers`, `print $sp` | `i r` | the registers of the processor |
| `disassemble /s` | | assembly with the source |

The pattern of `x` is `x/COUNT FORMAT SIZE`. Formats: `x d u t c s i`. Sizes: `b` 1 byte, `h` 2, `w` 4, `g` 8.

## Change [Core]

| Command | Meaning |
|---|---|
| `set var x = 5` | give a variable a new value |
| `print f(3)` | call a function |
| `return 0` | leave the function now, with this result |
| `jump 42` | go on at another line |

## Threads, tasks, processes [Core]

`info threads`, `thread 2`, `thread apply all bt`. To follow the child after a `fork`, type this *before* the `fork` happens: `set follow-fork-mode child`.

## Going backwards [Deeper]

Start the program first, for example with `start`. Then `record` begins the recording. After that, `reverse-next`, `reverse-step` and `reverse-continue` go back in time. Only for short pieces, because it is slow.

## With a chip [Core]

| Command | Meaning |
|---|---|
| `gdb-multiarch firmware.elf` | the debugger for other processors |
| `target remote :3333` | connect to OpenOCD (QEMU: `:1234`) |
| `load` | write the program to the flash |
| `monitor reset halt` | a command for OpenOCD |
| `info registers`, `x/8xw $msp`, `x/8xw $psp` | the frame on the stack after a fault. Tasks of an RTOS use `$psp`. Stop at the first instruction of the handler |
| `hbreak main` | a breakpoint in hardware, for code in the flash |

QEMU waits for GDB with `-S -gdb tcp::1234`. See [Hardware debugging](19-12-hardware-debugging.md).

## Settings and scripts [Core]

| Command | Meaning |
|---|---|
| `set pagination off` | do not stop after each page |
| `set print pretty on` | structures over several lines |
| `set logging enabled on` | also write everything to `gdb.txt` |
| `source file.gdb` | carry out commands from a file |
| `gdb -batch -ex run -ex bt ./program` | everything in one command, for scripts |
| `layout src`, Ctrl+X A | the source in a window of its own |

Commands in `~/.gdbinit` are carried out at each start.

## Everything in one session [Core]

This program has a mistake. It should print the sum of the three numbers, so 60:

```c file=sum.c broken sanitize-off="the session below finds the mistake" varying-output
#include <stdio.h>

static int sum_of(const int *values, int count)
{
    int sum = 0;

    for (int i = 1; i < count; i++) {
        sum += values[i];
    }
    return sum;
}

int main(void)
{
    int values[] = {10, 20, 30};

    printf("%d\n", sum_of(values, 3));
    return 0;
}
```

```output for=sum.c match="50"
50
```

```console match="10, 20, 30[\s\S]*i = 1[\s\S]*= 50"
$ gcc -std=c17 -g sum.c -o sum
$ gdb -q -batch -ex 'break 8' -ex run -ex 'print *values@3' -ex 'info locals' -ex bt \
>     -ex 'delete' -ex finish ./sum 2>/dev/null | grep -v -e '^\[' -e '^Using' -e '^$'
Breakpoint 1 at 0x1188: file sum.c, line 8.
Breakpoint 1, sum_of (values=0x7fffffffe4cc, count=3) at sum.c:8
8	        sum += values[i];
$1 = {10, 20, 30}
i = 1
sum = 0
#0  sum_of (values=0x7fffffffe4cc, count=3) at sum.c:8
#1  0x00005555555551f3 in main () at sum.c:17
0x00005555555551f3 in main () at sum.c:17
17	    printf("%d\n", sum_of(values, 3));
Value returned is $2 = 50
```

At the first stop, `i` is already 1 and `sum` is still 0. So `values[0]` is left out: the loop must begin at 0.
