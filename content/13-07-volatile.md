# Volatile

A chip is connected to a computer by a cable. To send a character, the program on the chip writes it to a certain address, the *data register*. This looks like memory, but behind the address there is no memory. There is a piece of hardware, the *UART*, which takes the character and sends it over the cable. This function should send "Hi":

```c file=send.c part
#include <stdint.h>

struct uart {                       /* the registers of the serial interface */
    uint32_t status;
    uint32_t data;
};

void send_hi(struct uart *u)
{
    u->data = 'H';
    u->data = 'i';
}
```

On the other side, only an "i" arrives. Always. The cable is all right, and so is the chip. The machine code shows what has happened. (The `H` has the number 72, and the `i` has 105.)

```console needs="arm-none-eabi-gcc"
$ arm-none-eabi-gcc -std=c17 -O2 -mcpu=cortex-m3 -mthumb -S -o - send.c | sed -n '/^send_hi:/,/bx/p' | grep -v '@'
send_hi:
	movs	r3, #105
	str	r3, [r0, #4]
	bx	lr
```

There is only one `str`, "store". (`[r0, #4]` is the address in `r0` plus 4 bytes: the member `data`.) The 72 does not appear at all. The compiler has thought: "Somebody writes twice into the same variable, one directly after the other. Nobody reads it in between. So the first write is superfluous." For an ordinary variable, this is right, and it makes programs faster. But this is no ordinary variable.

With the word **`volatile`**, you tell the compiler that somebody else is looking.

::: goals
- Say exactly what `volatile` promises
- Know the places where it is needed, and those where it only does harm
- Read and write `const volatile` and pointers to volatile things
- Say why `volatile` is not enough for sharing data
:::

## What it promises [Core]

```c file=send-volatile.c part
#include <stdint.h>

struct uart {
    volatile uint32_t status;
    volatile uint32_t data;
};

void send_hi(struct uart *u)
{
    u->data = 'H';
    u->data = 'i';
}
```

```console needs="arm-none-eabi-gcc"
$ arm-none-eabi-gcc -std=c17 -O2 -mcpu=cortex-m3 -mthumb -S -o - send-volatile.c | sed -n '/^send_hi:/,/bx/p' | grep -v '@'
send_hi:
	movs	r2, #72
	movs	r3, #105
	str	r2, [r0, #4]
	str	r3, [r0, #4]
	bx	lr
```

Now there are two `str`, first the 72, and then the 105, and "Hi" arrives. (We assume here that the UART can take the characters so quickly. A real driver first asks in the register `status` whether there is room.) `volatile` means:

1. **Each access in the program becomes an access in the machine code.** None is left out, and none is added.
2. **Their order remains**, among all accesses to *volatile* things.

That is all. It says nothing about ordinary variables, nothing about speed, and nothing about other threads. We come back to this.

::: mental-model A telephone call and a note
An ordinary variable is a note on your own desk. If you write "5" on it, and directly afterwards "7", nobody can ever find out that there was a 5. So you may save yourself the first one. You may also remember what is on the note, instead of looking each time.

A volatile variable is a telephone. If you say "Hello" and then "Goodbye", you must really say both, and in this order. Somebody is listening. And if you want to know what the other one is saying *now*, you must listen again. What they said a minute ago does not help.

**Where this breaks down:** on the telephone, you notice whether the other one has understood you. A write into a register is gone, and you get no answer, unless you read another register for it.
:::

## Three places where you need it [Core]

| Who else looks? | Example | What the compiler would do without `volatile` |
|---|---|---|
| **hardware** | registers of a chip | leave out writes, remember old values |
| **a function that interrupts the program** | a signal handler on Linux, an interrupt on a chip | read a flag once, and then never again |
| **`longjmp`**, a jump out of several functions at once | see [Long jumps](13-10-long-jumps.md) | keep the new value of a variable only inside the processor, where the jump loses it |

An *interrupt* is a signal from the hardware, such as "a key was pressed". The processor then stops the program in the middle, carries out a certain function, and goes on where it was.

(The word *register* has two meanings, unfortunately. The registers of the hardware have an address, and are what this chapter is about. The registers of the processor, such as `r0` and `r3`, are its few places for calculating. They have no address.)

The first case, the hardware, also exists for reading. This loop waits until the hardware sets a bit:

