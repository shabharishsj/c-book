# Common errors

What does this message mean, and where do you look? First the messages of the compiler and the linker, then what a running program shows. The words are those of GCC 15. Other versions may use slightly different ones.

::: tip Always the first one
Read the *first* message, correct it, and build again. The others are often only consequences. The mistake is frequently in the line *before* the one that is shown. See [Reading error messages](01-05-reading-error-messages.md).
:::

## The compiler refuses [Core]

| Message | Usual cause |
|---|---|
| `expected ';' before 'return'` | the semicolon is missing at the end of the line before |
| `'m' undeclared (first use in this function)` | a typing mistake, or the variable lives in another block |
| `implicit declaration of function 'printf'` | the `#include` is missing, or the prototype, or a typing mistake |
| `expected declaration or statement at end of input` | a `}` is missing somewhere above |
| `missing terminating " character` | a quotation mark was not closed |
| `missing.h: No such file or directory` | the header is in another folder: `-I folder` |
| `too many arguments to function 'f'` | the call does not fit the prototype |
| `redefinition of 'n'` | the name exists twice in the same block, or an include guard is missing |
| `assignment of read-only variable 'n'` | it is `const` |
| `assignment to expression with array type` | arrays cannot be assigned: `memcpy`, or `strcpy` for texts |
| `storage size of 'x' isn't known` | the structure is only declared. Include its header, or use a pointer |
| `'q' is a pointer; did you mean to use '->'?` | you wrote `q.x`, but `q` is a pointer: `q->x` |
| `duplicate case value` | the same number twice in a `switch` |
| `... makes pointer from integer without a cast` | a `&` is missing, or a value stands where an address belongs |
| `initialization of 'int *' from incompatible pointer type` | the pointer has a different type than its target |

## The compiler warns [Core]

Take each of them as an error.

| Warning | Usual cause |
|---|---|
| `format '%d' expects argument of type 'int', but argument 2 has type 'long int'` | wrong letter: here `%ld`. See [printf and scanf formats](90-03-printf-and-scanf-formats.md) |
| `suggest parentheses around assignment used as truth value` | `=` in place of `==` |
| `'n' is used uninitialized` | the variable never got a value |
| `control reaches end of non-void function` | a `return` is missing on one of the ways |
| `comparison of integer expressions of different signedness` | `int` compared with `unsigned`. A negative number becomes huge |
| `unused variable 'n'` | left over, or a typing mistake somewhere else |
| `'f' defined but not used` | a `static` function that nobody calls |
| `excess elements in array initializer` | more values than places |
| `this statement may fall through` | a `break` is missing in a `switch` |
| `ignoring return value of ...` | an error could go unnoticed |

## The linker refuses [Core]

| Message | Usual cause |
|---|---|
| `undefined reference to 'f'` | the source file with `f` is not in the command, or `f` is `static` there |
| `undefined reference to 'pow'` | `-lm` is missing, or stands in front of the file. It belongs at the end |
| `undefined reference to 'main'` | the file with `main` is missing |
| `multiple definition of 'x'` | a variable or function is defined in two files, often because it stands in a header |
| `region 'flash' overflowed by ...` | the firmware is too large for the chip |

This is what the first message of the first table looks like in full:

```c file=e1.c should-fail
#include <stdio.h>

int main(void)
{
    printf("hi\n")
    return 0;
}
```

```output for=e1.c tool=compiler
e1.c: In function ‘main’:
e1.c:5:19: error: expected ‘;’ before ‘return’
    5 |     printf("hi\n")
      |                   ^
      |                   ;
    6 |     return 0;
      |     ~~~~~~
```

Look at the place that GCC shows: line 5, behind the `)`. The word `return` is only where GCC noticed it.

## The running program [Core]

| What you see | Usual cause | Tool |
|---|---|---|
| `Segmentation fault` | `NULL` or a wild pointer was followed, an index far outside, or endless recursion | `-fsanitize=address`, GDB: `bt` |
| `Aborted`, `Assertion ... failed` | an `assert` was not true | read the line, then `bt` |
| `double free or corruption`, `free(): invalid pointer` | freed twice, or not a pointer from `malloc` | `-fsanitize=address` |
| `malloc(): corrupted top size` | something was written behind the end of a block *earlier* | `-fsanitize=address` |
| `stack smashing detected` | a local array was overrun | `-fsanitize=address` |
| `Floating point exception` | a *whole-number* division by 0 | GDB |
| nothing at all, although `printf` was called | a crash before the buffer was sent off. Add `fflush(stdout)`. A `\n` is enough only on a terminal, and not in a file or pipe | [Buffering](09-17-buffering.md) |
| strange numbers such as 32767 or -1431655766 | a variable without a value, or a wrong `%` letter | Valgrind, `-Wall` |
| a result of 0 or a whole number in place of a fraction | `1 / 2` with whole numbers. Write `1.0 / 2` | [Numbers with a decimal point](02-05-numbers-with-a-decimal-point.md) |
| the program never ends | a loop whose condition never becomes false, `unsigned i >= 0`, or it waits for input | Ctrl+C in GDB, then `bt` |
| it skips a question to the user | `scanf` left a `'\n'` behind | [Reading input with scanf](03-03-reading-input-with-scanf.md) |
| a text is followed by rubbish | the `'\0'` is missing | `-fsanitize=address` |
| two equal texts are "different" | compared with `==` in place of `strcmp`, or a `'\n'` from `fgets` | |
| `0.1 + 0.2 == 0.3` is false | floating-point numbers are not exact | [How floating point works](04-13-how-floating-point-works.md) |
| it works with `-O0`, but not with `-O2` | undefined behaviour | `-fsanitize=undefined` |
| it works only with `printf` in between | undefined behaviour, or two threads | sanitizers, `-fsanitize=thread` |

## What the sanitizers say [Core]

| Report | Meaning |
|---|---|
| `heap-buffer-overflow` | outside of a block from `malloc` |
| `stack-buffer-overflow` | outside of a local array |
| `global-buffer-overflow` | outside of a global or `static` array |
| `heap-use-after-free` | used after `free` |
| `stack-use-after-return` | the address of a local variable was used after its function had ended. If GCC does not report it by itself: `ASAN_OPTIONS=detect_stack_use_after_return=1` |
| `detected memory leaks` | something was never freed |
| `signed integer overflow` | the result does not fit |
| `index 10 out of bounds for type 'int [10]'` | the index is too large |
| `load of null pointer` | `NULL` was followed |
| `shift exponent 32 is too large` | shifted by as many bits as the type has, or more |
| `load of misaligned address` | a cast to a type with a stricter alignment |
| `data race` | two threads without a lock |

## On the chip [Core]

| What you see | Usual cause |
|---|---|
| nothing happens at all | clock of the peripheral is off, wrong vector table, wrong linker script |
| it hangs in the default handler | an interrupt was switched on without a handler, or the name is wrong |
| HardFault | see [Decoding a HardFault](18-13-decoding-a-hardfault.md): read the registers of the fault, then the PC in the frame |
| it works in the debugger, but not alone | missing waiting time, or semihosting without a debugger |
| it restarts every second | the watchdog is not fed |
| the serial port shows rubbish | wrong baud rate or wrong clock |
| a variable changes "by itself" | stack overflow, an index outside, or `volatile` or a lock is missing |
| it works for hours, then no more | overflow of a counter, a leak, or a race with an interrupt |
