# Inline assembly

This program asks the processor who made it:

```c file=cpu-name.c varying-output
#include <stdint.h>
#include <stdio.h>
#include <string.h>

int main(void)
{
    uint32_t a = 0;             /* question number 0: "who made you?" */
    uint32_t b = 0;
    uint32_t c = 0;
    uint32_t d = 0;
    char name[13] = "";

    __asm__ ("cpuid" : "+a" (a), "=b" (b), "+c" (c), "=d" (d));

    memcpy(name, &b, 4);
    memcpy(name + 4, &d, 4);
    memcpy(name + 8, &c, 4);
    printf("%s\n", name);
    return 0;
}
```

```output for=cpu-name.c
AuthenticAMD
```

The computer on which this book is tested has a processor from AMD. On one from Intel, the answer is `GenuineIntel`.

C has no word for this question. There is no operator for it and no function in the standard library. But the processor has an instruction for it, with the name `cpuid`. The strange line in the middle puts this one instruction into the C program.

In the last chapter, you learned to read assembly. Here you learn to write a single instruction of it inside a C function. The instruction itself is the easy part. The hard part is everything behind the colons, and most mistakes are made there. At the end of the chapter, you can explain every character of that line.

::: goals
- Put an instruction of the processor into a C function
- Tell the compiler what goes in, what comes out, and what else is changed
- Know when `volatile` and `"memory"` are needed
- Read the short functions that switch interrupts off and on
- Know when *not* to write assembly
:::

::: tip Which computer do you have?
The programs in this chapter need a processor of the kind x86-64, as in most PCs, and Linux, which you also have in WSL. Type `uname -m` in the terminal in which you compile. If it prints `x86_64`, everything here works. If it prints `aarch64`, for example in Ubuntu on a Mac with an Apple chip, you have an Arm processor, which does not know these instructions. Then use the website godbolt.org from the last chapter: choose "C" and a compiler with the name "x86-64 gcc". There, "Add new" and then "Execution Only" also runs the program. (The script `try.py` cannot check your answers then, so compare them with the text of the exercise.)
:::

## The compiler cannot read it [Core]

Assembly inside a C function is called **inline assembly**. It is not part of the C standard. It is an extension of GCC, and Clang understands the same form. Other compilers have other forms, or none.

The most important fact comes first: **GCC does not understand your instruction.** To GCC, it is only a piece of text. GCC copies this text into the assembly that it produces, and hands everything to the assembler. (You know this step from the stages of a build: C becomes assembly, and assembly becomes machine code.)

You can see this if you make a typing mistake. There is no instruction `addd`:

```c file=typo.c should-fail part
int next(int x)
{
    __asm__ ("addd $1, %0" : "+r" (x));
    return x;
}
```

```console match="no such instruction"
$ gcc -std=c17 -Wall -Wextra -Wpedantic -c typo.c
/tmp/cc09cb2A.s: Assembler messages:
typo.c:3: Error: no such instruction: `addd $1,%eax'
```

Look at the first line. The message comes from the *assembler*, and it is about a temporary file that ends in `.s`. The compiler itself had nothing to complain about.

So GCC cannot find out by itself which values your instruction needs and which ones it changes. You have to tell it. This is what the colons are for.

::: mental-model A sentence in a foreign language
You dictate a letter to a secretary. In the middle, you want one sentence in a language that the secretary cannot read. They copy it letter by letter. But they need to know how it fits into the rest of the letter. So for each such sentence, they give you a form with three questions:

1. What comes *out* of the sentence?
2. What does it *need*?
3. What else does it *disturb*?

The secretary arranges the rest of the letter according to your answers.

**Where this breaks down:** a good secretary asks back if an answer looks strange. The compiler never does. It believes every answer, also a wrong one, and it takes an empty field to mean "nothing".
:::

## The four parts [Core]

Here is an addition. For this alone, nobody needs assembly, because `a + b` does the same and is better. But you know the result, so you can watch the form.

```c file=first.c flags="-Wshadow -Wconversion"
#include <stdio.h>

int add(int a, int b)
{
    int result = a;

    __asm__ ("addl %1, %0"
             : "+r" (result)
             : "r" (b)
             : "cc");
    return result;
}

int main(void)
{
    printf("%d\n", add(30, 4));
    return 0;
}
```

```output for=first.c
34
```

The statement has four parts, with colons between them:

```layers alt="The four parts of the statement: the template with the text for the assembler, the outputs, the inputs, and the clobbers."
template | `"addl %1, %0"` | the text for the assembler
outputs | `"+r" (result)` | what comes out
inputs | `"r" (b)` | what goes in
clobbers | `"cc"` | what else is changed
```

Take them one after the other.

**`__asm__`** begins the statement. Many programs write `asm`. But with `-std=c17`, GCC does not know this short word, because it is not a keyword of C. `__asm__` always works.

**The template**, `"addl %1, %0"`, is the text that is copied. `%0` and `%1` are placeholders, a bit like those of `printf`. They stand for the **operands**, the C variables listed behind the colons. Outputs and inputs are counted together, beginning with 0. So `%0` is `result`, and `%1` is `b`.

**The outputs**: `"+r" (result)`. The text in quotes is called a **constraint**. It says where the value may be. `r` means "in some register, choose one yourself". The `+` means that the instruction reads this value *and* writes it.

**The inputs**: `"r" (b)`. This value should also be in a register. Without a `+` or `=`, it is only read.

**The clobbers**: `"cc"`. This is a list of further things that the instruction changes. "To clobber" means to hit something and spoil it. `cc` stands for *condition codes*: the place where the processor remembers the result of a comparison, for a following jump. These notes are also called the **flags**. An addition changes them too. So "changes the flags" always means: write `"cc"`.

### Target at the end

There is one trap in the template. The last chapter used the Intel notation, where the target stands first. In inline assembly for the PC, GCC expects the other notation, AT&T:

| | Intel (last chapter) | AT&T (inline assembly) |
|---|---|---|
| `eax = eax + esi` | `add eax, esi` | `addl %esi, %eax` |
| target | first | **last** |
| a register | `eax` | `%eax` |
| a number | `5` | `$5` |
| memory at the address in `rdi` | `[rdi]` | `(%rdi)` |
| size | often from the register | a letter: `l` for 4 bytes, `q` for 8 |

So `addl %1, %0` means: add `%1` to `%0`. On Arm there is only one notation, and the target stands first, as you know it.

### What GCC makes of it

Now look at the function in the finished assembly. This time without `-masm=intel`, so that everything is in the same notation:

```console
$ gcc -std=c17 -O1 -S -fcf-protection=none -fno-asynchronous-unwind-tables -o - first.c | sed -n '/^add:/,/ret/p'
add:
	movl	%edi, %eax