```c file=wait.c part
#include <stdint.h>

void wait_plain(const uint32_t *status)
{
    while ((*status & 1U) == 0) {
    }
}

void wait_volatile(const volatile uint32_t *status)
{
    while ((*status & 1U) == 0) {
    }
}
```

```console needs="arm-none-eabi-gcc"
$ arm-none-eabi-gcc -std=c17 -O2 -mcpu=cortex-m3 -mthumb -S -o - wait.c | sed -n '/^wait_/,/size/p' | grep -v '@\|size'
wait_plain:
	ldr	r3, [r0]
	lsls	r3, r3, #31
	bpl	.L3
	bx	lr
.L3:
	b	.L3
wait_volatile:
.L6:
	ldr	r3, [r0]
	lsls	r3, r3, #31
	bpl	.L6
	bx	lr
```

You need not know each instruction. `ldr` means "load from memory", and `b...` are jumps. Look where the jumps lead. In `wait_volatile`, the loop goes back to the label in front of the `ldr`, so it reads anew each time. In `wait_plain`, the value is loaded once. If the bit is not set then, the program arrives at an instruction that jumps to *itself*, for ever.

The second case you know from [What the optimiser may do](09-02-what-the-optimiser-may-do.md): the alarm that nobody hears. For a flag that a signal handler sets, the right type is `volatile sig_atomic_t`. [Signals](13-09-signals.md) come soon.

### const volatile: is this not a contradiction?

No. The two words speak about different sides:

- `const`: *I* must not change it.
- `volatile`: *somebody else* may change it.

A clock register is just that. The hardware counts it up, and the program may only read it:

```c part
extern const volatile uint32_t ticks;
```

If you write `ticks = 0;`, you get an error. And if you read it twice, it is really read twice.

### At which place does the word stand?

With pointers, it is the same as with `const`: read from the right to the left.

| Declaration | Means |
|---|---|
| `volatile uint32_t *p` | an ordinary pointer to something volatile. **This is what you nearly always need.** |
| `uint32_t *volatile p` | a volatile pointer to something ordinary: *the address itself* can change at any time |
| `const volatile uint32_t *p` | a pointer to a register that one may only read |
| `volatile uint32_t *const p` | a pointer that always leads to the same register |

A register at a fixed address is therefore often written like this:

```c part
#define STATUS (*(volatile uint32_t *)0x40004400)
```

(Which register has which address, the manufacturer decides. It is in the data sheet of the chip.) After this, `STATUS` can be used like a variable. With the cast, the number becomes an address, and the `*` in front goes to the content.

```quiz
Q: `volatile int x;` How many times does `x = x + x;` access `x` in memory?
- [ ] once :: Only a compiler that ignores `volatile` would do that.
- [ ] twice :: `x` stands there three times.
- [x] three times: two reads, one write :: Yes. Each `x` in the program is one access.
why: What you write is what happens. So count.
```

## What it does not do [Core]

`volatile` has a reputation as a magic word for everything that has to do with "at the same time". This is wrong, and dangerous.

### It does not keep steps together

```c file=count.c part
volatile int visitors;

void one_more(void)
{
    visitors++;
}
```

```console needs="arm-none-eabi-gcc"
$ arm-none-eabi-gcc -std=c17 -O2 -mcpu=cortex-m3 -mthumb -S -o - count.c | sed -n '/^one_more:/,/bx/p' | grep -v '@'
one_more:
	ldr	r2, .L3
	ldr	r3, [r2]
	adds	r3, r3, #1
	str	r3, [r2]
	bx	lr
```

`visitors++` consists of three steps: load, add, store. If an interrupt comes between them, and also executes `visitors++`, both have loaded the same number, and one visitor is lost:

```timeline alt="The main program loads 7. Then an interrupt loads 7, adds 1 and stores 8. After that, the main program goes on with its 7, adds 1, and stores 8 as well. One visitor is missing."
unit: step
main | 0-2 load, 6-9 add and store
interrupt | 2-6 load and add and store
```

Two visitors have come, and the number has only grown by one. `volatile` has even *guaranteed* that all four accesses (two times load, two times store) really happen. What is missing is that the three steps stay together, so that nobody can come in between. This is called *atomic*. On a chip, one can switch off the interrupt for a moment. And C has special variables for it, the [atomics](13-13-atomics.md).

### It does not protect the ordinary variables around it

A program often puts data somewhere, and then sets a flag: "ready". An interrupt looks at the flag, and takes the data. Is it enough if the flag is volatile?

