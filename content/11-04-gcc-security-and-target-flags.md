# GCC security and target flags

This program greets somebody. It has a mistake that you know well: it copies a name into an array of eight characters, and does not check whether the name fits.

```c file=greet.c part
#include <stdio.h>
#include <string.h>

static void greet(const char *name)
{
    char text[8];

    strcpy(text, name);         /* BROKEN: no check */
    printf("hello %s\n", text);
}

int main(int argc, char *argv[])
{
    greet(argc == 2 ? argv[1] : "Ada");
    return 0;
}
```

Now somebody types a name with 28 characters. We translate the same file in three ways, and do this each time. (`-U_FORTIFY_SOURCE` switches off a protection that Ubuntu would otherwise add by itself. More about it soon.)

```console varying-output match="Segmentation[\s\S]*stack smashing[\s\S]*buffer overflow"
$ gcc -std=c17 -O2 -U_FORTIFY_SOURCE -fno-stack-protector greet.c -o greet
$ ./greet "Ada Lovelace and Grace Hopper"
hello Ada Lovelace and Grace Hopper
bash: line 3:   610 Segmentation fault         ./greet "Ada Lovelace and Grace Hopper"
$ gcc -std=c17 -O2 -U_FORTIFY_SOURCE -fstack-protector-strong greet.c -o greet
$ ./greet "Ada Lovelace and Grace Hopper"
hello Ada Lovelace and Grace Hopper
*** stack smashing detected ***: terminated
bash: line 7:   626 Aborted                    ./greet "Ada Lovelace and Grace Hopper"
$ gcc -std=c17 -O2 -U_FORTIFY_SOURCE -D_FORTIFY_SOURCE=3 greet.c -o greet
$ ./greet "Ada Lovelace and Grace Hopper"
*** buffer overflow detected ***: terminated
bash: line 11:   636 Aborted                    ./greet "Ada Lovelace and Grace Hopper"
```

All three crash, but not in the same way. (The lines with `bash:` come from the shell, which reports how the program ended.) In the first one, the long name has overwritten the return address. At the end of `greet`, the program jumped to an "address" that is made of letters from the name. With other characters, chosen by somebody who knows what they are doing, it would not have crashed. It would have jumped to a place of *their* choice. The second and the third program noticed the overflow, and stopped themselves.

This chapter is about options that belong to the last step, when a program leaves your desk. Some make life hard for attackers. Others say for which processor the program is meant. At the end, there are four ready-made sets of options to copy.

::: goals
- Say what the most important security options do, and what they do not do
- Translate for another processor with `-mcpu`, `-mthumb`, `-mfpu` and `-mfloat-abi`
- Explain what is missing without an operating system, with `-ffreestanding` and `-nostdlib`
- Let GCC report how much stack each function needs
- Choose a set of options for learning, debugging, releasing and for a chip
:::

## A net under the rope [Core]

You know from [The stack up close](07-05-the-stack-up-close.md) what lies behind a local array: other variables, and then the return address. Whoever can write beyond the end of the array can decide where the function returns to. This is one of the oldest attacks there is.

Of course, the real answer is: check the length. But large programs contain mistakes that nobody knows about yet. For these, there are nets:

| Option | What it does |
|---|---|
| `-fstack-protector-strong` | puts a secret number, the *canary*, between the arrays and the return address, and checks it before the return |
| `-D_FORTIFY_SOURCE=3` | replaces `strcpy`, `memcpy`, `snprintf` and others by variants that know the size of the target array, where the compiler can find it out. (3 is the strictest level.) |
| `-fstack-clash-protection` | makes sure that a very large array on the stack cannot jump over the guard page (the story of [07-05](07-05-the-stack-up-close.md)) |
| `-fPIE` (compiler) and `-pie` (linker) | the program can be loaded at another address each time |
| `-Wl,-z,relro,-z,now` | the table with the addresses of library functions becomes read-only after the start. Otherwise, an attacker could write the address of their choice into it. |
| `-Werror=format-security` | refuses `printf(text)`, where `text` is a variable. A stranger's text must never be the format, see [10-10](10-10-variadic-functions.md). |

This is how the stack looks in `greet`, with the canary switched on:

```memory-map alt="The stack frame of greet. At the top, with the highest address, the return address. Below it the canary, a secret number. Below that the array text with eight characters. A text that is too long is written from the array upwards, over the canary, into the return address."
stack | Return address | where `greet` returns to: the goal of the attacker
stack | Canary | a secret number, checked before the return
stack | `text` | room for 8 characters: a longer name goes on upwards from here
```

A name that is too long is written from below to above. To reach the return address, it must first run over the canary. The attacker does not know the secret number, so they cannot write the right one there again.

In the example above, the canary gave the message `stack smashing detected`, and `_FORTIFY_SOURCE` gave `buffer overflow detected`. The two differ in *when* they notice it. The canary only looks at the end of the function, when the damage has been done. The fortified `strcpy` stops *before* it writes too much.

::: mental-model The net under the tightrope
An artist walks on a rope, high above the ground. Below them, a net is stretched out. If the artist falls, the performance is over, and that is embarrassing. But nobody dies.

The security options are this net. A program that falls into it *still crashes*. Its users lose their work. But nobody takes over their computer.

**Where this breaks down:** a net catches everybody who falls. The options catch only *some* mistakes. The canary sees nothing if somebody overwrites a variable next to the array, and does not get as far as the canary. And `_FORTIFY_SOURCE` can only help where the compiler knows the size.
:::

### Who switches them on?

On Ubuntu, GCC does most of this by itself. You can ask it:

```console
$ gcc -O2 -Q --help=common | grep -E 'fstack-protector-strong|fstack-clash|fPIE'
  -fPIE                       		[enabled]
  -fstack-clash-protection    		[enabled]
  -fstack-protector-strong    		[enabled]
$ echo | gcc -O2 -dM -E - | grep _FORTIFY
#define _FORTIFY_SOURCE 3
```

(In the second command, `echo |` hands GCC an empty text. The `-` stands for "read from the input, and not from a file", and `-dM -E` prints all macros that are defined.) That is why the nets had to be switched *off* at the beginning, with `-fno-stack-protector` and `-U_FORTIFY_SOURCE`. But this is a decision of Ubuntu. The original GCC, and the compilers for most chips, switch on none of it. So if it matters to you, write it down in your build.

One trap is worth knowing: **`_FORTIFY_SOURCE` works only together with optimisation**, so with `-O1` or more. With `-O0`, the setting has no effect.

