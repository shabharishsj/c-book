# Reading assembly

This function divides by 10:

```c file=tenth.c part
unsigned int tenth(unsigned int x)
{
    return x / 10;
}
```

And this is what GCC makes out of it for a PC with Linux (also in WSL):

```console
$ gcc -std=c17 -O1 -S -masm=intel -fcf-protection=none -fno-asynchronous-unwind-tables -o - tenth.c | sed -n '/^tenth:/,/ret/p'
tenth:
	mov	eax, edi
	mov	edx, 3435973837
	imul	rax, rdx
	shr	rax, 35
	ret
```

There is no division in it. There is a multiplication by 3,435,973,837, and a shift by 35 places. Has the compiler made a mistake?

You have looked at such lines several times in this part, and mostly passed over the details. Now you learn to read them. You will not write programs in assembly. But whoever can read it can answer questions for which there is no other answer: is my check still there? Why is this loop so slow? What was the crashed program doing just now?

::: goals
- Know the few instructions that occur again and again
- Find the arguments, the result and the local variables of a function
- Recognise conditions and loops
- Read the same function for the PC and for a Cortex-M
:::

## What is on the page [Core]

A processor can do only very simple things: load a value from memory, calculate with two values, compare, jump, store. For calculating, it has a small number of places inside itself, the **registers**. An assembly program is a list of such steps, one per line:

```layers alt="An instruction consists of a name, a target, and one or two sources. add eax, esi means: eax becomes eax plus esi."
name | target | source
`add` | `eax` | `esi`
"add" | here goes the result | this is added
```

- The first word is the **instruction**. What stands behind it are its **operands**.
- The first operand is the **target** in the notation that we use (`-masm=intel`). With `add eax, esi`, the target is a source as well: `eax = eax + esi`. (GDB and many books show another notation for the PC, called AT&T. There, the target stands at the *end*, and registers have a `%` in front.)
- **Square brackets** mean memory: `[rdi]` is "the content at the address in `rdi`", like `*p` in C.
- A line that ends with a colon is a **label**: a name for a place to which one can jump.
- Lines that begin with a dot, such as `.globl`, are notes for the assembler. You can pass over them.

These instructions are enough for most functions. On the left for your PC (x86-64), on the right for a Cortex-M:

| Meaning | x86-64 | Arm Cortex-M |
|---|---|---|
| copy | `mov eax, edi` | `mov r0, r1` |
| load from memory | `mov eax, DWORD PTR [rdi]` | `ldr r0, [r1]` |
| store into memory | `mov DWORD PTR [rdi], eax` | `str r0, [r1]` |
| add, subtract | `add eax, esi`, `sub eax, esi` | `add r0, r0, r1`, `sub r0, r0, r1` |
| calculate an address | `lea rax, [rdi+rsi*4]` | `add r0, r0, r1, lsl #2` |
| compare | `cmp eax, esi` | `cmp r0, r1` |
| jump if equal, not equal | `je`, `jne` | `beq`, `bne` |
| jump if less, less or equal, greater | `jl`, `jle`, `jg` | `blt`, `ble`, `bgt` |
| always jump | `jmp` | `b` |
| put onto the stack, and fetch back | `push rbx`, `pop rbx` | `push {r4}`, `pop {r4}` |
| call a function | `call` | `bl` |
| return | `ret` | `bx lr` |

A comparison and a jump belong together. `cmp eax, esi` compares, and the processor remembers the result. `jl` directly after it means: jump if the *first* one, `eax`, was less than the second one.

On Arm, a number has a `#` in front: `#4`. An `s` at the end of an instruction, as in `movs`, `adds` and `subs`, only means that the result is also remembered for a following jump. For reading, you can ignore it.

`DWORD PTR` says how many bytes are meant: 4. (`BYTE` is 1, `WORD` is 2, and `QWORD` is 8.) An Arm processor calculates only in registers, so everything has to be loaded first. x86 can also do `add eax, DWORD PTR [rdi]` in one go.