#APP
# 7 "first.c" 1
	addl %esi, %eax
# 0 "" 2
#NO_APP
	ret
```

Between `#APP` and `#NO_APP` stands your text. GCC has written registers in the places of the placeholders. `a` arrives in `edi` and `b` in `esi`, as the calling convention says. GCC copied `a` into `eax`, because `result` has to be returned there. Then it chose `eax` for `%0`, and `esi` for `%1`. So your instruction fits in without any detour.

This is why you should not write fixed registers into the template. If you leave the choice to GCC, it finds one that is convenient at this place.

```quiz
Q: In `__asm__ ("subl %1, %0" : "+r" (x) : "r" (y) : "cc");`, what happens?
- [ ] `y = y - x` :: In this notation, the target stands last. `%0` is `x`.
- [x] `x = x - y` :: Yes. `%0` is the first operand of the list, `x`, and it is the target.
- [ ] `x = y - x` :: `subl` subtracts the first one from the last one.
why: Count the operands from 0 through outputs and inputs, and read the template with the target at the end.
```

## Filling in the form [Core]

These constraints are enough for most purposes:

| Constraint | The value is |
|---|---|
| `"r"` | in any register |
| `"a"`, `"b"`, `"c"`, `"d"` | in exactly this register: `eax`, `ebx`, `ecx`, `edx`, or with 8 bytes `rax` and so on (only x86) |
| `"m"` | in memory |
| `"i"` | a constant that is known while compiling |

And for outputs, a sign comes before it:

| Sign | Meaning |
|---|---|
| `=` | is only written. The old value is lost. |
| `+` | is read and written |
| `=&` | like `=`, but needed in some statements with several instructions. The second mistake in "Mistakes everyone makes" shows when. |

Two things make longer statements easier to read. Operands can have names, in square brackets. Then you write `%[name]` and do not have to count. And if there is more than one instruction, each one gets its own line. In C, neighbouring string literals are joined, so you write `"\n\t"` at the end of each piece:

```c file=names.c flags="-Wshadow -Wconversion"
#include <stdio.h>

/* 10 * tens + ones */
static int join_digits(int tens, int ones)
{
    int result = tens;

    __asm__ ("imull $10, %[result]\n\t"
             "addl %[ones], %[result]"
             : [result] "+r" (result)
             : [ones] "r" (ones)
             : "cc");
    return result;
}

int main(void)
{
    printf("%d\n", join_digits(4, 2));
    return 0;
}
```

```output for=names.c
42
```

`imull $10, %[result]` multiplies `result` by 10, and `addl` adds `ones`. The `\n` ends the line for the assembler, as the end of a line does in a file. The `\t` only makes the output of `gcc -S` neat.

### Back to the processor's name

Now you can read the line from the beginning:

```c
__asm__ ("cpuid" : "+a" (a), "=b" (b), "+c" (c), "=d" (d));
```

The template contains no placeholders at all. `cpuid` always uses the same four registers. That is how the processor was built. So the constraints have to name these registers:

(The letter in quotes is the register, and the name in brackets is the C variable. They are only the same here to make it easy to remember.)

- `"+a" (a)`: before the instruction, the number of the question must be in `eax`. Afterwards, there is a part of the answer. So it is read and written.
- `"=b" (b)` and `"=d" (d)`: answers only.
- `"+c" (c)`: for some questions, `ecx` contains a second number. We put a 0 into it. Afterwards, it holds an answer.

There are no inputs, because `+` already covers them. And there are no clobbers: `cpuid` changes these four registers and nothing else. Colons at the end can be left out.

For question 0, the answer is a text of 12 characters, 4 in each register. The order is `ebx`, `edx`, `ecx`, which is why the program copies `b`, then `d`, then `c`.

## Things that GCC cannot see [Core]

### Memory

This function should write a 0 to the address in `p`:

```c file=lost-write.c broken flags="-O1"
#include <stdio.h>

static void clear(int *p)
{
    __asm__ volatile ("movl $0, (%0)" : : "r" (p));
}

int main(void)
{
    int x = 5;

    clear(&x);
    printf("%d\n", x);
    return 0;
}
```

```output for=lost-write.c
5
```

BROKEN - do not copy. (The word `volatile` is not the mistake. It is explained in the next section.) The 0 has really been written, but `printf` shows 5. With `-O0`, the same program prints 0.

Go through the form as GCC sees it. Outputs: none. Input: the *address* `p`. Clobbers: none. Nowhere does it say that the memory at this address is changed. So for GCC, `x` is still 5, and it passes the number 5 to `printf` without looking into the memory.

The repair is the word `"memory"` in the list of clobbers:

```c file=clear.c flags="-Wshadow -Wconversion"
#include <stdio.h>

static void clear(int *p)
{
    __asm__ volatile ("movl $0, (%0)" : : "r" (p) : "memory");
}

int main(void)
{
    int x = 5;

    clear(&x);
    printf("%d\n", x);
    return 0;
}
```

```output for=clear.c
0
```

**`"memory"`** says: "This statement reads or writes memory that is not in my lists." GCC then does two things. Before the statement, it stores all values that it was only keeping in registers. After it, it loads again what it needs.

With this, you can also read the line from [volatile](13-07-volatile.md) that you have used without an explanation:

```c
__asm__ volatile ("" : : : "memory");
```

The template is empty, so there is no instruction. There are no outputs and no inputs. Only the clobber is left. So the line produces no machine code, but GCC has to bring the memory up to date at this place. This is the barrier for the compiler.

If only one variable is concerned, there is a more exact way. The constraint `m` makes the variable itself an operand, in memory:

```c file=clear-exact.c part
void clear(int *p)
{
    __asm__ ("movl $0, %0" : "=m" (*p));
}
```

This says "I write to `*p`", and leaves everything else alone. GCC puts the address with its brackets into the place of `%0`, so there are none in the template any more.

### Registers

The same can happen with a register. This function should calculate `3 * a + b + c + d`. For the `3 * a`, the template needs a second register, and the programmer simply took `ecx`:

```c file=lost-register.c broken flags="-O1"
#include <stdio.h>

__attribute__((noinline))
static int total(int a, int b, int c, int d)
{
    __asm__ ("movl %0, %%ecx\n\t"
             "addl %%ecx, %0\n\t"
             "addl %%ecx, %0"
             : "+r" (a)
             :
             : "cc");
    return a + b + c + d;
}

int main(void)
{
    printf("%d\n", total(1, 10, 100, 1000));
    return 0;
}
```

```output for=lost-register.c
114
```

BROKEN - do not copy. The right result is 3 + 10 + 100 + 1000 = 1113.

The fourth argument of a function arrives in `ecx`. That is `d`, the 1000. The template writes a 1 over it. GCC does not know that, and still believes that `d` is in `ecx`. So it adds 3 + 10 + 100 + 1.

Two new things are in the template. A *fixed* register needs two percent signs, `%%ecx`, because a single `%` begins a placeholder. (`printf` has the same rule for its percent sign.) And `noinline` keeps GCC from inserting the function into `main`, so that the arguments really arrive in registers.

The repair is one more entry in the last list:

```c
: "cc", "ecx");
```

Now GCC keeps `d` somewhere else. With this change, the program prints 1113. An even better way is to let GCC choose this register as well. You will see it at the end of the second mistake below.

## When GCC throws your statement away [Core]

The processor has a counter that runs from the moment it is switched on, several billion steps per second. It is a clock with very small steps. The instruction `rdtsc` reads this counter. With it, one can measure how long a piece of code takes. The answer comes in two halves, the lower one in `eax` and the upper one in `edx`:

```c file=no-time.c broken flags="-O1"
#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>

static uint64_t read_counter(void)
{
    uint32_t low;
    uint32_t high;

    __asm__ ("rdtsc" : "=a" (low), "=d" (high));
    return (uint64_t)high << 32 | low;
}

int main(void)
{
    volatile int work = 0;
    uint64_t start = read_counter();

    for (int i = 0; i < 1000; i++) {
        work = i;
    }

    uint64_t end = read_counter();

    printf("%" PRIu64 " steps\n", end - start);
    return work != 999;
}
```

```output for=no-time.c
0 steps
```

BROKEN - do not copy. A loop that writes 1000 times takes 0 steps?

Look at the form again. The statement has outputs and no inputs. If nothing goes in, GCC concludes that the same thing must come out each time. It is as with `3 + 4`: whoever has calculated it once does not need to do it again. So GCC keeps only one of the two `rdtsc`, and uses its result twice. The difference is 0.

But this instruction gives a different answer each time. The word **`volatile`** says that:

```c file=time.c varying-output flags="-Wshadow -Wconversion"
#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>

static uint64_t read_counter(void)
{
    uint32_t low;
    uint32_t high;

    __asm__ volatile ("rdtsc" : "=a" (low), "=d" (high));
    return (uint64_t)high << 32 | low;
}

int main(void)
{
    volatile int work = 0;
    uint64_t start = read_counter();

    for (int i = 0; i < 1000; i++) {
        work = i;
    }

    uint64_t end = read_counter();

    printf("%" PRIu64 " steps\n", end - start);
    return work != 999;
}
```

```output for=time.c
1972 steps
```

Your number will be a different one, and it changes on each run.

The idea is the same as with a volatile variable: the statement must take place each time the program comes to it. Without the word, GCC may

- leave the statement out if nobody uses its outputs,
- carry it out once in place of several times,
- move it out of a loop.

(The variable `work` is volatile only so that GCC does not remove the empty loop. The last line uses its value once.)

So write `volatile` whenever the statement does more than calculate its outputs: waiting, switching something, reading something that changes. (A statement without any outputs is always treated as volatile. Many programmers still write the word, because it shows the purpose.)

And note what `volatile` does *not* do. It says nothing about memory. That is the task of `"memory"`. You often need both:

| Your instruction | Write |
|---|---|
| only calculates outputs from inputs | neither |
| gives a different result each time, or does something besides calculating | `volatile` |
| reads or writes memory outside of its lists | `"memory"` |
| does something besides calculating, and memory must be up to date at that moment | both |

```quiz
Q: An instruction starts a device. The device then reads an array that the program has just filled. What does the statement need?
- [ ] only `volatile` :: Then it takes place, but the values of the array could still be in registers.
- [ ] only `"memory"` :: This makes the array complete. But you should also say that the effect itself counts.
- [x] `volatile` and `"memory"` :: Yes. It must take place, and before that, the array must really be in memory.
why: `volatile` is about the statement itself, and `"memory"` is about everything around it.
```

## On the chip [Core]

On a PC, you will hardly ever need this. In firmware, you meet it early. These functions are for a Cortex-M:

```c file=chip.c part
#include <stdint.h>

/* Sleep until an interrupt comes. */
void wait_for_interrupt(void)
{
    __asm__ volatile ("wfi" : : : "memory");
}

/* Switch interrupts off. Returns the state before that. */
uint32_t interrupts_off(void)
{
    uint32_t before;

    __asm__ volatile ("mrs %0, primask\n\t"
                      "cpsid i"
                      : "=r" (before)
                      :
                      : "memory");
    return before;
}

/* Bring back the old state. */
void interrupts_restore(uint32_t before)
{
    __asm__ volatile ("msr primask, %0" : : "r" (before) : "memory");
}
```

```console needs="arm-none-eabi-gcc"
$ arm-none-eabi-gcc -std=c17 -O1 -mcpu=cortex-m3 -mthumb -S -o - chip.c | grep -v '^\s*[.@]' | grep -v '^@'
wait_for_interrupt:
	wfi
	bx	lr
interrupts_off:
	mrs r0, primask
	cpsid i
	bx	lr
interrupts_restore:
	msr primask, r0
	bx	lr
```