And you can see the changing address yourself:

```c file=where.c part
#include <stdio.h>

int main(void)
{
    printf("main is at %p\n", (void *)main);
    return 0;
}
```

```console varying-output
$ gcc -std=c17 where.c -o where && ./where && ./where
main is at 0x56deecc12149
main is at 0x653ad91a0149
$ gcc -std=c17 -no-pie where.c -o where && ./where && ./where
main is at 0x401136
main is at 0x401136
```

The first program is somewhere else at each start. An attacker who wants to jump to a certain function does not know its address. With `-no-pie`, it always lies at the same place.

```quiz
Q: A program is translated with all the options of the table. An overflow happens. What is the best that you can expect?
- [ ] The program repairs the overflow, and goes on :: No option can guess what you really meant.
- [x] The program stops, before somebody can take it over :: Yes. A crash is the better one of two bad results.
- [ ] The compiler reports the overflow when translating :: This happens only in simple cases, and then as an ordinary warning.
why: The options limit the damage. They do not replace the check.
```

## For another processor [Core]

Until now, GCC has always made programs for your own computer. But one can also translate *on* a computer and *for* another one. This is called **cross-compiling**, and for chips, it is the only way: a microcontroller with 32 kilobytes has no room for a compiler.

For this, you need another GCC. Its name says for whom it works:

`arm-none-eabi-gcc`

- `arm`: the kind of processor. Arm processors are in nearly all phones, and in very many microcontrollers.
- `none`: there is no operating system.
- `eabi`: the *binary interface*, a set of rules about how functions hand over their parameters, and how large each type is.

On Ubuntu, the package is called `gcc-arm-none-eabi`. The language is the same C. Only the machine code is different:

```c file=scale.c part
float scale(float x)
{
    return x * 1.5f;
}
```

```console needs="arm-none-eabi-gcc"
$ arm-none-eabi-gcc -std=c17 -O2 -mcpu=cortex-m3 -mthumb -S -o - scale.c | sed -n '/^scale:/,/pc}/p' | grep -v '@'
scale:
	push	{r3, lr}
	mov	r1, #1069547520
	bl	__aeabi_fmul
	pop	{r3, pc}
```

You need not understand every line. The important one is `bl __aeabi_fmul`. `bl` is the call of a function. Why is there a call, if the program should only multiply? Because this processor, the Cortex-M3, *cannot* multiply floating-point numbers. It only knows whole numbers. So GCC calls a function that calculates it step by step with whole numbers. This takes dozens of instructions.

There are two options in the command that begin with `-m` ("machine"):

- **`-mcpu=cortex-m3`** names the exact processor. GCC then knows which instructions it has, and how fast they are.
- **`-mthumb`** chooses the instruction set *Thumb*, with short instructions of 2 or 4 bytes. The small Arm processors, whose names begin with Cortex-M, know only this one.

What happens if you forget them? Then GCC takes a very old Arm processor. You get code that your chip does not understand. At the first such instruction, it stops working, normally without any message. So **always name the processor.**

### Processors that can calculate with floats

The larger brother of the M3, the Cortex-M4, can be bought with an **FPU**, a *floating-point unit*. This is a part of the processor that calculates with floating-point numbers. To use it, GCC needs two more options:

- **`-mfpu=fpv4-sp-d16`** says *which* FPU it is. You find the name in the data sheet of the chip, or in an example project of its maker. (`sp` stands for *single precision*: this one can calculate with `float`, but not with `double`.)
- **`-mfloat-abi=`** says *how to use it*. There are three values:

| Value | Who calculates? | Where do `float` parameters travel? |
|---|---|---|
| `soft` | functions with whole numbers | in the normal registers |
| `softfp` | the FPU | in the normal registers |
| `hard` | the FPU | in the registers of the FPU |

Here is the same function with `hard`:

```console needs="arm-none-eabi-gcc"
$ arm-none-eabi-gcc -std=c17 -O2 -mcpu=cortex-m4 -mthumb -mfpu=fpv4-sp-d16 -mfloat-abi=hard -S -o - scale.c | sed -n '/^scale:/,/bx/p' | grep -v '@'
scale:
	vmov.f32	s15, #1.5e+0
	vmul.f32	s0, s0, s15
	bx	lr
```

There is no call any more. `vmul.f32` multiplies two `float` values directly. `s0` is a register of the FPU, in which `x` arrives and the result leaves.

With `softfp`, the calculation is just as fast. But `x` would arrive in a normal register, and would have to be moved into the FPU first, and the result back again. So `hard` is the best choice, if there is an FPU. `softfp` exists for one reason: its functions can work together with old libraries that were translated with `soft`.

But `hard` files cannot be mixed with `soft` files. One function puts its parameter into one register, and the other one looks for it in another. The linker notices it, and refuses. (`--specs=nosys.specs` adds a simple start code and empty functions in place of an operating system, so that we can link at all.)

```c file=user.c part
float scale(float x);

int main(void)
{
    return (int)scale(2.0f);
}
```

```console needs="arm-none-eabi-gcc" match="VFP register arguments"
$ arm-none-eabi-gcc -mcpu=cortex-m4 -mthumb -mfpu=fpv4-sp-d16 -mfloat-abi=hard -c scale.c
$ arm-none-eabi-gcc -mcpu=cortex-m4 -mthumb -mfloat-abi=soft -c user.c
$ arm-none-eabi-gcc -mcpu=cortex-m4 -mthumb -mfloat-abi=soft --specs=nosys.specs user.o scale.o 2>&1 | grep -o 'error: .*'
error: scale.o uses VFP register arguments, a.out does not
error: ld returned 1 exit status
```

"VFP" is an older name for the FPU. `a.out` is the name of the program that should have been made, and it was meant to be `soft`. So **all files of a program, and all its libraries, need the same `-m` options**, also when linking.

::: bug-story The operating system that exists because of three options
In 2012, the first Raspberry Pi was sold, a complete computer for about 35 dollars. It needed an operating system, and Debian, a well-known version of Linux, was the obvious choice. Debian already existed for Arm processors, even in two versions. But neither of them suited the new computer:

1. The first version, `armel`, was made for nearly all Arm processors, also for those without an FPU. So it was translated with the "soft" rules. It ran on the Raspberry Pi. But the Pi *had* an FPU, and this version did not use it. Everything that needed floating-point numbers was slow.
2. The second version, `armhf`, was translated with `-mfloat-abi=hard`. But it was also translated for newer processors, of the generation ARMv7. The Pi had a processor of the older generation ARMv6. It did not know some of the instructions, so these programs did not run on it at all.