::: mental-model A cook with eight bowls
A cook stands at a small table. On it, there are only a few bowls (the registers). The storeroom (the memory) is large, but it is far away. So everything goes like this: fetch flour from the storeroom, put it into bowl 1. Fetch eggs, bowl 2. Stir bowl 2 into bowl 1. Bring bowl 1 back.

If you want to understand such a recipe, take a pencil, and write next to each bowl what is in it just now. After ten lines, you know what is being cooked.

**Where this breaks down:** a cook knows that they are baking a cake. The instructions do not contain any names or purposes. You have to find out the meaning yourself.
:::

## Where are my arguments? [Core]

`add` gets two numbers, and returns one. But where do they lie? The compiler and all others who call the function must agree on it. This agreement is called the **calling convention**. It is part of the **ABI** (*application binary interface*), the contract between separately translated parts of a program.

| | Linux on x86-64 | Arm Cortex-M |
|---|---|---|
| argument 1, 2, 3, 4 | `rdi`, `rsi`, `rdx`, `rcx` | `r0`, `r1`, `r2`, `r3` |
| 5, 6 | `r8`, `r9` | on the stack |
| further ones | on the stack | on the stack |
| result | `rax` | `r0` |
| stack pointer | `rsp` | `sp` |
| must be unchanged after the call | `rbx`, `rbp`, `r12` to `r15` | `r4` to `r11` |

(Windows uses other registers on the same processors. Numbers with a point come in registers of their own, `xmm0`, `xmm1` ...)

On the PC, each register has several names, for its parts: `rax` means all 64 bits, `eax` the lower 32, `ax` 16, and `al` 8. So an `int` is in `edi`, and a pointer is in `rdi`. (If something is written into `eax`, the upper half of `rax` becomes 0.)

Now everything can be read. A small function for both:

```c file=simple.c part
struct point {
    int x;
    int y;
};

int add(int a, int b)
{
    return a + b;
}

int get_y(const struct point *p)
{
    return p->y;
}
```

```console
$ gcc -std=c17 -O1 -S -masm=intel -fcf-protection=none -fno-asynchronous-unwind-tables -o - simple.c | grep -v '^\s*\.'
add:
	lea	eax, [rdi+rsi]
	ret
get_y:
	mov	eax, DWORD PTR 4[rdi]
	ret
```

- `lea eax, [rdi+rsi]`: `lea` calculates an address, and does *not* access memory. The compiler misuses it here for an addition with a separate target.
- `mov eax, DWORD PTR 4[rdi]`: load 4 bytes from the address `rdi + 4`. `p` is in `rdi`, and `y` lies 4 bytes behind the beginning. So one *sees* the layout of the structure.

And for the chip:

```console needs="arm-none-eabi-gcc"
$ arm-none-eabi-gcc -std=c17 -O1 -mcpu=cortex-m3 -mthumb -S -o - simple.c | grep -v '^\s*[.@]'
add:
	add	r0, r0, r1
	bx	lr
get_y:
	ldr	r0, [r0, #4]
	bx	lr
```

The same idea, with other names. `bx lr` jumps to the address in `lr`, the *link register*, where the caller has left the address for returning.

```quiz
Q: At the beginning of a function on Linux x86-64 stands `mov eax, DWORD PTR [rsi]`. What does it do?
- [ ] It loads the first argument :: This is in `rdi`.
- [x] It loads the `int` to which the *second* argument points :: Yes. `rsi` contains the pointer, and the brackets mean its content.
- [ ] It stores something at the address `rsi` :: The target is on the left: `eax`.
why: Register for the argument, brackets for the memory.
```

## Conditions and loops [Core]

There is no `if` and no `for`. There is only: compare, and jump perhaps.

```c file=sum.c part
int sum(const int *values, int count)
{
    int total = 0;

    for (int i = 0; i < count; i++) {
        total += values[i];
    }
    return total;
}
```

```console needs="arm-none-eabi-gcc"
$ arm-none-eabi-gcc -std=c17 -O1 -mcpu=cortex-m3 -mthumb -S -o - sum.c | sed -n '/^sum:/,/size/p' | grep -v '^\s\+[.@]'
sum:
	cmp	r1, #0
	ble	.L4
	subs	r3, r0, #4
	add	r1, r3, r1, lsl #2
	movs	r0, #0
.L3:
	ldr	r2, [r3, #4]!
	add	r0, r0, r2
	cmp	r3, r1
	bne	.L3
	bx	lr
.L4:
	movs	r0, #0
	bx	lr
```