Each function has become one or two instructions, and a `bx lr` for returning. (The program was only translated here, not run, because these instructions exist only on the chip.)

- **`wfi`**, *wait for interrupt*, stops the processor until something happens. This saves electricity. A device with a battery spends most of its life in this instruction.
- **`cpsid i`** switches interrupts off. (The `i` belongs to it. With an `f`, it would also stop fault handlers.) `primask` is a special register, which contains 1 while they are off. `mrs` copies such a special register into a normal one, and `msr` copies back.

Interrupts are switched off for a **critical section**: a few lines in which nobody may interfere. You know the word from threads. For example, the main program changes a queue that an interrupt function also uses:

```c
uint32_t before = interrupts_off();

queue[write_place] = value;
write_place++;
interrupts_restore(before);
```

Now `"memory"` shows its purpose. Without it, GCC could move the writes to `queue` behind the last line, because nothing in the form connects them. Then the interrupts would already be on again.

And why does the function return the old state? Perhaps interrupts were *already* off when it was called, because the caller has a critical section of its own. If we simply switched them on at the end, we would open the caller's section too early.

::: in-firmware Somebody has already written them
You do not have to type these functions for each project. Arm publishes a collection of headers with the name **CMSIS**, and the manufacturers of Cortex-M chips deliver it with their own headers. There, the functions are called `__WFI()`, `__disable_irq()`, `__get_PRIMASK()` and `__set_PRIMASK(x)`. Inside, with GCC, they are inline assembly, much like the lines above. If you open the header `cmsis_gcc.h`, you can now read it.
:::

## First look for something ready-made [Core]

A mistake in the form is not reported by anybody. The program may run well for years, until a new version of the compiler chooses other registers. So inline assembly is the last choice, not the first.

```flow alt="Can C say it? Then write C. Otherwise: does the compiler have a built-in function or a header for it? Then use this. Otherwise write a small function with inline assembly."
Can C say it? -yes-> write C [good]
Can C say it? -no-> Is there a ready-made function? -yes-> use it [good]
Is there a ready-made function? -no-> write one small function with inline assembly
```

Often, GCC has a function that becomes exactly the instruction you want. Such functions are called **built-in functions** or **intrinsics**. The compiler knows what they do. So there is no form that could be wrong:

| Wanted | Ready-made |
|---|---|
| addition that notices an overflow | `__builtin_add_overflow` |
| turn the order of bytes around | `__builtin_bswap32` |
| count the bits that are 1 | `__builtin_popcount` |
| barrier for the compiler | `atomic_signal_fence` in `<stdatomic.h>` |
| read the step counter on x86 | `__rdtsc()` in `<x86intrin.h>` |
| `cpuid` | `__get_cpuid` in `<cpuid.h>` |
| the special instructions of a Cortex-M | CMSIS |

There is one for the program from the beginning, too. With `<cpuid.h>`, it needs no assembly of its own:

```c file=cpu-name2.c varying-output
#include <stdio.h>
#include <string.h>

#if defined(__x86_64__)
#include <cpuid.h>
#endif

static void find_name(char name[13])
{
    strcpy(name, "unknown");
#if defined(__x86_64__)
    unsigned int a = 0;
    unsigned int b = 0;
    unsigned int c = 0;
    unsigned int d = 0;

    if (__get_cpuid(0, &a, &b, &c, &d)) {
        memcpy(name, &b, 4);
        memcpy(name + 4, &d, 4);
        memcpy(name + 8, &c, 4);
        name[12] = '\0';
    }
#endif
}

int main(void)
{
    char name[13] = "";

    find_name(name);
    printf("%s\n", name);
    return 0;
}
```

```output for=cpu-name2.c
AuthenticAMD
```

The first 0 is the number of the question. `__get_cpuid` returns 0 if the processor does not know this question.

Now notice the `#if`. GCC defines `__x86_64__` only when it compiles for such a processor. On all others, the function answers "unknown", and the program can still be built. If you have to write assembly, do the same: one small function, with a clear name, and a way out for all other processors. The rest of the program then does not know that there is any assembly at all.

## Mistakes everyone makes [Core]

::: mistake Changing an input
A small loop, in order to wait for a moment. `jnz` jumps if the result was not zero. `1:` is a label, and `1b` means "the label 1, looking backwards".

```c file=input-changed.c broken flags="-O1"
#include <stdio.h>

/* BROKEN - do not copy */
static void wait_steps(int n)
{
    __asm__ volatile ("1:\n\t"
                      "subl $1, %0\n\t"
                      "jnz 1b"
                      :
                      : "r" (n)
                      : "cc");
}

int main(void)
{
    int n = 0;

    if (scanf("%d", &n) != 1 || n < 1) {
        return 1;
    }
    wait_steps(n);
    printf("waited %d steps\n", n);
    return 0;
}
```

```output for=input-changed.c input="1000\n"
1000
waited 0 steps
```

**What you see:** the first line is what was typed in. The program waits, and then says that it waited 0 steps. The variable `n` in `main` has changed, although `wait_steps` got only a copy of it.

**Why:** `"r" (n)` is an input, and an input is a promise: "I only read this." But `subl` counts the register down to 0. GCC inserted the function into `main` and saved itself the copy, because it relied on the promise. So the register that is counted down is the one in which `main` keeps its own `n`.

**The fixed version:** `n` is read and written, so it belongs to the outputs with a `+`. Then GCC makes a copy, if `n` is still needed.

```c file=input-fixed.c flags="-Wshadow -Wconversion" input="1000\n"
#include <stdio.h>

static void wait_steps(int n)
{
    __asm__ volatile ("1:\n\t"
                      "subl $1, %0\n\t"
                      "jnz 1b"
                      : "+r" (n)
                      :
                      : "cc");
}

int main(void)
{
    int n = 0;

    if (scanf("%d", &n) != 1 || n < 1) {
        return 1;
    }
    wait_steps(n);
    printf("waited %d steps\n", n);
    return 0;
}
```

```output for=input-fixed.c
1000
waited 1000 steps
```