So there was a slow version, and one that did not start. The programs themselves were not the problem. All of them were written in C and other languages, and the source text would have been fine. Only the options were wrong.

Mike Thompson and Peter Green, with the help of others, then translated nearly the whole of Debian once more, thousands of packages. The options were:

`-march=armv6 -mfpu=vfp -mfloat-abi=hard`

(`-march` names the generation of the processor, in place of an exact type.) They called the result Raspbian. It was much faster with floating-point numbers, and became the usual system for this computer. For years, millions of people used it.
:::

## Without a system: -ffreestanding and -nostdlib [Core]

On your PC, there is a lot around your program: an operating system, the C library, start code that calls `main`. On a small chip, there may be nothing at all. The C standard has two words for this:

- A **hosted** environment has the complete standard library, and the program begins in `main`.
- In a **freestanding** environment, only a few headers are guaranteed, those that need no code, such as `stdint.h`, `stddef.h`, `stdbool.h` and `limits.h`. How the program begins is up to the system.

GCC knows two options that people often mix up:

| Option | Speaks to | Says |
|---|---|---|
| `-ffreestanding` | the compiler | "Do not assume that there is a standard library." |
| `-nostdlib` | the linker | "Do not add the standard library and the start code." |

What does the compiler assume otherwise? It knows the functions of the library, and improves them. It turns a `printf("hi\n")` into a `puts("hi")`, for example. It is allowed to do so, because the standard says exactly what both do. But if you have written a `printf` of your own for your chip, and no `puts`, then the linker suddenly misses a function that you have never called. With `-ffreestanding`, the compiler leaves your calls as they are.

What happens with `-nostdlib` can be seen on the PC as well:

```c file=hello.c part
#include <stdio.h>

int main(void)
{
    puts("hello");
    return 0;
}
```

```console
$ gcc -std=c17 -nostdlib hello.c -o hello 2>&1 | grep -oE 'cannot find entry symbol _start|undefined reference to .*'
cannot find entry symbol _start
undefined reference to `puts'
```

Two things are missing. `puts` is in the library. And `_start`, the real beginning of each program, is in the start code. You would now have to write both yourself. For a chip, this is exactly what you will do in [Startup code](16-08-startup-code.md).

### Three functions that are always needed

Even with `-ffreestanding`, there is a surprise. This file uses no library, and has no `#include` at all:

```c file=record.c part
struct record {
    char bytes[200];
};

void copy_record(struct record *to, const struct record *from)
{
    *to = *from;
}
```

```console needs="arm-none-eabi-gcc"
$ arm-none-eabi-gcc -std=c17 -O2 -mcpu=cortex-m3 -mthumb -ffreestanding -c record.c
$ arm-none-eabi-nm record.o
00000000 T copy_record
         U memcpy
```

`U` means *undefined*: this file needs `memcpy` from somebody else. The compiler has turned the assignment of 200 bytes into a call. GCC may do this with four functions at any time: `memcpy`, `memmove`, `memset` and `memcmp`. If you work without a library, you must write these four yourself. (In exercise 2, you begin with it.)

For other helpers, there is a ready-made solution. Functions such as `__aeabi_fmul`, for things that the processor cannot do itself, are in a small library that belongs to GCC, `libgcc`. `-nostdlib` leaves it out as well, so you add it again at the end of the command: `-nostdlib main.o motor.o -lgcc`.

```quiz
Q: You write firmware without a standard library, and the linker reports `undefined reference to 'memset'`. You have never called `memset`. Where does it come from?
- [ ] From the start code, which GCC adds :: With `-nostdlib`, no start code is added.
- [x] The compiler has created the call, for example for `char buffer[100] = {0};` :: Yes. Write a `memset` of your own, or link a small library that contains one.
- [ ] From a header file that you have included :: Headers bring declarations, and no calls.
why: `memcpy`, `memmove`, `memset` and `memcmp` must always be there.
```

## How much stack does it need? [Core]

On a chip, the stack is often only 1 or 2 kilobytes in size, and no guard page notices an overflow. You have already used `-fstack-usage` in [The stack up close](07-05-the-stack-up-close.md). It writes one line for each function into a file with the ending `.su`. For daily work, there is a companion: a warning with a limit.

```c file=report.c part
#include <stdio.h>
#include <string.h>

int add_one(int x)
{
    return x + 1;
}

void print_line(int width)
{
    char line[500];

    if (width < 0 || width >= (int)sizeof line) {
        return;
    }
    memset(line, '-', sizeof line);
    line[width] = '\0';
    puts(line);
}
```

```console
$ gcc -std=c17 -O2 -fstack-usage -Wstack-usage=300 -c report.c
report.c: In function ‘print_line’:
report.c:9:6: warning: stack usage is 528 bytes [-Wstack-usage=]
    9 | void print_line(int width)
      |      ^~~~~~~~~~
$ cat report.su
report.c:4:5:add_one	8	static
report.c:9:6:print_line	528	static
```

The last word says whether the size is known: `static` means that it is always the same, and `dynamic` that it depends on a value, for example with an array of variable length. `print_line` needs over 500 bytes, and we allowed only 300. If you write `-Wstack-usage=300` into the build of your firmware, nobody can put a large array on the stack without being noticed.

Keep two limits of this method in mind. The numbers hold for *one* function, and not for the functions that it calls. You must add up a whole chain of calls, as in exercise 5. And the numbers belong to one processor and one set of options. So measure with the compiler of your chip, not with that of your PC.

## Four sets to copy [Core]

Nobody types all of this by hand each time. Decide once, and write it into your build. Here are four sets for the four usual situations. The first line of each one contains the language and the warnings, and is nearly the same everywhere.

**For learning and for exercises.** Many warnings, and everything that finds mistakes:

```
-std=c17 -Wall -Wextra -Wpedantic -Wshadow -Wconversion
-g -O0 -fsanitize=address,undefined
```

**For debugging.** For working with GDB, or if the sanitizers are too slow or too large:

```
-std=c17 -Wall -Wextra -Wpedantic -Wshadow -Wconversion
-g3 -Og
```

**For the release on a PC.** Fast, and with nets:

```
-std=c17 -Wall -Wextra -Wpedantic -Wshadow -Wconversion
-g -O2 -U_FORTIFY_SOURCE -D_FORTIFY_SOURCE=3
-fstack-protector-strong -fstack-clash-protection
-fPIE -pie -Wl,-z,relro,-z,now
```