```c file=publish.c part
#include <stdint.h>

uint32_t place[2];              /* the present message, and the next one */
volatile int ready;

void publish(uint32_t x)
{
    place[0] = x;
    ready = 1;                  /* place[0] may be taken now */
    place[1] = x;               /* and only then the next one */
}
```

```console needs="arm-none-eabi-gcc"
$ arm-none-eabi-gcc -std=c17 -O2 -mcpu=cortex-m3 -mthumb -S -o - publish.c | sed -n '/^publish:/,/bx/p' | grep -v '@'
publish:
	movs	r2, #1
	ldr	r3, .L3
	strd	r0, r0, [r3]
	str	r2, [r3, #8]
	bx	lr
```

`strd` ("store double") writes to both places with one instruction, and only after that comes the `str` for `ready`. So the write to `place[1]` has moved in front of the flag, although it stands behind it in the program. The compiler may do that: only the order of the *volatile* accesses among each other is fixed. In the same way, the write to `place[0]` could move behind the flag. Then the interrupt would take old data, although `ready` is 1.

And if two parts of a program run at the same time, as *threads*, there is even more: large processors rearrange accesses themselves. `volatile` has no influence on this. What helps there is the subject of [Threads](13-11-threads.md) and the chapters after it.

::: bug-story Thirteen compilers
In 2008, Eric Eide and John Regehr from the University of Utah wanted to know whether compilers really keep the promise of `volatile`. They used a program that generates random C programs, with many volatile variables. Then they counted how often each of these variables was read and written while the program ran. With and without optimisation, the numbers had to be the same, because each access has to happen.

They examined thirteen compilers, among them nine versions of GCC. For some of them, they read the machine code by hand instead. The result: *each* of the thirteen translated some accesses wrongly. Some were missing, and others were too many.

So the authors looked for a way to protect oneself. They put each volatile access into a small function of its own that the compiler could not look into. Then it does not see that it could save something, and leaves the call alone. With this, 96 percent of the programs that had been translated wrongly became right. And the makers of the compilers repaired some of the mistakes that had been found.

Two things remain. If something depends on an access, look at the machine code. And random programs, as in [Coverage and fuzzing](12-06-coverage-and-fuzzing.md), are among the best tests that exist, for compilers as well.
:::

## Where it does harm [Core]

If `volatile` is needed so often in firmware, why not simply write it everywhere? Because each access to such a variable really goes to memory, even if the processor has the value already. In a loop that runs a million times, this costs much time. And worse: it hides mistakes. If a program only works with `volatile`, although none of the three cases from above is involved, there is probably undefined behaviour somewhere else.

```flow alt="Does hardware, an interrupt or a signal handler access this variable? Yes: volatile, and think about n++ and the order. No: do several threads access it? Yes: a mutex or atomics, not volatile. No: is it a local variable that must survive a longjmp? Yes: volatile. No: leave it out."
Does hardware, an interrupt or a signal handler access it, too? -yes-> `volatile`, and think about `n++` and the order [good]
Does hardware, an interrupt or a signal handler access it, too? -no-> Do several *threads* access it?
Do several *threads* access it? -yes-> A mutex or atomics. Not `volatile`! [bad]
Do several *threads* access it? -no-> Must it survive a `longjmp`?
Must it survive a `longjmp`? -yes-> `volatile` [good]
Must it survive a `longjmp`? -no-> Leave it out
```

::: tip Copy once, then calculate
If you need a volatile value several times, copy it into a local variable first:

```c part
uint32_t now = ticks;           /* exactly one access */

if (now >= 100 && now < 200) {
    /* ... */
}
```

This is faster. And above all, it is right: with `ticks` at both places, the two halves of the condition could see two *different* times.
:::

::: in-firmware Reading can change something
With some registers, reading alone has an effect. A typical status register says "a character has arrived", and is reset by being read. Or a data register delivers the *next* character with each read. There, one superfluous access is just as bad as one that is missing.

So in a driver, each access counts. Write each one deliberately, on a line of its own, and read the value into a variable. Also be careful in the debugger: if it shows such a register in a window, it reads it, too, and your program then misses a character.
:::

## Mistakes everyone makes [Core]

::: mistake The volatile is lost on the way
```c file=lost.c broken
#include <stdint.h>
#include <stdio.h>

static volatile uint32_t level = 5;

static uint32_t twice(uint32_t *p)
{
    return *p + *p;
}

int main(void)
{
    printf("%u\n", (unsigned int)twice(&level));
    return 0;
}
```