**How to avoid it:** go through the template, and look at each target. Is it a placeholder? Then this operand must have a `+` or a `=`. Is it a fixed register? Then it belongs to the clobbers.
:::

::: mistake Writing an output too early
`atoi(text)` returns a number. The assembly should add `a` to it.

```c file=too-early.c broken flags="-O1"
#include <stdio.h>
#include <stdlib.h>

/* BROKEN - do not copy */
__attribute__((noinline))
static int add_text(int a, const char *text)
{
    int b = atoi(text);
    int result;

    __asm__ ("movl %1, %0\n\t"
             "addl %2, %0"
             : "=r" (result)
             : "r" (a), "r" (b)
             : "cc");
    return result;
}

int main(void)
{
    printf("%d\n", add_text(30, "4"));
    return 0;
}
```

```output for=too-early.c
60
```

**What you see:** 60 in place of 34. With `-O0` or `-O2`, the same GCC prints 34.

**Why:** GCC may give an output the same register as an input. It assumes that a statement first reads all inputs, and only then writes the outputs. A single instruction does work like that, but two instructions do not. Here, `b` was in `eax`, because `atoi` returns its result there. `b` is not needed after the statement, so GCC gave `eax` to `result` as well. The first line writes `a` into it, and `b` is lost. The second line then calculates 30 + 30.

**The fixed version:** `"=&r" (result)`. The `&` means: "This output is written while I still need inputs. Give it a register of its own."

**How to avoid it:** with more than one instruction, ask for each `=` output: is it written before the last input has been read? If yes, or if you are not sure, write `=&`.

This is also how you get a register for an intermediate value. Declare a variable, and make it an output with `=&`. Here is the calculation from "Registers" again, without a fixed `ecx`:

```c file=helper.c part
int triple(int a)
{
    int helper;

    __asm__ ("movl %[a], %[helper]\n\t"
             "addl %[helper], %[a]\n\t"
             "addl %[helper], %[a]"
             : [a] "+r" (a), [helper] "=&r" (helper)
             :
             : "cc");
    return a;
}
```
:::

None of the five broken programs in this chapter gives a warning, not even with all options. AddressSanitizer and UBSan do not check inline assembly either. There is no tool for this kind of mistake. You can only check the form with care, keep the template short, and test with `-O0`, `-O1` and `-O2`.

Some shorter ones:

- **`asm` with `-std=c17`.** The message is `implicit declaration of function 'asm'`. Write `__asm__`.
- **`%eax` where there are operands.** It has to be `%%eax`.
- **Two statements that belong together.** GCC may put instructions of its own in between, and these may write into registers and change the flags. Instructions that depend on each other belong in *one* template.
- **A normal name as a label.** If GCC inserts the function at two places, the label exists twice, and the assembler complains. Use numbers: `1:`, with `1b` (backwards) or `1f` (forwards).
- **`call` or `push` in the template.** They change the stack, and GCC knows nothing about it. Leave function calls to C.

::: fun-fact The compiler that counted lines
GCC cannot read the template. But sometimes it needs to know how *long* it is. When GCC decides whether to insert a small function directly into its callers, it looks at the size of the function. A small one is inserted. For a large one, a call is better. So how large is a piece of text that GCC cannot read? GCC counts the lines and semicolons, and takes each one for an instruction.

The Linux kernel uses a lot of inline assembly. In many places, the template contains not only instructions, but also long notes for the assembler: for example "put this address into the table at the end of the program file". Such a template may have many lines, although only one or two of them are instructions.

In 2018, Nadav Amit, a programmer at the company VMware, found out why many tiny functions of the kernel were called and not inserted. GCC had counted the lines of the notes and thought that these functions were large. Amit called it "an interesting yet stupid problem". Calls cost time, and GCC can optimise less across them.

His repair was in the kernel. He gave the long notes a name, once, in a file for the assembler. The templates then contained only this name, so one line. In the kernel that he built in this way, there were 379 fewer functions that stood alone and had to be called.

Other people of the kernel asked the developers of GCC for a better way. Since version 9, GCC has a new form: `asm inline`, or `__asm__ __inline__` with `-std=c17`. It means: "Never mind how many lines there are. Take this for as small as possible." The story shows how literally it is true that the compiler sees only text. You can repeat it yourself in the section "The length of the template".
:::

::: wondering
**Is my own assembly faster than that of the compiler?** Rarely. GCC knows the rules of the processor in detail, and it can also rearrange what stands *around* the calculation. At an `__asm__` it has to stop, because it cannot see into it. So assembly can even make a function slower. Use it for what C cannot say, not for speed.

**How do I find out what an instruction changes?** In the manual of the manufacturer, or in one of the websites that contain it. For each instruction, there is a list: which registers it reads and writes, and what happens to the flags. This list is exactly what you copy into the form.

**My statement changes a variable. Is this not an effect that needs `volatile`?** Not if the variable is in the list of outputs. Then GCC knows about the change. If nobody uses the variable afterwards, GCC may leave the statement out, and nobody notices. `volatile` is for statements that would be missed even then.

**What if I forget `"cc"`?** On x86, nothing happens, because GCC always assumes that the flags are changed. On Arm, it matters. So get used to writing it whenever an instruction calculates or compares.
:::

## The length of the template [Deeper]

This is the story of the kernel in small. The function `next` has one instruction. In the second version, there are also forty empty lines in the template. They produce nothing at all.

```c file=length.c part
#define TEN "\n\n\n\n\n\n\n\n\n\n"

#if defined(LONG)
#define NOTHING TEN TEN TEN TEN
#else
#define NOTHING ""
#endif

#if defined(WITH_INLINE)
#define ASM __asm__ __inline__
#else
#define ASM __asm__
#endif

static int next(int x)
{
    ASM ("addl $1, %0" NOTHING : "+r" (x) : : "cc");
    return x;
}

int one(int x)
{
    return next(x) * 3;
}

int two(int x)
{
    return next(x) * 5;
}
```

The option `-D` defines a macro, as you know, and here it chooses the version. `grep -c call` prints how many lines contain a `call`:

```console
$ gcc -std=c17 -O2 -S -o - length.c | grep -c call
0
$ gcc -std=c17 -O2 -DLONG -S -o - length.c | grep -c call
2
$ gcc -std=c17 -O2 -DLONG -DWITH_INLINE -S -o - length.c | grep -c call
0
```

- Without the empty lines, `next` is inserted at both places. There is no call.
- With the empty lines, GCC believes that `next` is large, and calls it twice.
- With `__inline__` behind `__asm__`, the lines are not counted any more. (`asm inline` is the same thing with the short words.)

## A whole function in assembly [Deeper]

If you need more than a few instructions, there is a cleaner way: a file of its own, only with assembly. Then there is no form, because the calling convention says where everything is.

```asm file=average.s
        .text
        .globl  average
average:                        # int average(int a, int b)
        leal    (%rdi,%rsi), %eax
        sarl    $1, %eax
        ret
        .section .note.GNU-stack,"",@progbits
```

```c file=use-average.c part
#include <stdio.h>

int average(int a, int b);

int main(void)
{
    printf("%d\n", average(10, 20));
    return 0;
}
```

```console
$ gcc -std=c17 -Wall -Wextra -Wpedantic use-average.c average.s -o use-average
$ ./use-average
15
```

- `.text` means "what follows is code". A `#` begins a comment in assembly for x86.
- `.globl average` makes the name visible to the linker, like a function without `static`. On the C side, a normal prototype is enough.
- The arguments arrive in `edi` and `esi`, and the result goes into `eax`. `leal (%rdi,%rsi), %eax` is the AT&T form of `lea eax, [rdi+rsi]`, and adds the two. `sarl $1` shifts to the right by one place. This divides by 2, but it always rounds down: -3 becomes -2, and `-3 / 2` in C is -1.
- The last line tells the linker that this file does not need a stack on which code can be run. Without it, the linker gives a warning.

The start code of a chip, which runs before `main`, often looks like this. The disadvantage: such a function can never be inserted into its callers. For a single instruction, inline assembly is better.

## More about the form [Expert]

- **The flags as an output.** On x86, `"=@cco" (flag)` as an output gives a 1 if the last calculation has overflowed, and `"=@ccz"` if its result was 0. No further instruction is needed for that. GCC defines `__GCC_ASM_FLAG_OUTPUTS__` if it can do that.
- **`asm goto`** may jump to a label of the C function. The labels are listed in a fifth part. The Linux kernel uses it for switches that cost nearly nothing.
- **Without any colon**, the statement is called *basic asm*. Then `%` has no special meaning, and you write `%eax`. There is no form, so it cannot use C variables. Outside of functions, only this kind was allowed until GCC 14. Since GCC 15, the other one is possible there too, with limitations.
- **Both notations in one template.** `"add{l %1, %0| %0, %1}"` contains two versions between the braces: before the `|` for AT&T, and behind it for Intel. GCC copies only the one that fits. This is needed if a file is also to be compiled with `-masm=intel`.
- **`volatile` does not fix the order towards normal code.** GCC does not exchange two volatile statements with each other. But it may move normal calculations past them. If the order matters, connect them by an operand or by `"memory"`.
- **`"memory"` is only for the compiler.** The processor may still delay writes. For this, you need one of its own instructions, such as `dmb` on Arm, or the fences from [Memory ordering](13-14-memory-ordering.md).
- **The red zone.** On Linux x86-64, a function may use 128 bytes below the stack pointer without asking. A `push` in your template would write into them. This is one reason for the warning about `push` above. Since GCC 15, one can write `"redzone"` in the list of clobbers, to say that the template does this.
- **Compilers.** Clang understands this form. The compiler of Microsoft has no inline assembly at all for x86-64, only intrinsics. The C standard names `asm` only in its list of common extensions (Annex J.5).

## Exercises [Core]

Save your answers in `my-work/13-16/`, and check them from there with
`python3 ../../tools/try.py 13-16 1`.

::: exercise 1 Predict, then change the template
What does this program print?

```c file=ex1-start.c
#include <stdio.h>

int main(void)
{
    int value = 5;
    int other = 3;

    __asm__ ("addl %1, %0\n\t"
             "imull %1, %0"
             : "+r" (value)
             : "r" (other)
             : "cc");
    printf("%d\n", value);
    return 0;
}
```

```output for=ex1-start.c predict
24
```

Now change only the template, so that the program calculates `value * other - other`. Save it as `ex1.c`. It should print 12.

::: hint
`%0` is `value`, and it is the target of both instructions. They are carried out one after the other.
:::

::: hint
Subtracting is `subl`. It has the same form as `addl`.
:::

::: solution
```c file=ex1.c flags="-Wshadow -Wconversion"
#include <stdio.h>

int main(void)
{
    int value = 5;
    int other = 3;

    __asm__ ("imull %1, %0\n\t"
             "subl %1, %0"
             : "+r" (value)
             : "r" (other)
             : "cc");
    printf("%d\n", value);
    return 0;
}
```

```output for=ex1.c
12
```

The first program calculates (5 + 3) * 3. In the second one, the multiplication has to come first: 5 * 3 = 15, and 15 - 3 = 12.
:::
:::

::: exercise 2 Fill in the form
The instruction `bswapl` turns the order of the 4 bytes in a register around. It has one operand, which it reads and writes. It does not change the flags. This is needed when numbers come from a network or from a chip with the other byte order.

Complete the function with one `__asm__` statement. The template is `"bswapl %0"`. Save the program as `ex2.c`.

```c file=ex2-starter.c starter
#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>

static uint32_t turn_around(uint32_t value)
{
    /* your code here */
    return value;
}

int main(void)
{
    printf("%08" PRIx32 "\n", turn_around(0x12345678));
    printf("%08" PRIx32 "\n", turn_around(0x000000ff));
    return 0;
}
```

It should print `78563412` and `ff000000`.

::: hint
Which sign stands for "is read and written"?
:::

::: hint
It needs only one of the three lists. The statement does nothing but calculate its output, so it needs no `volatile`.
:::