Read it in this order:

1. **Find the jumps backwards.** `bne .L3` jumps up, to a label that you have already read. This is always a loop. Everything between the label and the jump is its body.
2. **What does the body do?** `ldr r2, [r3, #4]!` moves `r3` on by 4 bytes, and loads from there. `add r0, r0, r2` adds the value. So `r0` is `total`, and `r3` walks through the array.
3. **When does it end?** `cmp r3, r1`: when `r3` has reached the address of the last element. So the compiler does not count `i` at all. It compares addresses.
4. **What comes before the loop?** `cmp r1, #0` and `ble`: if `count` is 0 or less, jump past the loop. Then the two addresses are prepared. `subs r3, r0, #4`: `r3` begins 4 bytes *before* the array, because the loop first moves on, and then loads. `add r1, r3, r1, lsl #2`: `r1` was `count`, and now becomes `r3 + count * 4`, the address of the last element. So a register can change its meaning in the middle of a function.

(The labels have numbers that mean nothing. `lsl #2` is a shift by 2, so times 4: the size of an `int`.)

```flow alt="Mark the arguments and write what is in the registers. Look for jumps backwards: these are loops. Look for calls: these are fixed points. Look at what is in the result register at the end. Then read the rest."
Write next to it what the arguments are -> Look for jumps *backwards*: these are the loops -> Look for `call` or `bl`: the names of functions are fixed points -> Look at what is in the result register at the end -> Only then read the lines in between
```

### Calls

Whoever calls a function loses the registers for arguments: the other one may use them. What is needed after the call has to be put into a register that must remain unchanged. And whoever uses such a register has to save its old content before, on the stack:

```c file=calls.c part
int helper(int x);

int twice(int x)
{
    return helper(x) + x;
}
```

```console
$ gcc -std=c17 -O1 -S -masm=intel -fcf-protection=none -fno-asynchronous-unwind-tables -o - calls.c | sed -n '/^twice:/,/ret/p'
twice:
	push	rbx
	mov	ebx, edi
	call	helper@PLT
	add	eax, ebx
	pop	rbx
	ret
```

`push rbx` saves the old content, and `mov ebx, edi` keeps `x`. For `helper(x)`, nothing has to be prepared: `x` is still in `edi`, just where `helper` expects its first argument. After the call, `eax` contains the result of `helper`. `pop rbx` brings the old content back. In a debugger, you see this at the beginning and end of nearly every function. You can pass over it, because it only tidies up.

::: fun-fact A tool that began as a small script
In May 2012, Matt Godbolt was working at a trading company, where each millionth of a second counts. He and his colleagues argued again and again about which form of a piece of code was faster. To answer that, he built a small script that translated a piece of code and showed the machine code directly beside it.

It became a website, at first with the name *GCC Explorer*. After two years, it knew so many other compilers that it was renamed to *Compiler Explorer*. You find it at godbolt.org. You type C on the left, and see on the right, in the same colours, which line has become which instructions, for hundreds of compilers and processors.

It is the best way to practise what this chapter is about. And because many people simply call the site by the address, his family name has become a verb: "Have you godbolted it?"
:::

## Why is there a multiplication? [Core]

Back to the beginning. A division takes a processor many times as long as a multiplication. So the compiler looks for a multiplication with the same result:

`x / 10` is the same as `x * 0.1`. And 0.1 is almost exactly 3435973837 divided by 2 to the power of 35. So: multiply (`imul`, with the 64 bits of `rax`, so that there is room), and shift to the right by 35 places (`shr`). For *all* values of an `unsigned int`, the rounded result is exactly right. This has been proved.

So the code is strange, but correct. This is a frequent experience when reading assembly: **if something looks wrong, first assume that the compiler knows a trick.** These come up all the time:

| You see | It means |
|---|---|
| `xor eax, eax` | `eax = 0` |
| `test eax, eax`, and then `je` | "if `eax` is 0" |
| `lea eax, [rdi+rdi*4]` | times 5 |
| a multiplication by a huge number, and a shift | division by a constant |
| `and eax, 7` | remainder of the division by 8 |
| `cmovge`, on Arm `it` and `movlt` | a condition *without* a jump |
| `endbr64` | a protection, nothing to do with your code |
| `call something@PLT` | a call of a function that is perhaps in a shared library |
| `nop` | do nothing, only filling |

::: tip Read -O1, or -Og
With `-O0`, each variable is stored in memory and loaded again for every step. There are many lines, and little sense. With `-O2` and `-O3`, loops are unrolled and mixed. `-O1` or `-Og` are the easiest to read. But if you want to know what the *finished* program does, you have to look at the level at which it is delivered.
:::

::: in-firmware Three places where you will need it
- **After a crash.** A Cortex-M stops in a fault handler, and you know only the address of the last instruction. With `arm-none-eabi-objdump -d program.elf`, you find this place, and see: a `ldr` from the address in `r3`, and `r3` was 0.
- **For checking a `volatile`.** Is each access really there? Count the `ldr` and `str`.
- **For time.** On a small chip, one can even count cycles. An interrupt function with 200 instructions, called 100,000 times per second, needs 20 million instructions per second. Perhaps the chip has only 48 million.
:::

## Mistakes everyone makes [Core]

::: mistake Looking at a function that is not there
```c part
static int area(int width, int height)
{
    return width * height;
}
```

**What you see:** you look for `area:` in the output, and find nothing.

**Why:** the function is `static`, and was inserted into its callers. A real one is not needed.

**How to avoid it:** for looking at it, remove the `static`, or write `__attribute__((noinline))` in front of it. Then remove this again.
:::

::: mistake Counting instructions, and thinking that this is the time
"The first version has 9 instructions, and the second one has 14. So the first one is faster."

**What you see:** the measurement says the opposite.

**Why:** a division may take as long as twenty additions. An access to memory that is not in the cache takes as long as two hundred. A modern processor also carries out several instructions at the same time. In a loop, it is not the length that counts, but how often it runs.

**How to avoid it:** read assembly in order to *understand*, and measure in order to *decide*.
:::

Some shorter ones:

- **Two notations mixed up.** `mov eax, 5` (Intel) and `movl $5, %eax` (AT&T) are the same. In GDB, `set disassembly-flavor intel` helps.
- **Expecting each variable to have a place.** Many have none. The compiler has calculated with them, and thrown them away.
- **Reading line by line, from the top to the bottom.** First look for loops and calls, and only then for details.

::: wondering
**Do I have to learn all instructions?** No. x86 has more than a thousand. With the two tables of this chapter, you can read most functions. For the rest, there is the documentation of the manufacturer, or a search for the name of the instruction.

**How do I see the C lines beside it?** With `objdump -d -S program` for a program that was built with `-g`, in GDB with `disassemble /s`, or on godbolt.org.

**Is assembly the same as machine code?** Nearly. Machine code consists of numbers, and assembly is their readable form. The *assembler* translates one into the other, line by line. `objdump -d` does the opposite.
:::

## The stack frame with -O0 [Deeper]

Without optimisation, one sees how the textbook describes a function: each one makes itself a *frame* on the stack, and puts all its variables into it.

```console
$ gcc -std=c17 -O0 -S -masm=intel -fcf-protection=none -fno-asynchronous-unwind-tables -o - simple.c | sed -n '/^add:/,/ret/p' | grep -v '^\s*\.'
add:
	push	rbp
	mov	rbp, rsp
	mov	DWORD PTR -4[rbp], edi
	mov	DWORD PTR -8[rbp], esi
	mov	edx, DWORD PTR -4[rbp]
	mov	eax, DWORD PTR -8[rbp]
	add	eax, edx
	pop	rbp
	ret
```

- `push rbp` and `mov rbp, rsp`: save the frame pointer of the caller, and set one's own. All variables are now found relative to `rbp`. This is why a debugger can go from frame to frame.
- `DWORD PTR -4[rbp]`: the variable `a`, 4 bytes below the frame pointer. `-8[rbp]` is `b`.
- Then both are loaded *back*, into `edx` and `eax`, and added.
- `pop rbp` and `ret`: back again.