```output for=lost.c tool=compiler
lost.c: In function ‘main’:
lost.c:13:40: warning: passing argument 1 of ‘twice’ discards ‘volatile’ qualifier from pointer target type [-Wdiscarded-qualifiers]
   13 |     printf("%u\n", (unsigned int)twice(&level));
      |                                        ^~~~~~
lost.c:6:33: note: expected ‘uint32_t *’ {aka ‘unsigned int *’} but argument is of type ‘volatile uint32_t *’ {aka ‘volatile unsigned int *’}
    6 | static uint32_t twice(uint32_t *p)
      |                       ~~~~~~~~~~^
```

**What you see:** a warning, "discards 'volatile' qualifier". Many people then write a cast, `(uint32_t *)&level`, and the warning is gone.

**Why:** in `twice`, the compiler knows nothing about `volatile`. It may read only once, and double the value. If `level` is a register that changes, the result is a different one. Accessing a volatile variable through an ordinary pointer is undefined behaviour.

**Fixed:** the parameter becomes `const volatile uint32_t *p`.

**How to avoid it:** the same rule as with `const`: never cast it away.
:::

::: mistake A waiting loop with volatile
```c part
for (volatile int i = 0; i < 100000; i++) {
}
```

A display needs a short pause after it has been switched on. Without `volatile`, the compiler removes such an empty loop.

**What you see:** now the program waits, and everything seems fine. Then the device gets a chip that is four times faster. It waits for only a quarter of the time, and the display remains dark.

**Why:** `volatile` guarantees the *accesses*, and not the *time*.

**How to avoid it:** use a timer, on the PC `nanosleep`. For very short times on a chip, take the function of the manufacturer, which knows the clock speed.
:::

Some shorter ones:

- **`volatile` for a variable that two threads use.** This is undefined, with or without `volatile`.
- **Only the flag is volatile, but not the data.** For an interrupt on a small chip, make both volatile, or use a barrier (see the section "The barrier for the compiler").
- **`volatile struct uart *u` and also `volatile` at each member.** Once is enough. Most manufacturers write it at the members.
- **`memcpy` from a volatile area.** Its parameters are not volatile, so the promise is lost. Copy in a loop of your own.

::: wondering
**Does `volatile` have something to do with "volatile memory", the kind that loses its content without power?** No. It is the same English word for something that does not last, but these are two different things.

**In Java, `volatile` helps with threads. Why not in C?** The word has another meaning there. In Java, such an access also fixes the order of all others. In C, `_Atomic` does this.

**Does it switch off optimising for the whole function?** No, only for the accesses to this variable. Everything around it is still optimised.
:::

## The barrier for the compiler [Deeper]

Sometimes the data is ordinary, and only the order at *one* place matters. For this, GCC knows an instruction that generates no machine code at all:

```c file=barrier.c part
#include <stdint.h>

#define COMPILER_BARRIER() __asm__ volatile ("" : : : "memory")

uint32_t place[2];
volatile int ready;

void publish(uint32_t x)
{
    place[0] = x;
    COMPILER_BARRIER();
    ready = 1;
    COMPILER_BARRIER();
    place[1] = x;
}
```

```console needs="arm-none-eabi-gcc"
$ arm-none-eabi-gcc -std=c17 -O2 -mcpu=cortex-m3 -mthumb -S -o - barrier.c | sed -n '/^publish:/,/bx/p' | grep -v '@' | grep str
	str	r0, [r3]
	str	r2, [r3, #8]
	str	r0, [r3, #4]
```

Now there are three `str`, in the order of the program. The line says to the compiler: "At this point, I have done something unknown with the whole memory." So before it, everything must be stored, and after it, everything must be loaded anew. For an interrupt on a small chip with *one* processor, this is enough. With several processors, one needs more. ([Inline assembly](13-16-inline-assembly.md) explains the form, and [Memory ordering](13-14-memory-ordering.md) the rest.)

The Linux kernel hardly uses `volatile` for variables. Instead, it makes the single *access* volatile, where it is needed, with macros such as `READ_ONCE(x)`. In the simplest form, this is `(*(const volatile int *)&(x))`. So one sees at each place that something special is happening.

## The exact rules [Expert]