::: solution
```c file=ex2.c flags="-Wshadow -Wconversion"
#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>

static uint32_t turn_around(uint32_t value)
{
    __asm__ ("bswapl %0" : "+r" (value));
    return value;
}

int main(void)
{
    printf("%08" PRIx32 "\n", turn_around(0x12345678));
    printf("%08" PRIx32 "\n", turn_around(0x000000ff));
    return 0;
}
```

```output for=ex2.c
78563412
ff000000
```

In a real program, take `__builtin_bswap32`. It becomes the same instruction, and works on every processor.
:::
:::

::: exercise 3 Repair the form
This program reads whole numbers, at most 100, and prints how many there were and their sum. The sum is calculated in assembly: `addl (%1), %0` adds the number at the address `%1`, and `addq $4, %1` moves the address on by one `int`.

It should print `4 numbers, sum 24`. With `-O0`, it does. But with `-O1`, this happens:

```console match="stack smashing"
$ gcc -std=c17 -Wall -Wextra -Wpedantic -O1 ex3-starter.c -o ex3-starter
$ echo "3 5 7 9" > numbers.txt
$ ./ex3-starter < numbers.txt
0 numbers, sum 24
*** stack smashing detected ***: terminated
bash: line 5:   802 Aborted                    ./ex3-starter < numbers.txt
```

The count is wrong, and then the program crashes. "Stack smashing detected" is the message of the stack protector, which believes that somebody has written over the end of an array. But the instructions are right. Only the form is wrong. There are two mistakes in it. The first one causes both the wrong count and the crash, and the second one happens to do no harm here. Repair both without changing the template, and save the program as `ex3.c`.

```c file=ex3-starter.c starter flags="-O1"
#include <stdio.h>

enum { MAX = 100 };

/* count must be at least 1 */
static int sum(const int *values, int count)
{
    int total = 0;

    __asm__ ("1:\n\t"
             "addl (%1), %0\n\t"
             "addq $4, %1\n\t"
             "subl $1, %2\n\t"
             "jnz 1b"
             : "+r" (total)
             : "r" (values), "r" (count)
             : "cc");
    return total;
}

int main(void)
{
    int values[MAX] = {0};
    int count = 0;

    while (count < MAX && scanf("%d", &values[count]) == 1) {
        count++;
    }
    if (count == 0) {
        return 1;
    }

    int total = sum(values, count);

    printf("%d numbers, sum %d\n", count, total);
    return 0;
}
```

::: hint
Go through the four instructions, and write down the target of each one. In which list is this operand?
:::

::: hint
If operands move from the inputs to the outputs, their numbers stay the same as long as the order stays the same.
:::

::: hint
For the second mistake: the *address* is in the form. Is it also mentioned that the numbers at this address are read?
:::

::: solution
```c file=ex3.c flags="-Wshadow -Wconversion -O1" input="3 5 7 9\n"
#include <stdio.h>

enum { MAX = 100 };

/* count must be at least 1 */
static int sum(const int *values, int count)
{
    int total = 0;

    __asm__ ("1:\n\t"
             "addl (%1), %0\n\t"
             "addq $4, %1\n\t"
             "subl $1, %2\n\t"
             "jnz 1b"
             : "+r" (total), "+r" (values), "+r" (count)
             :
             : "cc", "memory");
    return total;
}

int main(void)
{
    int values[MAX] = {0};
    int count = 0;

    while (count < MAX && scanf("%d", &values[count]) == 1) {
        count++;
    }
    if (count == 0) {
        return 1;
    }

    int total = sum(values, count);

    printf("%d numbers, sum %d\n", count, total);
    return 0;
}
```

```output for=ex3.c
3 5 7 9
4 numbers, sum 24
```

`values` and `count` are changed by the template, so they need a `+`.

The count was printed as 0 because `subl` had counted down the register in which `main` keeps `count`.

And why did it crash? The array lies at the very beginning of the stack frame, so its address was already in a register: in `rsp`, the stack pointer. The form said that `values` is only read. So GCC chose `rsp` for `%1`. The template then moved the stack pointer on by 16 bytes. After that, `main` looked for all its local variables, and also for the check value of the stack protector, at the wrong places. On another version of GCC, it may look different.

And the statement reads memory that is not in its lists, so it needs `"memory"`. Without it, GCC could leave out or delay a write to the array just before the call, because it sees nobody who reads it.
:::
:::

::: exercise 4 From an empty file
If you multiply two numbers with 64 bits, the result can have up to 128 bits. C17 has no type for that, and keeps only the lower 64. But the processor calculates all of them.

The instruction `mulq %2` multiplies `rax` by its operand. Afterwards, the *upper* 64 bits of the result are in `rdx`, and the *lower* 64 in `rax`. It changes the flags.

Write `ex4.c`. It reads two numbers of the type `uint64_t` and prints both halves of their product. For the input `18446744073709551615 10`, it prints

```
upper 9
lower 18446744073709551606
```

If the input is not two numbers, end with 1.

::: hint
For reading, use `SCNu64` from `<inttypes.h>`, and for printing `PRIu64`.
:::

::: hint
There are two outputs and one input. `rax` contains the first number before, and the lower half after. Which sign does it get? The constraints for `rax` and `rdx` are `a` and `d`.
:::

::: hint
Count the operands: which one has the number 2?
:::

::: solution
```c file=ex4.c flags="-Wshadow -Wconversion" input="18446744073709551615 10\n"
#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>

int main(void)
{
    uint64_t lower = 0;
    uint64_t upper = 0;
    uint64_t factor = 0;

    if (scanf("%" SCNu64 " %" SCNu64, &lower, &factor) != 2) {
        return 1;
    }
    __asm__ ("mulq %2"
             : "+a" (lower), "=d" (upper)
             : "r" (factor)
             : "cc");
    printf("upper %" PRIu64 "\n", upper);
    printf("lower %" PRIu64 "\n", lower);
    return 0;
}
```

```output for=ex4.c
18446744073709551615 10
upper 9
lower 18446744073709551606
```

```output for=ex4.c input="6 7\n"
6 7
upper 0
lower 42
```

The first number is 1 less than 2 to the power of 64. Ten times that is 10 less than ten times 2 to the power of 64. So the upper half is 9, and the lower one is 10 less than 2 to the power of 64.