**For a chip**, here a Cortex-M3. Small, and nothing that is not needed:

```
-std=c17 -Wall -Wextra -Wpedantic -Wshadow -Wconversion -Wundef
-g -Os -mcpu=cortex-m3 -mthumb -ffreestanding
-ffunction-sections -fdata-sections -fstack-usage
-nostdlib -Wl,--gc-sections,-Map=firmware.map
main.c startup.c -lgcc
```

(The last line shows where your files stand. `startup.c` is the start code, which you will write in Part 16, together with `memcpy` and its relatives. Until then, this set is good for translating, and not for linking.)

(If you use the small library *newlib-nano*, as in the last chapter, write `--specs=nano.specs` in place of `-ffreestanding -nostdlib`. This library brings start code, `memcpy` and `libgcc` with it. "Specs" are files with ready-made settings for GCC.)

Do these sets really work? Let us try the first three with a small program:

```c file=mean.c flags="-Wshadow -Wconversion"
#include <stdio.h>

static double mean(const int *list, int count)
{
    double sum = 0.0;

    for (int i = 0; i < count; i++) {
        sum += list[i];
    }
    return count > 0 ? sum / count : 0.0;
}

int main(void)
{
    const int steps[] = {8200, 10400, 6100};

    printf("%.1f steps a day\n", mean(steps, 3));
    return 0;
}
```

```output for=mean.c
8233.3 steps a day
```

```console
$ W="-std=c17 -Wall -Wextra -Wpedantic -Wshadow -Wconversion"
$ gcc $W -g -O0 -fsanitize=address,undefined mean.c -o mean && ./mean
8233.3 steps a day
$ gcc $W -g3 -Og mean.c -o mean && ./mean
8233.3 steps a day
$ gcc $W -g -O2 -U_FORTIFY_SOURCE -D_FORTIFY_SOURCE=3 -fstack-protector-strong -fstack-clash-protection -fPIE -pie -Wl,-z,relro,-z,now mean.c -o mean && ./mean
8233.3 steps a day
```

And for the chip, we only translate `report.c`, `record.c` and `scale.c`, and do not link. For linking, we would need start code:

```console needs="arm-none-eabi-gcc"
$ arm-none-eabi-gcc -std=c17 -Wall -Wextra -Wpedantic -Wshadow -Wconversion -Wundef -g -Os -mcpu=cortex-m3 -mthumb -ffreestanding -ffunction-sections -fdata-sections -fstack-usage -c record.c scale.c
$ ls *.su
record.su  scale.su
```

::: tip Copy a set, and then understand it
Do not collect options from the internet until the command has three lines. For each option in your build, you should be able to say in one sentence why it is there. If you cannot, look it up, or remove it.
:::

::: in-firmware Where the options come from in practice
The programs of the chip makers create a project with ready-made options. That is practical for the beginning. Look at them once, all the same. Is the FPU switched on? Which `-O` level is set? Is `--gc-sections` there? It is not rare that a project calculates with `soft` for years on a chip with an FPU, only because nobody looked.
:::

## Mistakes everyone makes [Core]

::: mistake The FPU is there, and nobody uses it
A program for a Cortex-M4 with an FPU calculates with `float` everywhere, and is still slow. The options say `-mfloat-abi=hard`, so that is right. In the code, there is this line:

```c file=slow.c part
float tenth(float x)
{
    return x * 0.1;
}
```

```console needs="arm-none-eabi-gcc"
$ arm-none-eabi-gcc -std=c17 -O2 -mcpu=cortex-m4 -mthumb -mfpu=fpv4-sp-d16 -mfloat-abi=hard -Wdouble-promotion -c slow.c
slow.c: In function 'tenth':
slow.c:3:14: warning: implicit conversion from 'float' to 'double' to match other operand of binary expression [-Wdouble-promotion]
    3 |     return x * 0.1;
      |              ^
$ arm-none-eabi-nm slow.o
         U __aeabi_d2f
         U __aeabi_dmul
         U __aeabi_f2d
00000000 T tenth
```

**What you see:** a warning, and three functions that calculate in software: `__aeabi_f2d`, `__aeabi_dmul` and `__aeabi_d2f`.

**Why:** `0.1` is a `double`. So `x` is converted into a `double`, multiplied as a `double`, and converted back. But this FPU can only do `float`.

**Fixed:** `x * 0.1f`

**How to avoid it:** `-Wdouble-promotion` for every chip with a `float` FPU. And look into the map file, or use `nm`, to see whether a name with `aeabi_d` is in there.
:::

::: mistake Believing that the net replaces the check
```c
/* The canary will catch it. */
strcpy(text, name);
```

**What you see:** in your tests, `stack smashing detected`, and the program stops. So it seems to be safe.

**Why:** it is a crash all the same. If a web server crashes at each such name, an attacker can switch it off as often as they like. And if the array is in a structure, with a variable `is_admin` behind it, the canary may see nothing at all.

**Fixed:** check the length, for example with `snprintf` and its result, as in [Building and splitting strings](06-12-building-and-splitting-strings.md).

**How to avoid it:** write the program as if there were no net. Then switch it on.
:::

Some shorter ones:

- **`-D_FORTIFY_SOURCE=3` without `-O`.** It has no effect.
- **`-mcpu` only when translating.** When linking, GCC chooses the library by these options. If they are missing there, it takes one for the wrong processor.
- **`-ffreestanding` for a normal PC program.** It then loses useful warnings and improvements for library functions.
- **`-nostdlib` without `-lgcc`.** Then functions such as `__aeabi_fmul` are missing.
- **`-march=native` for a program that you give away.** It may stop on other computers. See [11-02](11-02-gcc-for-everyday-work.md).

::: wondering
**Do the security options make my program slower?** A little. The canary costs a few instructions in each function with an array. For most programs, you cannot measure it. Nearly all Linux distributions translate all their programs in this way.

**Why was `-O2` in the first example, and not `-O0`?** Because the optimised version shows more clearly what an attacker sees, and because `_FORTIFY_SOURCE` needs it.

**Do I need an Arm board now?** No. Everything here runs on your PC. From Part 16 on, you will also *run* programs for the Cortex-M3, on a simulated board. The Cortex-M3 has no FPU, so for these chapters, `-mcpu=cortex-m3 -mthumb` is enough.
:::

## All nets with one option, and more about the processor [Deeper]