- Accesses to volatile objects belong to the *observable behaviour* (5.1.2.3): they must take place strictly according to the rules of the abstract machine. What exactly counts as an access is implementation-defined.
- If an object *defined* as volatile is accessed through an lvalue without `volatile`, the behaviour is undefined (6.7.3).
- Whether an access happens in one single step depends on the size and the processor. A `volatile uint64_t` on a Cortex-M3 takes two. An interrupt can come between them.
- For a bit-field in a volatile structure, the compiler has to read and write a whole unit. How wide it is, the ABI says. For registers with side effects, this is a reason against bit-fields.
- An expression statement such as `*status;` reads the register in C, and throws the value away. This is a usual way of resetting one. Write `(void)*status;` to show that it is on purpose.

## Exercises [Core]

Save your answers in `my-work/13-07/`, and check them from there with
`python3 ../../tools/try.py 13-07 1`.

::: exercise 1 Predict, then read only once
Here, a function plays a register that is reset by reading. What does the program print?

```c file=ex1-start.c
#include <stdio.h>

enum { RECEIVED = 1, ERROR = 2 };

static unsigned int hardware = RECEIVED | ERROR;

/* Plays a status register: reading resets it to 0. */
static unsigned int read_status(void)
{
    unsigned int value = hardware;

    hardware = 0;
    return value;
}

int main(void)
{
    if ((read_status() & RECEIVED) != 0) {
        printf("received\n");
    }
    if ((read_status() & ERROR) != 0) {
        printf("error\n");
    }
    printf("done\n");
    return 0;
}
```

```output for=ex1-start.c predict
received
done
```

The error is lost. Repair `main` so that both bits are noticed, with *one* read. Save the program as `ex1.c`.

::: hint
Copy once, then ask.
:::

::: solution
```c file=ex1.c flags="-Wshadow -Wconversion"
#include <stdio.h>

enum { RECEIVED = 1, ERROR = 2 };

static unsigned int hardware = RECEIVED | ERROR;

/* Plays a status register: reading resets it to 0. */
static unsigned int read_status(void)
{
    unsigned int value = hardware;

    hardware = 0;
    return value;
}

int main(void)
{
    unsigned int status = read_status();

    if ((status & RECEIVED) != 0) {
        printf("received\n");
    }
    if ((status & ERROR) != 0) {
        printf("error\n");
    }
    printf("done\n");
    return 0;
}
```

```output for=ex1.c
received
error
done
```

With a real register, `*status` stands in place of the function call. There, one cannot see that reading has an effect. It is only in the data sheet.
:::
:::

::: exercise 2 Complete the driver
Complete two functions of a driver. Choose the right types of the parameters yourself, in place of the `void *`.

- `wait_for` waits until *all* bits of `mask` are set in the register `status`. It looks at most `tries` times, and exactly once per attempt. It returns `true` if it has seen them, and otherwise `false`.
- `read_block` reads the *same* data register `count` times, and stores the values one after the other in `out`. (With each read, the hardware delivers the next value. Our variable always delivers the same one.)

Save the program as `ex2.c`.

```c file=ex2-starter.c starter quiet
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

static bool wait_for(void *status, uint32_t mask, int tries)
{
    /* your code here */
    return false;
}

static void read_block(void *data, uint32_t *out, int count)
{
    /* your code here */
}

int main(void)
{
    static volatile uint32_t status = 0x6;
    static volatile uint32_t data = 42;
    uint32_t block[3] = {0};

    printf("%d\n", wait_for(&status, 0x2, 10));
    printf("%d\n", wait_for(&status, 0x6, 10));
    printf("%d\n", wait_for(&status, 0x9, 10));
    read_block(&data, block, 3);
    printf("%u %u %u\n", (unsigned int)block[0], (unsigned int)block[1],
           (unsigned int)block[2]);
    return 0;
}
```

It should print 1, 1, 0 and `42 42 42`, and translate without a warning.

::: hint
Both functions only *read* from the register, but the hardware changes it.
:::

::: hint
"All bits of the mask": `(value & mask) == mask`.
:::