No `&` is needed: there is only one instruction, and it reads everything before it writes.
:::
:::

::: challenge 5 Ask the processor for the overflow
In [Undefined behaviour in depth](13-02-undefined-behaviour-in-depth.md), you checked *before* an addition whether it would overflow. The processor knows it *after* the addition: it remembers an overflow in its flags. The instruction `seto` writes a 1 into a register of one byte if the last calculation has overflowed, and otherwise a 0.

Write `ex5.c` with this function:

```c
/* true, and the sum in *sum. false if it does not fit into an int. */
static bool add_checked(int a, int b, int *sum);
```

On x86-64, it uses `addl` and `seto` in one template. On all other processors, it uses `__builtin_add_overflow`. The program reads pairs of numbers until the end of the input. For each pair, it prints the sum, or `overflow`.

For the input

```
2147483647 1
2000000000 147483647
-2147483648 -1
```

it prints `overflow`, `2147483647` and `overflow`, one per line.

::: hint
An overflow in the instruction `addl` is not undefined behaviour. The rules of C apply to the `+` of C. `addl` always wraps around.
:::

::: hint
For the result of `seto`, take a variable of the type `unsigned char`. GCC then writes the name of a register with one byte into the place of the placeholder.
:::

::: hint
There are two outputs: the sum (read and written) and the byte (only written). Does the byte need an `&`? Look at which instruction writes it, and whether `b` is still needed then.
:::

::: solution
```c file=ex5.c flags="-Wshadow -Wconversion" input="2147483647 1\n2000000000 147483647\n-2147483648 -1\n"
#include <stdbool.h>
#include <stdio.h>

/* true, and the sum in *sum. false if it does not fit into an int. */
static bool add_checked(int a, int b, int *sum)
{
#if defined(__x86_64__)
    unsigned char overflow = 0;

    __asm__ ("addl %[b], %[a]\n\t"
             "seto %[overflow]"
             : [a] "+r" (a), [overflow] "=r" (overflow)
             : [b] "r" (b)
             : "cc");
    if (overflow != 0) {
        return false;
    }
    *sum = a;
    return true;
#else
    return !__builtin_add_overflow(a, b, sum);
#endif
}

int main(void)
{
    int a = 0;
    int b = 0;

    while (scanf("%d %d", &a, &b) == 2) {
        int sum = 0;

        if (add_checked(a, b, &sum)) {
            printf("%d\n", sum);
        } else {
            printf("overflow\n");
        }
    }
    return 0;
}
```

```output for=ex5.c
2147483647 1
overflow
2000000000 147483647
2147483647
-2147483648 -1
overflow
```

Both instructions have to be in the same template. Between two statements, GCC could insert something that changes the flags.

`overflow` is written by the last instruction. At this moment, `b` has already been read, so `=` is enough without `&`. And `a` has a `+`: GCC knows that it is an input as well, and keeps `b` out of its register.

(On the keyboard, end the input with Ctrl+D after the last pair. Each answer then appears directly below its pair.)
:::
:::

## Quiz [Core]

```quiz
Q: What does GCC do with the instructions in the template?
- [ ] It checks them, and finds out which registers they change :: It cannot read them. That is why you fill in the form.
- [x] It replaces the placeholders, and hands the text on to the assembler :: Yes. Only the assembler finds typing mistakes.
- [ ] It optimises them together with the rest :: It takes the text as it is.
why: Everything that GCC should know has to be in the lists.

Q: An instruction reads a variable and then writes its new value into the same register. Which constraint?
- [x] `"+r" (x)` as an output :: Yes. `+` means read and written.
- [ ] `"=r" (x)` as an output :: This says that the old value is not needed. The register could contain anything.
- [ ] `"r" (x)` as an input :: This promises that the register is not changed.
why: Only `+` covers both directions.

Q: A template uses `%%edx` as a place for an intermediate value. What must not be missing?
- [ ] `volatile` :: It keeps the statement alive, but says nothing about registers.
- [ ] `"memory"` :: A register is not memory.
- [x] `"edx"` in the last list :: Yes. Otherwise, GCC may keep a variable of its own there.
why: Everything that is changed and is not an operand belongs to the clobbers.

Q: Why does reading a clock with inline assembly need `volatile`?
- [ ] Because the clock is in memory :: Then it would be about `"memory"`.
- [x] Because otherwise, GCC may use one result for two readings :: Yes. Without inputs, it expects the same output each time.
- [ ] Because it is faster in this way :: It is rather slower, because each reading takes place.
why: `volatile` means: the statement has to take place every time.

Q: You need to count the bits that are 1 in a number. What do you take?
- [ ] inline assembly with `popcnt` :: It works, but only on x86, and only with a correct form.
- [x] `__builtin_popcount` :: Yes. The compiler knows what it does, and chooses the instruction itself.
- [ ] a file of its own in assembly :: That is a lot of work for something that exists already.
why: Assembly is for what neither C nor the compiler offers.
```

## Summary [Core]

::: summary
- GCC does not read the template. It only copies the text and relies on your lists.
- The order is always: template, outputs, inputs, clobbers.
- Everything that the template changes has to be named: as an output, or as a clobber.
- `volatile`: the statement must take place each time. `"memory"`: it touches memory that is not in the lists.
- With several instructions, an output that is written early needs `=&`.
- First C, then a ready-made function, and only then inline assembly, in one small function.

| To do this | Write this |
|---|---|
| the form | `__asm__ ("..." : outputs : inputs : clobbers);` |
| read and written | `"+r" (x)` |
| only written | `"=r" (x)`, or `"=&r" (x)` if it is written early |
| only read | `"r" (x)` |
| operand with a name | `[n] "r" (x)`, and in the template `%[n]` |
| exactly in `eax` | `"a"` |
| a fixed register in the template | `%%ecx`, and `"ecx"` in the last list |
| several instructions | `"...\n\t"` `"..."` |
| barrier for the compiler | `__asm__ volatile ("" : : : "memory");` |
| target on the PC, on Arm | last, first |
:::

You have now put another language into a C program, one instruction at a time. The next chapter is about a language that is much closer to C, and is used together with it in many projects: C++.