Nine instructions in place of two. But each variable has a place in memory, so the debugger can show and change it at every moment. That is the purpose of `-O0`.

## More about the ABI [Expert]

- For Linux, the contract is called "System V AMD64 ABI", and for Arm "AAPCS". They also fix the sizes and alignments of all types, the layout of structures, and how large structures are handed over and returned (mostly through a hidden pointer).
- On x86-64, `rsp` must be divisible by 16 at the moment of a `call`. If hand-written assembly does not respect that, the program crashes in a completely different place, for example in `printf`.
- Below `rsp`, there are 128 bytes on Linux which a function may use without asking, the *red zone*, as long as it does not call any other one. (It has nothing to do with that of AddressSanitizer.) In an operating system, it has to be switched off with `-mno-red-zone`, because interrupts would write over it.
- For functions with `...`, `al` contains the number of `xmm` registers used. This is why a call of `printf` without a prototype can go wrong.
- `lea` can calculate `a + b * k + c` with k = 1, 2, 4 or 8. This is why compilers like it so much.

## Exercises [Core]

Save your answers in `my-work/13-15/`, and check them from there with
`python3 ../../tools/try.py 13-15 1`.

::: exercise 1 Predict, then translate back
What does this C program print? It is written like assembly: one variable for each register, and one step per line.

```c file=ex1-start.c
#include <stdio.h>

int main(void)
{
    int edi = 6;
    int esi = 4;
    int eax = 0;

loop:
    eax += edi;
    esi -= 1;
    if (esi != 0) {
        goto loop;
    }
    printf("%d\n", eax);
    return 0;
}
```

```output for=ex1-start.c predict
24
```

That was the first part. The second one goes in the other direction. Here is a function `mystery` in assembly. Translate it back into proper C, with good names. Save it as `ex1.c`, with a `main` that prints its results for (3, 9) and (9, 3), one per line.

```
mystery:
        mov     eax, edi
        cmp     edi, esi
        jl      .L2
        mov     eax, esi
.L2:
        ret
```

::: hint
`edi` is the first argument, `esi` the second one, and `eax` the result. When is the fourth line skipped?
:::

::: solution
```c file=ex1.c flags="-Wshadow -Wconversion"
#include <stdio.h>

static int smaller(int a, int b)
{
    if (a < b) {
        return a;
    }
    return b;
}

int main(void)
{
    printf("%d\n", smaller(3, 9));
    printf("%d\n", smaller(9, 3));
    return 0;
}
```

```output for=ex1.c
3
3
```

The first program multiplies by repeated adding: 6 times 4. In the second one, `eax` first becomes `a`. If `a < b`, it stays so. Otherwise, it becomes `b`. So it is the smaller one of the two.
:::
:::

::: exercise 2 Complete the translation
This function was translated for a Cortex-M3:

```
count_it:
        mov     r3, r0
        movs    r0, #0
.L2:
        ldrb    r2, [r3], #1
        cbz     r2, .L4
        cmp     r2, r1
        bne     .L2
        adds    r0, r0, #1
        b       .L2
.L4:
        bx      lr
```

`ldrb` loads *one byte*. `[r3], #1` means: first load from `r3`, and then move `r3` on by 1. `cbz r2, .L4` jumps if `r2` is 0. Complete the C function so that it has the same effect. Save the program as `ex2.c`.

```c file=ex2-starter.c starter quiet
#include <stdio.h>

static int count_it(const char *text, char wanted)
{
    /* your code here */
    return 0;
}

int main(void)
{
    printf("%d\n", count_it("reading assembly", 'e'));
    printf("%d\n", count_it("reading assembly", 'x'));
    printf("%d\n", count_it("", 'a'));
    return 0;
}
```

It should print 2, 0 and 0.

::: hint
`r0` is the first argument at the beginning, and the result at the end. In between, it changes its role.
:::

::: hint
What is a byte 0 at the end of a row of bytes?
:::