::: solution
```c file=ex2.c flags="-Wshadow -Wconversion"
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

static bool wait_for(const volatile uint32_t *status, uint32_t mask, int tries)
{
    for (int i = 0; i < tries; i++) {
        if ((*status & mask) == mask) {
            return true;
        }
    }
    return false;
}

static void read_block(const volatile uint32_t *data, uint32_t *out, int count)
{
    for (int i = 0; i < count; i++) {
        out[i] = *data;
    }
}

int main(void)
{
    static volatile uint32_t status = 0x6;
    static volatile uint32_t data = 42;
    uint32_t block[3] = {0};

    printf("%d\n", wait_for(&status, 0x2, 10));
    printf("%d\n", wait_for(&status, 0x6, 10));
    printf("%d\n", wait_for(&status, 0x9, 10));
    read_block(&data, block, 3);
    printf("%u %u %u\n", (unsigned int)block[0], (unsigned int)block[1],
           (unsigned int)block[2]);
    return 0;
}
```

```output for=ex2.c
1
1
0
42 42 42
```

A loop that waits for hardware always needs an end. If the cable is pulled out, the program would hang otherwise. Without `volatile`, the compiler would read `*data` only once in `read_block`, and all three values would be the same one, with real hardware as well.
:::
:::

::: exercise 3 The lost letters
This driver receives a text. The functions `bus_read` and the array play the hardware: each read of `DATA` delivers the next letter, and 0 if there is none. The text that arrives consists of the eight letters `volatile`, but the program prints `oaie`. Repair `receive`, and leave the played hardware as it is. Save the program as `ex3.c`. It should print `volatile` and `9 reads`.

```c file=ex3-starter.c starter
#include <stdio.h>

enum { DATA = 4, SIZE = 20 };

static const char arriving[] = "volatile";
static int position = 0;
static int reads = 0;

/* Plays the hardware: each read of DATA delivers the next letter. */
static char bus_read(int address)
{
    if (address != DATA) {
        return 0;
    }
    reads++;
    return arriving[position] == '\0' ? '\0' : arriving[position++];
}

static void receive(char *out)
{
    int count = 0;

    while (bus_read(DATA) != '\0' && count < SIZE - 1) {
        out[count] = bus_read(DATA);
        count++;
    }
    out[count] = '\0';
}

int main(void)
{
    char text[SIZE] = "";

    receive(text);
    printf("%s\n", text);
    printf("%d reads\n", reads);
    return 0;
}
```

::: hint
How many times is `DATA` read in each round?
:::

::: solution
```c file=ex3.c flags="-Wshadow -Wconversion"
#include <stdio.h>

enum { DATA = 4, SIZE = 20 };

static const char arriving[] = "volatile";
static int position = 0;
static int reads = 0;

/* Plays the hardware: each read of DATA delivers the next letter. */
static char bus_read(int address)
{
    if (address != DATA) {
        return 0;
    }
    reads++;
    return arriving[position] == '\0' ? '\0' : arriving[position++];
}

static void receive(char *out)
{
    int count = 0;

    while (count < SIZE - 1) {
        char c = bus_read(DATA);

        if (c == '\0') {
            break;
        }
        out[count] = c;
        count++;
    }
    out[count] = '\0';
}

int main(void)
{
    char text[SIZE] = "";

    receive(text);
    printf("%s\n", text);
    printf("%d reads\n", reads);
    return 0;
}
```

```output for=ex3.c
volatile
9 reads
```

This mistake is frequent in real drivers, because `while (*data != 0) { *out++ = *data; }` looks so harmless. And notice the order in the solution: first ask whether there is still room, and only then read. Otherwise, the last letter would be taken from the hardware, and thrown away.
:::
:::

::: exercise 4 From an empty file
A chip with 32 bits counts the time in 64 bits. A program can only read the upper and the lower half separately, one after the other. In between, the clock goes on. If the lower half overflows just then, the result is wrong by more than four thousand million.

Write `ex4.c`. It plays this clock, and reads it correctly:

- A variable `now` of the type `uint64_t` is the clock. `static uint32_t read_high(void)` and `static uint32_t read_low(void)` return the upper or lower half, and *after that*, the clock goes on by 1.
- `static uint64_t read_time(void)` reads the upper half, then the lower half, and then the upper half again. As long as the upper half has changed, it goes on with the new one: it reads the lower half and the upper half once more. In the end, it puts the two halves together.
- The program reads start values from the standard input, in hexadecimal, until the end of the input. For each one, it sets the clock, calls `read_time` once, and prints the result with 16 hexadecimal digits.

| Input | Output |
|---|---|
| `5` | `0000000000000006` |
| `ffffffff` | `0000000100000002` |