**`-fhardened`** exists since GCC 14. It switches on the usual security options together. It is made for release builds on Linux. You can ask what it contains:

```console needs="gcc>=14"
$ gcc --help=hardened
The following options are enabled by -fhardened:
  -D_FORTIFY_SOURCE=3 (or =2 for glibc < 2.35)
  -D_GLIBCXX_ASSERTIONS
  -ftrivial-auto-var-init=zero
  -fPIE  -pie
  -Wl,-z,now
  -Wl,-z,relro
  -fstack-protector-strong
  -fstack-clash-protection
  -fcf-protection=full
```

Most of these you know from the table above. `-ftrivial-auto-var-init=zero` lets uninitialised local variables begin with 0, and `-fcf-protection` allows jumps only to places that are meant for it. If you already set one of them yourself, `-fhardened` leaves your choice alone, and tells you about it with a warning.

**`-mcpu`, `-march` and `-mtune`.** On Arm, `-mcpu` names an exact processor. `-march` names only a generation, such as `armv7-m`. The code then runs on all processors of this generation. `-mtune` says: "make it fast for *this* one, but use only instructions that `-march` allows." On x86-64, the names are used differently: there, `-march=` also takes the name of an exact processor.

**Which libraries belong to my options?** An Arm GCC brings the C library along in many variants, one for each useful combination. `arm-none-eabi-gcc -print-multi-directory`, with your `-m` options in front, prints which one is taken:

```console needs="arm-none-eabi-gcc"
$ arm-none-eabi-gcc -mcpu=cortex-m3 -mthumb -print-multi-directory
thumb/v7-m/nofp
$ arm-none-eabi-gcc -mcpu=cortex-m4 -mthumb -mfpu=fpv4-sp-d16 -mfloat-abi=hard -print-multi-directory
thumb/v7e-m+fp/hard
```

If a program for a chip crashes directly at the start, look for this folder in the map file. If the libraries there come from another folder, an `-m` option is missing in the link command.

## The exact rules [Expert]

- Freestanding, in C17, guarantees these headers: `float.h`, `iso646.h`, `limits.h`, `stdalign.h`, `stdarg.h`, `stdbool.h`, `stddef.h`, `stdint.h` and `stdnoreturn.h`. In C23, a few more are added, and some functions of `string.h`.
- The macro `__STDC_HOSTED__` is 1 in a hosted environment, and 0 in a freestanding one. `-ffreestanding` sets it to 0.
- `-ffreestanding` contains `-fno-builtin`. In addition, `main` is then an ordinary function without special rules: no warning about its parameters, and no automatic `return 0`.
- `-nostartfiles` leaves out only the start code, `-nodefaultlibs` only the libraries. `-nostdlib` is both together.
- The canary itself comes from the C library or the start code. On a chip, you have to provide the variable `__stack_chk_guard` and the function `__stack_chk_fail` yourself, if you want to use `-fstack-protector`.
- `_FORTIFY_SOURCE` is a feature of the C library (glibc), and not of the compiler alone. Level 3 needs GCC 12 or newer, and glibc 2.35 or newer. Other libraries, such as newlib, support less of it or nothing.
- On Linux, the processor refuses to carry out machine code that lies on the stack. So an attacker cannot simply write instructions into an array. If the linker warns about an "executable stack", some object file has switched this protection off, usually an old one written in assembly.

## Exercises [Core]

Save your answers in `my-work/11-04/`, and check them from there with
`python3 ../../tools/try.py 11-04 1`.

::: exercise 1 Predict, then change
This program builds a canary by hand. The array `memory` has 12 places. The first 8 are for a name, and the last 4 are the guard, filled with `#`. `memcpy` writes the name with its end mark, without checking whether it fits into 8 places. (It always fits into 12, so nothing undefined happens here.) What is printed?

```c file=ex1-start.c
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

#define ROOM 8
#define GUARD 4

static bool guard_is_intact(const char *memory)
{
    for (int i = ROOM; i < ROOM + GUARD; i++) {
        if (memory[i] != '#') {
            return false;
        }
    }
    return true;
}

int main(void)
{
    const char *names[] = {"Ada", "Barbara", "Margaret"};

    for (int i = 0; i < 3; i++) {
        char memory[ROOM + GUARD];

        memset(memory, '#', sizeof memory);
        memcpy(memory, names[i], strlen(names[i]) + 1);
        printf("%s: %s\n", names[i],
               guard_is_intact(memory) ? "intact" : "damaged");
    }
    return 0;
}
```

```output for=ex1-start.c predict
Ada: intact
Barbara: intact
Margaret: damaged
```

Save it as `ex1.c`. Now do it as `_FORTIFY_SOURCE` does: check *before* writing. Write a function `bool copy_checked(char *target, size_t size, const char *text)`, which writes only if the text and its end mark fit. If they do not fit, the program should print `refused`. The guard stays, as a second net:

```
Ada: intact
Barbara: intact
Margaret: refused
```

::: hint
How many characters does "Margaret" have, and how many places does it need?
:::

::: hint
The function gets the size `ROOM`, and not `sizeof memory`.
:::

::: solution
```c file=ex1.c flags="-Wshadow -Wconversion"
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

#define ROOM 8
#define GUARD 4

static bool guard_is_intact(const char *memory)
{
    for (int i = ROOM; i < ROOM + GUARD; i++) {
        if (memory[i] != '#') {
            return false;
        }
    }
    return true;
}

static bool copy_checked(char *target, size_t size, const char *text)
{
    size_t needed = strlen(text) + 1;

    if (needed > size) {
        return false;
    }
    memcpy(target, text, needed);
    return true;
}

int main(void)
{
    const char *names[] = {"Ada", "Barbara", "Margaret"};

    for (int i = 0; i < 3; i++) {
        char memory[ROOM + GUARD];

        memset(memory, '#', sizeof memory);
        if (!copy_checked(memory, ROOM, names[i])) {
            printf("%s: refused\n", names[i]);
            continue;
        }
        printf("%s: %s\n", names[i],
               guard_is_intact(memory) ? "intact" : "damaged");
    }
    return 0;
}
```

```output for=ex1.c
Ada: intact
Barbara: intact
Margaret: refused
```

"Margaret" has 8 letters, and needs 9 places. Only the end mark falls into the guard, one single byte. A real canary would notice it, too: on Linux, its first byte is a zero, but the *last* zero of a string falls exactly on it. So an overflow by one single zero can go unnoticed. The check in front has no such gap.
:::
:::