::: solution
```c file=ex2.c flags="-Wshadow -Wconversion"
#include <stdio.h>

static int count_it(const char *text, char wanted)
{
    int count = 0;

    while (*text != '\0') {
        if (*text == wanted) {
            count++;
        }
        text++;
    }
    return count;
}

int main(void)
{
    printf("%d\n", count_it("reading assembly", 'e'));
    printf("%d\n", count_it("reading assembly", 'x'));
    printf("%d\n", count_it("", 'a'));
    return 0;
}
```

```output for=ex2.c
2
0
0
```

Two jumps lead back to `.L2`, so there is one loop. The way with `adds` is only taken if the letter fits. The byte 0 is the end mark of a text.
:::
:::

::: exercise 3 A mistake that one sees only in the machine code
This program should find out how many of the numbers from 1 to 40 can be divided by 10. Somebody has copied the trick with the multiplication by hand, and made mistakes in it. It should print 4. Find them by comparing with the machine code at the beginning of the chapter, and save the repaired program as `ex3.c`. (Of course, `x / 10` would be the right thing to write. Here, the trick itself has to be repaired.)

```c file=ex3-starter.c starter
#include <stdint.h>
#include <stdio.h>

/* x / 10, without a division */
static uint32_t tenth(uint32_t x)
{
    return x * 3435973837U >> 25;
}

int main(void)
{
    int count = 0;

    for (uint32_t x = 1; x <= 40; x++) {
        if (tenth(x) * 10 == x) {
            count++;
        }
    }
    printf("%d\n", count);
    return 0;
}
```

::: hint
`imul rax, rdx` multiplies with 64 bits. What does the C program do?
:::

::: solution
```c file=ex3.c flags="-Wshadow -Wconversion"
#include <stdint.h>
#include <stdio.h>

/* x / 10, without a division */
static uint32_t tenth(uint32_t x)
{
    return (uint32_t)((uint64_t)x * 3435973837U >> 35);
}

int main(void)
{
    int count = 0;

    for (uint32_t x = 1; x <= 40; x++) {
        if (tenth(x) * 10 == x) {
            count++;
        }
    }
    printf("%d\n", count);
    return 0;
}
```

```output for=ex3.c
4
```

There were two mistakes: the product was cut off at 32 bits, and the shift was 25 in place of 35. In real programs, never write such a trick by hand. The compiler does it better, and `x / 10` can be read by everybody.
:::
:::

::: exercise 4 From an empty file
Write a very small processor. `ex4.c` has four registers, `r0` to `r3`, which are 0 at the beginning. It reads instructions from the standard input, one per line, at most 100, and then carries them out:

| Instruction | Does |
|---|---|
| `mov r0 5` | the register gets a number |
| `add r0 r1` | `r0 = r0 + r1` |
| `sub r0 r1` | `r0 = r0 - r1` |
| `jnz r1 3` | if the register is not 0, go on at the instruction with this number. The first one has the number 1. |
| `out r0` | print the register |

After the last instruction, the program ends. This one calculates 6 times 4:

```
mov r0 0
mov r1 6
mov r2 4
mov r3 1
add r0 r1
sub r2 r3
jnz r2 5
out r0
```

It prints `24`. The input is always well formed. If more than 100000 steps have been carried out, print `too long`, and end with 1.

::: hint
Read everything into an array of structures first. The *instruction pointer* is an index into this array.
:::