::: hint
Second line: the clock begins at `ffffffff`. Upper half: 0. Then the lower half: already 0 again. Upper half: 1. So it has changed. Now the lower half: 2. Upper half: still 1.
:::

::: hint
`scanf("%" SCNx64, &now)` reads a `uint64_t` in hexadecimal, and `printf("%016" PRIx64 "\n", time)` prints one. Both names are in `<inttypes.h>`.
:::

::: solution
```c file=ex4.c flags="-Wshadow -Wconversion" input="5\nffffffff\nfffffffe\n1fffffffd\n"
#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>

static uint64_t now = 0;                /* plays the clock */

static uint32_t read_high(void)
{
    uint32_t half = (uint32_t)(now >> 32);

    now++;
    return half;
}

static uint32_t read_low(void)
{
    uint32_t half = (uint32_t)now;

    now++;
    return half;
}

static uint64_t read_time(void)
{
    uint32_t high = 0;
    uint32_t low = 0;
    uint32_t again = read_high();

    do {
        high = again;
        low = read_low();
        again = read_high();
    } while (high != again);
    return (uint64_t)high << 32 | low;
}

int main(void)
{
    while (scanf("%" SCNx64, &now) == 1) {
        printf("%016" PRIx64 "\n", read_time());
    }
    return 0;
}
```

```output for=ex4.c
5
0000000000000006
ffffffff
0000000100000002
fffffffe
0000000100000001
1fffffffd
00000001fffffffe
```

Exactly this loop stands in the drivers of many chips. `volatile` would guarantee that all accesses take place, and in the right order. That the two halves fit together, it cannot guarantee.
:::
:::

::: challenge 5 What remains?
Write `ex5.c`, a small optimiser for accesses to memory. The input consists of these lines:

| Line | Means |
|---|---|
| `volatile x` | the variable `x` is volatile. (All others are ordinary.) |
| `read x` | the program reads `x` |
| `write x` | the program writes `x` |
| `call` | a function in another file is called. It could read and change every variable. |

The program prints the lines of all accesses that *remain* in the machine code, with their numbers. The first line of the input has the number 1. The rules are:

- An access to a volatile variable always remains.
- A `read` of an ordinary variable falls away if its value is already known, from a `read` or `write` since the last `call`.
- A `write` to an ordinary variable falls away if there is a later `write` to the same variable, without a `call` in between.
- `call` always remains. After it, no value is known any more.

```
volatile s
write a
write a
read a
write s
write s
call
read a
read a
```

gives

```
3: write a
5: write s
6: write s
7: call
8: read a
```

Variables have one small letter, and there are at most 200 lines.

::: hint
A `write` can only be judged later. So first remember all lines, with a mark "remains", and print at the end.
:::

::: hint
Remember two things for each letter: is its value known, and in which line was the last `write` that can still fall away?
:::

::: solution
```c file=ex5.c flags="-Wshadow -Wconversion" input="volatile s\nwrite a\nwrite a\nread a\nwrite s\nwrite s\ncall\nread a\nread a\n"
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

enum { MAX_LINES = 200, LINE = 20, LETTERS = 26, NOWHERE = -1 };

struct line {
    char text[LINE];
    bool remains;
};

struct variable {
    bool is_volatile;
    bool known;                 /* its value is in a register */
    int pending;                /* a write that can still fall away */
};

static void forget_all(struct variable *variables)
{
    for (int i = 0; i < LETTERS; i++) {
        variables[i].known = false;
        variables[i].pending = NOWHERE;
    }
}

/* Decides about line number i, and perhaps again about an earlier write. */
static void look_at(struct line *lines, int i, struct variable *variables)
{
    char what[LINE] = "";
    char name = 'a';

    if (strcmp(lines[i].text, "call") == 0) {
        lines[i].remains = true;
        forget_all(variables);
        return;
    }
    if (sscanf(lines[i].text, "%19s %c", what, &name) != 2
        || name < 'a' || name > 'z') {
        return;
    }

    struct variable *v = &variables[name - 'a'];

    if (strcmp(what, "volatile") == 0) {
        v->is_volatile = true;
    } else if (v->is_volatile) {
        lines[i].remains = true;
    } else if (strcmp(what, "read") == 0) {
        lines[i].remains = !v->known;
        v->known = true;
    } else {
        if (v->pending != NOWHERE) {
            lines[v->pending].remains = false;
        }
        lines[i].remains = true;
        v->pending = i;
        v->known = true;
    }
}

int main(void)
{
    static struct line lines[MAX_LINES];
    struct variable variables[LETTERS] = {{false, false, NOWHERE}};
    int count = 0;

    forget_all(variables);
    while (count < MAX_LINES && fgets(lines[count].text, LINE, stdin) != NULL) {
        lines[count].text[strcspn(lines[count].text, "\n")] = '\0';
        look_at(lines, count, variables);
        count++;
    }
    for (int i = 0; i < count; i++) {
        if (lines[i].remains) {
            printf("%d: %s\n", i + 1, lines[i].text);
        }
    }
    return 0;
}
```