::: exercise 2 Complete the small library
Without a standard library, you have to provide `memset` and `memcmp` yourself. Complete the two functions. Here, they have names of their own, so that they do not get in the way of the real ones. `my_memcmp` hands back 0 if all bytes are equal. Otherwise, the first different byte decides: a negative number if it is smaller in `a`, and a positive one if it is larger. The bytes are compared as `unsigned char`. Save the program as `ex2.c`.

```c file=ex2-starter.c starter
#include <assert.h>
#include <stddef.h>
#include <stdio.h>

static void *my_memset(void *target, int value, size_t count)
{
    /* your code here */
    return target;
}

static int my_memcmp(const void *a, const void *b, size_t count)
{
    /* your code here */
    return 0;
}

int main(void)
{
    unsigned char bytes[5] = {1, 2, 3, 4, 5};

    assert(my_memset(bytes, 0, 3) == bytes);
    assert(bytes[0] == 0 && bytes[2] == 0 && bytes[3] == 4);
    my_memset(bytes, 0x1FF, 1);             /* only the lowest byte counts */
    assert(bytes[0] == 0xFF && bytes[1] == 0);

    assert(my_memcmp("abc", "abd", 2) == 0);
    assert(my_memcmp("abc", "abd", 3) < 0);
    assert(my_memcmp("\xF0", "\x10", 1) > 0);
    assert(my_memcmp("x", "y", 0) == 0);
    printf("All tests passed.\n");
    return 0;
}
```

::: hint
Store each `void *` in a pointer to `unsigned char` first. Then you can go through the bytes with an index.
:::

::: hint
`(unsigned char)value` keeps only the lowest byte.
:::

::: solution
```c file=ex2.c flags="-Wshadow -Wconversion"
#include <assert.h>
#include <stddef.h>
#include <stdio.h>

static void *my_memset(void *target, int value, size_t count)
{
    unsigned char *bytes = target;

    for (size_t i = 0; i < count; i++) {
        bytes[i] = (unsigned char)value;
    }
    return target;
}

static int my_memcmp(const void *a, const void *b, size_t count)
{
    const unsigned char *left = a;
    const unsigned char *right = b;

    for (size_t i = 0; i < count; i++) {
        if (left[i] != right[i]) {
            return left[i] < right[i] ? -1 : 1;
        }
    }
    return 0;
}

int main(void)
{
    unsigned char bytes[5] = {1, 2, 3, 4, 5};

    assert(my_memset(bytes, 0, 3) == bytes);
    assert(bytes[0] == 0 && bytes[2] == 0 && bytes[3] == 4);
    my_memset(bytes, 0x1FF, 1);             /* only the lowest byte counts */
    assert(bytes[0] == 0xFF && bytes[1] == 0);

    assert(my_memcmp("abc", "abd", 2) == 0);
    assert(my_memcmp("abc", "abd", 3) < 0);
    assert(my_memcmp("\xF0", "\x10", 1) > 0);
    assert(my_memcmp("x", "y", 0) == 0);
    printf("All tests passed.\n");
    return 0;
}
```

```output for=ex2.c
All tests passed.
```

If you ever write a real `memset` for a chip, there is a trap: GCC may recognise the loop as "this is a `memset`", and replace it by a call of `memset`, so by a call of itself, without end. For this one file, one switches that off, with `-fno-tree-loop-distribute-patterns`.
:::
:::

::: exercise 3 Repair the stack report
This program reads a `.su` file from the standard input, so you can start it with `./ex3 < report.su`. Each line has the form `FILE:LINE:COLUMN:FUNCTION`, then a tab, the bytes, a tab, and the word `static` or `dynamic`. It should print every function that needs more than 100 bytes, every function whose size is `dynamic`, and at the end the largest number. For

```
a.c:4:5:add	16	static
a.c:9:6:show	528	static
b.c:3:6:any	48	dynamic
```

it should print:

```
show needs 528 bytes
any has no fixed size
largest: 528
```

There are three mistakes in it. Save it as `ex3.c`.

```c file=ex3-starter.c starter input="a.c:4:5:add\t16\tstatic\na.c:9:6:show\t528\tstatic\nb.c:3:6:any\t48\tdynamic\n"
#include <stdio.h>
#include <string.h>

#define LIMIT 100

int main(void)
{
    char line[300] = "";
    int largest = 0;

    while (fgets(line, sizeof line, stdin) != NULL) {
        char place[200] = "";
        char kind[20] = "";
        int bytes = 0;

        if (sscanf(line, "%199s %d %19s", place, &bytes, kind) != 3) {
            continue;
        }

        const char *name = strchr(place, ':') + 1;

        if (bytes < LIMIT) {
            printf("%s needs %d bytes\n", name, bytes);
        }
        if (kind == "dynamic") {
            printf("%s has no fixed size\n", name);
        }
        if (bytes > largest) {
            largest = bytes;
        }
    }
    printf("largest: %d\n", largest);
    return 0;
}
```

::: hint
The name of the function stands behind the *last* colon. Which function searches from the end?
:::

::: hint
One of the mistakes gives a warning with `-Wall`.
:::

::: solution
```c file=ex3.c flags="-Wshadow -Wconversion" input="a.c:4:5:add\t16\tstatic\na.c:9:6:show\t528\tstatic\nb.c:3:6:any\t48\tdynamic\n"
#include <stdio.h>
#include <string.h>

#define LIMIT 100

int main(void)
{
    char line[300] = "";
    int largest = 0;

    while (fgets(line, sizeof line, stdin) != NULL) {
        char place[200] = "";
        char kind[20] = "";
        int bytes = 0;

        if (sscanf(line, "%199s %d %19s", place, &bytes, kind) != 3) {
            continue;
        }

        const char *colon = strrchr(place, ':');
        const char *name = colon == NULL ? place : colon + 1;

        if (bytes > LIMIT) {
            printf("%s needs %d bytes\n", name, bytes);
        }
        if (strcmp(kind, "dynamic") == 0) {
            printf("%s has no fixed size\n", name);
        }
        if (bytes > largest) {
            largest = bytes;
        }
    }
    printf("largest: %d\n", largest);
    return 0;
}
```

```output for=ex3.c
a.c:4:5:add	16	static
a.c:9:6:show	528	static
show needs 528 bytes
b.c:3:6:any	48	dynamic
any has no fixed size
largest: 528
```

The mistakes: `strchr` finds the *first* colon, the comparison was the wrong way round, and `==` compares the addresses of two strings. In addition, the solution checks whether there is a colon at all. `strchr(...) + 1` would otherwise calculate with `NULL`.
:::
:::