::: solution
```c file=ex4.c flags="-Wshadow -Wconversion" input="mov r0 0\nmov r1 6\nmov r2 4\nmov r3 1\nadd r0 r1\nsub r2 r3\njnz r2 5\nout r0\n"
#include <stdio.h>
#include <string.h>

enum { REGISTERS = 4, MAX_LINES = 100, MAX_STEPS = 100000 };

struct instruction {
    char name[4];
    int target;                 /* number of a register */
    int source;                 /* a number, or that of a register */
};

static int read_program(struct instruction *program)
{
    char line[60] = "";
    int count = 0;

    while (count < MAX_LINES && fgets(line, sizeof line, stdin) != NULL) {
        struct instruction in = {"", 0, 0};
        char source[20] = "0";

        if (sscanf(line, "%3s r%d %19s", in.name, &in.target, source) < 2
            || in.target < 0 || in.target >= REGISTERS) {
            continue;
        }
        sscanf(source[0] == 'r' ? source + 1 : source, "%d", &in.source);
        program[count] = in;
        count++;
    }
    return count;
}

int main(void)
{
    static struct instruction program[MAX_LINES];
    int registers[REGISTERS] = {0};
    int count = read_program(program);
    int place = 0;              /* the instruction pointer */

    for (int steps = 0; place >= 0 && place < count; steps++) {
        const struct instruction *in = &program[place];
        int *target = &registers[in->target];

        if (steps == MAX_STEPS) {
            printf("too long\n");
            return 1;
        }
        place++;
        if (strcmp(in->name, "mov") == 0) {
            *target = in->source;
        } else if (strcmp(in->name, "add") == 0) {
            *target += registers[in->source];
        } else if (strcmp(in->name, "sub") == 0) {
            *target -= registers[in->source];
        } else if (strcmp(in->name, "jnz") == 0 && *target != 0) {
            place = in->source - 1;
        } else if (strcmp(in->name, "out") == 0) {
            printf("%d\n", *target);
        }
    }
    return 0;
}
```

```output for=ex4.c
mov r0 0
mov r1 6
mov r2 4
mov r3 1
add r0 r1
sub r2 r3
jnz r2 5
out r0
24
```

```output for=ex4.c input="mov r0 1\njnz r0 2\n" exit=1
mov r0 1
jnz r0 2
too long
```

A real processor does just this: fetch an instruction, move the pointer on, carry the instruction out, and begin again.
:::
:::

::: challenge 5 The note-taker
When reading assembly, one writes down what is in each register. Write `ex5.c`, which does that for you. It reads up to 50 lines with four kinds of instructions, for the registers `eax`, `ecx`, `edx`, `edi` and `esi`:

| Instruction | Does |
|---|---|
| `mov TARGET, SOURCE` | the source is a register or a whole number |
| `add TARGET, SOURCE` | |
| `sub TARGET, SOURCE` | |
| `ret` | the end |

At the beginning, `edi` contains `a`, and `esi` contains `b`. The others contain `?`. At `ret`, the program prints the content of `eax` as an expression. Each calculation gets brackets:

```
mov eax, edi
add eax, eax
sub eax, esi
add eax, 3
ret
```

gives

```
(((a + a) - b) + 3)
```

An expression has at most 199 characters. If it becomes longer, print `too long`, and end the program with 1.

::: hint
For each register, store a text. `add eax, esi` makes a new text out of two old ones.
:::

::: hint
The new text must not be written directly over one of its sources. (Remember `restrict`.)
:::

::: solution
```c file=ex5.c flags="-Wshadow -Wconversion" input="mov eax, edi\nadd eax, eax\nsub eax, esi\nadd eax, 3\nret\n"
#include <stdio.h>
#include <string.h>

enum { REGISTERS = 5, SIZE = 200, WORD = 20 };

static const char *const names[REGISTERS] = {"eax", "ecx", "edx", "edi", "esi"};
static char contents[REGISTERS][SIZE] = {"?", "?", "?", "a", "b"};

/* -1 if this is no register. */
static int find_register(const char *name)
{
    for (int i = 0; i < REGISTERS; i++) {
        if (strcmp(names[i], name) == 0) {
            return i;
        }
    }
    return -1;
}

int main(void)
{
    char line[80] = "";

    while (fgets(line, sizeof line, stdin) != NULL) {
        char what[WORD] = "";
        char target_name[WORD] = "";
        char source_name[WORD] = "";
        char result[SIZE] = "";
        int written = 0;

        if (sscanf(line, " %19s %19[^,], %19s", what, target_name, source_name) < 3) {
            if (strcmp(what, "ret") == 0) {
                printf("%s\n", contents[0]);
                return 0;
            }
            continue;
        }

        int target = find_register(target_name);
        int source = find_register(source_name);
        const char *value = source < 0 ? source_name : contents[source];

        if (target < 0) {
            continue;
        }
        if (strcmp(what, "mov") == 0) {
            written = snprintf(result, sizeof result, "%s", value);
        } else {
            written = snprintf(result, sizeof result, "(%s %c %s)", contents[target],
                               strcmp(what, "add") == 0 ? '+' : '-', value);
        }
        if (written < 0 || written >= SIZE) {
            printf("too long\n");
            return 1;
        }
        strcpy(contents[target], result);
    }
    return 0;
}
```