```output for=ex5.c
volatile s
write a
write a
read a
write s
write s
call
read a
read a
3: write a
5: write s
6: write s
7: call
8: read a
```

```output for=ex5.c input="read a\nwrite a\nread a\nwrite b\ncall\nwrite b\nwrite b\n"
read a
write a
read a
write b
call
write b
write b
1: read a
2: write a
4: write b
5: call
7: write b
```

A real optimiser may do even more: it could leave out the write to a local variable at the end completely, because nobody will ever read it. Ours is careful: it assumes that somebody could.
:::
:::

## Quiz [Core]

```quiz
Q: What does `volatile` guarantee?
- [ ] that an access happens in one single step :: This is what atomics are for.
- [x] that each access in the source text also takes place in the machine code, in the same order among the volatile ones :: Yes. This, and no more.
- [ ] that other threads see the value at once :: C promises nothing of the kind.
why: Exactly these accesses, exactly in this order.

Q: What does `const volatile uint32_t *status` mean?
- [ ] a contradiction that the compiler refuses :: Both words may stand together.
- [x] the program may only read the place, and the hardware may change it :: Yes. This is typical of a status register.
- [ ] the pointer must not be changed :: For that, `const` would have to stand behind the `*`.
why: `const` is about you, and `volatile` about the others.

Q: Two threads count together with `volatile int n; n++;`. What is right?
- [ ] It works, because each access goes to memory :: Between loading and storing, the other thread can come in.
- [ ] It works on a computer with only one processor :: There, too, the system can switch between the threads at any moment.
- [x] It is undefined behaviour, and counts get lost :: Yes. One needs an atomic variable or a mutex.
why: `n++` consists of three steps, with or without `volatile`.

Q: A program only works if a normal local variable is made `volatile`. No hardware, no interrupt, no `longjmp`. What does this mean?
- [ ] The compiler has a mistake :: This is possible, but it is the last thing to suspect.
- [x] There is probably undefined behaviour somewhere, and `volatile` only hides it :: Yes. Look for it with the sanitizers.
- [ ] Then it belongs there :: You do not know why it helps. So you cannot know when it will stop helping.
why: A repair that nobody can explain is no repair.

Q: `if (*status & 1) a(); if (*status & 2) b();` with a register that is reset by reading. What happens?
- [x] `b` is missed if both bits were set :: Yes. The first read has reset the register.
- [ ] Both are called, because `volatile` protects the value :: It guarantees two reads, and the second one gives 0.
- [ ] The compiler joins the two reads :: With `volatile`, it must not do that.
why: Read once into a variable, and then test.
```

## Summary [Core]

::: summary
- `volatile` means: somebody else is looking. Each access takes place, and in this order among the volatile ones.
- It is needed for registers of the hardware, for flags from interrupts and signals, and with `longjmp`.
- `const volatile`: I may only read, others may write.
- It does not keep the steps of `n++` together, does not order ordinary variables, and does not help with threads.
- Each access counts. Copy the value once, and then calculate with the copy.
- If it helps, and you do not know why, there is a mistake somewhere else.

| To do this | Write this |
|---|---|
| a register at an address | `(*(volatile uint32_t *)0x40004400)` |
| pointer to a status register | `const volatile uint32_t *status` |
| a flag from a signal handler | `static volatile sig_atomic_t stop;` |
| read once | `uint32_t now = ticks;` |
| wait with an end | `for (int i = 0; i < tries; i++) if (*status & bit) ...` |
| fix the order for the compiler | `__asm__ volatile ("" : : : "memory");` |
:::

`volatile` takes away freedom from the compiler. The next chapter does the opposite: with `restrict`, you promise it something, so that it may do more. And you learn at last what `inline` really means.