::: exercise 4 From an empty file
Write `ex4.c`, a small helper for your own work. It gets the name of a set, and prints the options of this set in one line, with a space between them. (These sets are a little shorter than those in the chapter.)

- `learning`: `-std=c17 -Wall -Wextra -Wpedantic -g -O0 -fsanitize=address,undefined`
- `debug`: `-std=c17 -Wall -Wextra -Wpedantic -g3 -Og`
- `release`: `-std=c17 -Wall -Wextra -Wpedantic -g -O2 -D_FORTIFY_SOURCE=3`
- `chip`: `-std=c17 -Wall -Wextra -Wpedantic -g -Os -mcpu=cortex-m3 -mthumb`

The first four options are the same everywhere, and should stand only *once* in your source text. With an unknown name, or without exactly one argument, print this on `stderr`, and hand back 2:

```
Usage: ex4 SET
sets: learning debug release chip
```

Then you can write `gcc $(./ex4 debug) mean.c -o mean`. (`$(...)` puts the output of a program into the command.)

::: hint
A table: an array of structures with a name and the special options. Two string literals side by side are joined, and a macro can hold the common part.
:::

::: hint
Let the usage message go through the same table. Then a new set needs only one new line.
:::

::: solution
```c file=ex4.c flags="-Wshadow -Wconversion" args="debug"
#include <stdio.h>
#include <string.h>

#define COMMON "-std=c17 -Wall -Wextra -Wpedantic "
#define COUNT(list) (sizeof (list) / sizeof (list)[0])

struct set {
    const char *name;
    const char *options;
};

static const struct set sets[] = {
    {"learning", COMMON "-g -O0 -fsanitize=address,undefined"},
    {"debug", COMMON "-g3 -Og"},
    {"release", COMMON "-g -O2 -D_FORTIFY_SOURCE=3"},
    {"chip", COMMON "-g -Os -mcpu=cortex-m3 -mthumb"},
};

static const struct set *find(const char *name)
{
    for (size_t i = 0; i < COUNT(sets); i++) {
        if (strcmp(sets[i].name, name) == 0) {
            return &sets[i];
        }
    }
    return NULL;
}

int main(int argc, char *argv[])
{
    const struct set *set = argc == 2 ? find(argv[1]) : NULL;

    if (set == NULL) {
        fprintf(stderr, "Usage: ex4 SET\nsets:");
        for (size_t i = 0; i < COUNT(sets); i++) {
            fprintf(stderr, " %s", sets[i].name);
        }
        fprintf(stderr, "\n");
        return 2;
    }
    printf("%s\n", set->options);
    return 0;
}
```

```output for=ex4.c
-std=c17 -Wall -Wextra -Wpedantic -g3 -Og
```

```output for=ex4.c args="chip"
-std=c17 -Wall -Wextra -Wpedantic -g -Os -mcpu=cortex-m3 -mthumb
```

```output for=ex4.c args="fast" exit=2
Usage: ex4 SET
sets: learning debug release chip
```

```output for=ex4.c args="" exit=2
Usage: ex4 SET
sets: learning debug release chip
```

From [the next chapter](11-05-make-basics.md) on, a Makefile keeps your options, and you will not need this helper any more.
:::
:::

::: challenge 5 The deepest call
`-fstack-usage` tells you what each function needs by itself. But how much stack does the whole program need, in the worst case? The program reads two kinds of lines from the standard input:

```
stack main 32
stack show 528
stack log 64
stack blink 16
call main show
call main blink
call show log
```

`stack` names a function and its bytes. `call A B` means that `A` calls `B`. Write `ex5.c`, which prints the deepest way that begins at `main`:

```
main 32
show 528
log 64
total 624
```

- If two ways need the same, take the one whose `call` line comes first.
- If a function calls itself, directly or by a detour, and can be reached from `main`, print only `no limit: recursion through NAME`. `NAME` is the first function that you meet for the second time on your way.
- At most 50 functions and 200 calls are needed. All functions have a `stack` line before the first `call`. If a `call` line names an unknown function, ignore the line.

::: hint
The need of a function is: its own bytes, plus the largest need among all the functions that it calls. This is a function that calls itself.
:::

::: hint
For recursion: mark a function as "on the way" when you enter it, and take the mark away when you leave it. If you come to a function that has this mark, there is a circle.
:::

::: hint
Remember for each function which of its calls was the deepest one. Then you can print the way at the end, from `main` on.
:::

::: solution
```c file=ex5.c flags="-Wshadow -Wconversion" input="stack main 32\nstack show 528\nstack log 64\nstack blink 16\ncall main show\ncall main blink\ncall show log\n"
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

#define MAX_FUNCTIONS 50
#define MAX_CALLS 200

struct function {
    char name[40];
    long bytes;
    int deepest;                /* the index of the next one, or -1 */
    bool on_the_way;
};

struct call {
    int from;
    int to;
};

struct program {
    struct function functions[MAX_FUNCTIONS];
    int function_count;
    struct call calls[MAX_CALLS];
    int call_count;
};

static int find(const struct program *p, const char *name)
{
    for (int i = 0; i < p->function_count; i++) {
        if (strcmp(p->functions[i].name, name) == 0) {
            return i;
        }
    }
    return -1;
}

static void read_program(struct program *p)
{
    char line[200] = "";

    while (fgets(line, sizeof line, stdin) != NULL) {
        char first[40] = "";
        char second[40] = "";
        long bytes = 0;

        if (sscanf(line, "stack %39s %ld", first, &bytes) == 2) {
            if (p->function_count < MAX_FUNCTIONS) {
                struct function *f = &p->functions[p->function_count];

                strcpy(f->name, first);
                f->bytes = bytes;
                f->deepest = -1;
                p->function_count++;
            }
        } else if (sscanf(line, "call %39s %39s", first, second) == 2) {
            int from = find(p, first);
            int to = find(p, second);

            if (from >= 0 && to >= 0 && p->call_count < MAX_CALLS) {
                p->calls[p->call_count] = (struct call){from, to};
                p->call_count++;
            }
        }
    }
}

/* The need of a function and everything below it. If there is a circle,
   the result is -1, and *circle is the function that was met again. */
static long need(struct program *p, int index, int *circle)
{
    struct function *f = &p->functions[index];
    long most = 0;

    if (f->on_the_way) {
        *circle = index;
        return -1;
    }
    f->on_the_way = true;
    for (int i = 0; i < p->call_count; i++) {
        if (p->calls[i].from == index) {
            long below = need(p, p->calls[i].to, circle);

            if (below < 0) {
                return -1;
            }
            if (below > most) {
                most = below;
                f->deepest = p->calls[i].to;
            }
        }
    }
    f->on_the_way = false;
    return f->bytes + most;
}

int main(void)
{
    static struct program p;
    int circle = -1;

    read_program(&p);

    int start = find(&p, "main");

    if (start < 0) {
        fprintf(stderr, "there is no main\n");
        return 1;
    }

    long total = need(&p, start, &circle);

    if (total < 0) {
        printf("no limit: recursion through %s\n", p.functions[circle].name);
        return 0;
    }
    for (int i = start; i >= 0; i = p.functions[i].deepest) {
        printf("%s %ld\n", p.functions[i].name, p.functions[i].bytes);
    }
    printf("total %ld\n", total);
    return 0;
}
```