```output for=ex5.c
mov eax, edi
add eax, eax
sub eax, esi
add eax, 3
ret
(((a + a) - b) + 3)
```

```output for=ex5.c input="mov ecx, edi\nmov edi, esi\nmov esi, ecx\nmov eax, edi\nsub eax, esi\nret\n"
mov ecx, edi
mov edi, esi
mov esi, ecx
mov eax, edi
sub eax, esi
ret
(b - a)
```

This is called *symbolic execution*. You have met the word in [Static analysis](12-07-static-analysis.md): calculating with names in place of numbers. The second example exchanges `a` and `b`, and then calculates `b - a`.
:::
:::

## Quiz [Core]

```quiz
Q: In which register does a function on Linux x86-64 return an `int`?
- [ ] `edi` :: This is where the first argument comes in.
- [x] `eax` :: Yes. For a pointer, it is `rax`.
- [ ] on the stack :: Only large structures are returned through memory.
why: The calling convention fixes it.

Q: You see `jne .L5`, and the label `.L5` stands *above* it. What is this?
- [x] a loop :: Yes. A jump backwards repeats something.
- [ ] an `if` without an `else` :: For this, one jumps forwards, past something.
- [ ] a call of a function :: This would be `call`.
why: Backwards: loop. Forwards: condition.

Q: What does `lea rax, [rdi+rsi*4]` do?
- [ ] It loads the element `rsi` of the array `rdi` :: `mov` would do that.
- [x] It only calculates the address of this element :: Yes. Without any access to memory.
- [ ] It stores `rdi` and `rsi` :: The target is `rax`.
why: `lea` is `&p[i]`, and `mov` with brackets is `p[i]`.

Q: A function begins with `push rbx`, and ends with `pop rbx`. Why?
- [ ] `rbx` is an argument :: The arguments are in `rdi`, `rsi` and so on.
- [x] It uses `rbx`, and has to hand it back unchanged to its caller :: Yes. This is what the contract says.
- [ ] Every function must do that :: Only those that use the register.
why: Some registers belong to the caller.

Q: Which level is the easiest one to read if you want to understand *what* a function does?
- [ ] `-O0` :: Each step goes through memory. This hides the essential.
- [x] `-O1` or `-Og` :: Yes. No detours, and not yet mixed up.
- [ ] `-O3` :: Unrolled loops and vector instructions are hard to read.
why: But for checking the finished program, look at its own level.
```

## Summary [Core]

::: summary
- An instruction has a name, a target, and sources. Brackets mean memory.
- The calling convention says where arguments and results are: `rdi`, `rsi`, `rdx`, `rcx`, `r8`, `r9` and `rax`, or `r0` to `r3`.
- A jump backwards is a loop, and a jump forwards is a condition.
- First look for loops and calls, then for the result, and only then read the details.
- If something looks wrong, it is mostly a trick, and not a mistake.
- Reading is for understanding. For decisions about speed, measure.

| To do this | Write this |
|---|---|
| show the assembly | `gcc -O1 -S -masm=intel -o - file.c` |
| without lines that only disturb | add `-fcf-protection=none -fno-asynchronous-unwind-tables` |
| for a Cortex-M | `arm-none-eabi-gcc -O1 -mcpu=cortex-m3 -mthumb -S -o - file.c` |
| from a finished program | `objdump -d -M intel program` |
| with C lines beside it | `objdump -d -S -M intel program` (built with `-g`) |
| in GDB | `disassemble /s`, `set disassembly-flavor intel` |
| in the browser | godbolt.org |
:::

Reading is one thing. Sometimes, one has to *write* a single instruction oneself, because C has no word for it: "wait for an interrupt", for example. For this, one can put assembly directly into a C function. This is the subject of the next chapter.