```output for=ex5.c
stack main 32
stack show 528
stack log 64
stack blink 16
call main show
call main blink
call show log
main 32
show 528
log 64
total 624
```

```output for=ex5.c input="stack main 8\nstack a 16\nstack b 16\ncall main a\ncall a b\ncall b a\n"
stack main 8
stack a 16
stack b 16
call main a
call a b
call b a
no limit: recursion through a
```

```output for=ex5.c input="stack main 8\nstack a 16\nstack lost 900\ncall lost lost\ncall main a\ncall main gone\n"
stack main 8
stack a 16
stack lost 900
call lost lost
call main a
call main gone
main 8
a 16
total 24
```

In the last test, `lost` calls itself, but nobody calls `lost`. So it does not matter. A real tool gets the calls from the compiler, with the option `-fcallgraph-info=su`. What no tool sees by itself are calls through function pointers, and the interrupts, which can come on top at any time.
:::
:::

## Quiz [Core]

```quiz
Q: What does `stack smashing detected` mean?
- [x] The canary in front of the return address was changed, so an array on the stack was overrun :: Yes. The function noticed it before its `return`, and stopped the program.
- [ ] The stack was full :: An overflow of the whole stack normally ends in a segmentation fault.
- [ ] An attack has taken place :: Perhaps. Most of the time, it is an ordinary mistake in your own program.
why: Look for the array in the function that stopped, and use AddressSanitizer to find the exact line.

Q: You translate with `-O0 -D_FORTIFY_SOURCE=3`. What does the second option do?
- [ ] It protects all arrays on the stack :: This is the task of `-fstack-protector-strong`.
- [x] Nothing :: Yes. It needs at least `-O1`.
- [ ] It adds the sanitizers :: These are independent options.
why: The compiler finds out the sizes of the targets only when it optimises.

Q: A chip has a Cortex-M4 with an FPU for `float`. Which options let it work, and pass parameters in its registers?
- [ ] `-mcpu=cortex-m4 -mthumb` :: Whether the FPU is used is not certain then, and depends on defaults. Name it.
- [ ] `-mcpu=cortex-m4 -mthumb -mfpu=fpv4-sp-d16 -mfloat-abi=soft` :: With `soft`, everything is calculated with whole numbers.
- [x] `-mcpu=cortex-m4 -mthumb -mfpu=fpv4-sp-d16 -mfloat-abi=hard` :: Yes. And all files and libraries must be translated in this way.
why: `-mfpu` says which one is there, and `-mfloat-abi` how it is used.

Q: What is the difference between `-ffreestanding` and `-nostdlib`?
- [ ] There is none, both leave out the library :: They speak to different programs.
- [ ] `-ffreestanding` is for Arm, `-nostdlib` for the PC :: Both exist everywhere.
- [x] The first one tells the compiler what it may not assume, the second one tells the linker what it should not add :: Yes. In firmware, one often needs both.
why: Even with both, the compiler may still ask for `memcpy`, `memmove`, `memset` and `memcmp`.

Q: Which set belongs to a program that you hand on to users of a PC?
- [ ] `-g -O0 -fsanitize=address,undefined` :: Slow, large, and made for testing.
- [x] `-O2`, with `_FORTIFY_SOURCE`, canary and PIE :: Yes. Fast, and with nets.
- [ ] `-Os -nostdlib` :: Without the standard library, it would not even link.
why: And run your tests with exactly this set as well.
```

## Summary [Core]

::: summary
- Security options turn "taken over" into "crashed". They do not repair anything.
- `_FORTIFY_SOURCE` needs `-O1` or more. Ubuntu switches most nets on, other compilers do not.
- For a chip: always name the processor, and use the same `-m` options for all files and for linking.
- `hard`, `softfp` and `soft` say who calculates with `float`, and where parameters travel.
- `-ffreestanding` speaks to the compiler, `-nostdlib` to the linker. `memcpy` and its three relatives are always needed.
- `-fstack-usage` measures single functions, and `-Wstack-usage=` sets a limit.

**All flags of the last four chapters:**

| Purpose | Flags |
|---|---|
| language | `-std=c17`, `-std=gnu17` |
| warnings | `-Wall -Wextra -Wpedantic -Wshadow -Wconversion`, `-Wundef`, `-Wdouble-promotion` |
| stop after a stage | `-E`, `-S`, `-c`, and `-save-temps` |
| optimise | `-O0`, `-Og`, `-O2`, `-Os`, `-flto` |
| find mistakes | `-g`, `-g3`, `-fsanitize=address,undefined`, `-fno-sanitize-recover=all` |
| find files | `-I folder`, `-L folder`, `-lname` |
| settings | `-DNAME=value`, `-UNAME`, `-DNDEBUG` |
| make it smaller | `-ffunction-sections -fdata-sections -Wl,--gc-sections` |
| look inside | `-Wl,-Map=x.map`, then `size`, `nm -S --size-sort`, `objdump -h` |
| libraries | `-fPIC -shared`, `-static` |
| nets | `-fstack-protector-strong -D_FORTIFY_SOURCE=3 -fPIE -pie` |
| processor | `-mcpu=`, `-mthumb`, `-mfpu=`, `-mfloat-abi=` |
| without a system | `-ffreestanding -nostdlib`, and `-lgcc` at the end |
| stack | `-fstack-usage`, `-Wstack-usage=300` |
:::

The commands have become long. Nobody wants to type three lines each time, and with ten files, you would also have to remember which one you have changed. There is a program for that, and it is nearly as old as C itself. It is called `make`.
