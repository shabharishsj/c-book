# Watching task stacks

In a device, a task with the name `control` keeps the last 50 temperatures in a list. A second task, the logger, prints a line now and then. The two have nothing to do with each other. This is what the device says about its newest value, before the logger has run and after it:

```text
newest value 215
##########
newest value 589505315
```

215 means 21.5 degrees. And 589505315? In decimal, this number says nothing. In hexadecimal, it is `0x23232323`, four times the same byte, and `0x23` is the character `#`. This is what the logger has printed. Its text stands in the middle of the list of temperatures.

In the logger, there is no pointer that could be wrong, and no index that is too large. It only has a local array:

```c
char line[600];
```

The array is used correctly. But the task was created with a stack of 128 words, and this is 512 bytes. So the array did not fit onto the stack. Nobody has checked this. The compiler does not know how large the stack is, and FreeRTOS does not know how large the array is.

This is the most dangerous mistake with tasks, because it destroys *other* things. In this chapter, you learn to notice it at once, and to find the right size, so that it does not happen in the first place.

::: goals
- Explain what lies behind the end of a task's stack
- Let FreeRTOS check for full stacks, and know what this check overlooks
- Measure how much of a stack was used
- Calculate the depth of a chain of calls with the numbers of the compiler
- Choose a size, with a reserve that you can justify
:::

## Behind the end of the stack [Core]

Here is the program:

```c file=placement.ld hidden part
/* As small.ld from chapter 16-09, plus .ramfunc and the two names for the flash. */
MEMORY
{
    flash (rx)  : ORIGIN = 0x00000000, LENGTH = 64K
    ram   (rwx) : ORIGIN = 0x20000000, LENGTH = 20K
}
ENTRY(reset)
flash_begin = ORIGIN(flash);
flash_end = ORIGIN(flash) + LENGTH(flash);
SECTIONS
{
    .text : { KEEP(*(.vectors)) *(.text*) *(.rodata*) . = ALIGN(4); } > flash
    .data :
    {
        data_begin = .;
        *(.data*)
        . = ALIGN(4);
        *(.ramfunc*)
        . = ALIGN(4);
        data_end = .;
    } > ram AT > flash
    data_source = LOADADDR(.data);
    .bss (NOLOAD) : { bss_begin = .; *(.bss*) *(COMMON) . = ALIGN(4); bss_end = .; } > ram
    stack_top = ORIGIN(ram) + LENGTH(ram);
}
```

```c file=startup.c hidden part
#include <stdint.h>

/* Places from the linker script. Only their addresses are interesting. */
extern uint32_t stack_top;
extern uint32_t data_source;                    /* in the flash */
extern uint32_t data_begin;
extern uint32_t data_end;
extern uint32_t bss_begin;
extern uint32_t bss_end;

int main(void);
void stop(void);

/* The first function of all. */
void reset(void)
{
    const uint32_t *from = &data_source;

    for (uint32_t *to = &data_begin; to < &data_end; to++) {
        *to = *from;
        from++;
    }
    for (uint32_t *to = &bss_begin; to < &bss_end; to++) {
        *to = 0;
    }
    main();
    stop();                                     /* only for our experiments */
    for (;;) {
        /* main must not return. If it does, stay here. */
    }
}

/* For everything for which the program has no function of its own. */
void unexpected(void)
{
    for (;;) {
        /* stay here, so that the debugger can find us */
    }
}

/* weak: if the program defines a function with this name, it wins. */
__attribute__((weak, alias("unexpected"))) void nmi(void);
__attribute__((weak, alias("unexpected"))) void fault(void);
__attribute__((weak, alias("unexpected"))) void svc(void);
__attribute__((weak, alias("unexpected"))) void pendsv(void);
__attribute__((weak, alias("unexpected"))) void systick(void);

/* The peripherals of our board, in the order of its manual. */
__attribute__((weak, alias("unexpected"))) void uart0_receive(void);
__attribute__((weak, alias("unexpected"))) void uart0_send(void);
__attribute__((weak, alias("unexpected"))) void timer0(void);
__attribute__((weak, alias("unexpected"))) void timer1(void);
__attribute__((weak, alias("unexpected"))) void dualtimer(void);

typedef void (*handler)(void);

__attribute__((section(".vectors"), used))
static const union {
    const void *stack;
    handler function;
} vectors[16 + 32] = {
    [0] = {.stack = &stack_top},
    [1] = {.function = reset},
    [2] = {.function = nmi},
    [3] = {.function = fault},                  /* HardFault */
    [4] = {.function = fault},                  /* memory protection */
    [5] = {.function = fault},                  /* bus */
    [6] = {.function = fault},                  /* invalid instruction */
    [11] = {.function = svc},
    [14] = {.function = pendsv},
    [15] = {.function = systick},
    [16 + 0] = {.function = uart0_receive},
    [16 + 1] = {.function = uart0_send},
    [16 + 8] = {.function = timer0},
    [16 + 9] = {.function = timer1},
    [16 + 10] = {.function = dualtimer}
};
```

```c file=say.h hidden
#ifndef SAY_H
#define SAY_H

#include <stdint.h>

void say(const char *text);
void say_hex(const char *name, uint32_t value);         /* name 0x0000002a */
void say_number(const char *name, uint32_t value);      /* name 42 */

/* Ends the program, and QEMU with it. Only for trying things out. */
void stop(void);

#endif
```

```c file=say.c hidden part
#include "say.h"

#define UART_DATA (*(volatile uint32_t *)0x40004000)
#define UART_STATE (*(volatile uint32_t *)0x40004004)
#define UART_CONTROL (*(volatile uint32_t *)0x40004008)
#define UART_DIVIDER (*(volatile uint32_t *)0x40004010)

enum { SENDER_FULL = 1u << 0, SENDER_ON = 1u << 0 };

void say(const char *text)
{
    UART_DIVIDER = 217;                 /* 25 MHz / 115200 */
    UART_CONTROL = SENDER_ON;
    for (; *text != '\0'; text++) {
        while (UART_STATE & SENDER_FULL) {
            /* wait until there is room */
        }
        UART_DATA = (unsigned char)*text;
    }
}

void say_hex(const char *name, uint32_t value)
{
    char text[] = " 0x00000000\n";

    for (int i = 0; i < 8; i++) {
        text[10 - i] = "0123456789abcdef"[value & 15];
        value >>= 4;
    }
    say(name);
    say(text);
}

void say_number(const char *name, uint32_t value)
{
    char text[13];
    int place = 11;

    text[11] = '\n';
    text[12] = '\0';
    do {
        place--;
        text[place] = (char)('0' + value % 10);
        value /= 10;
    } while (value > 0);
    say(name);
    say(" ");
    say(text + place);
}

/* Semihosting: asks the debugger, here QEMU, to end the program. */
void stop(void)
{
    register int operation __asm__("r0") = 0x18;
    register int reason __asm__("r1") = 0x20026;

    __asm__ volatile ("bkpt 0xAB" : "+r" (operation) : "r" (reason) : "memory");
    for (;;) {
        /* without a debugger, we stay here */
    }
}

/* The core comes here after a fault. See startup.c. */
void fault(void)
{
    uint32_t reason = *(volatile uint32_t *)0xE000ED28;

    say("fault");
    if (reason & 1u << 15) {
        say_hex(" at", *(volatile uint32_t *)0xE000ED38);
    } else {
        say_hex(", reason", reason);
    }
    stop();
}
```

```c file=FreeRTOSConfig.h hidden
#ifndef FREERTOS_CONFIG_H
#define FREERTOS_CONFIG_H

/* The chip */
#define configCPU_CLOCK_HZ                      25000000
#define configTICK_RATE_HZ                      1000        /* one tick is 1 ms */
#define configTICK_TYPE_WIDTH_IN_BITS           TICK_TYPE_WIDTH_32_BITS
#define configKERNEL_INTERRUPT_PRIORITY         255
#define configMAX_SYSCALL_INTERRUPT_PRIORITY    64

/* The scheduler */
#define configUSE_PREEMPTION                    1
#define configUSE_TIME_SLICING                  1
#define configMAX_PRIORITIES                    5           /* 0 to 4 */
#define configMAX_TASK_NAME_LEN                 12
#define configUSE_IDLE_HOOK                     0
#define configUSE_TICK_HOOK                     0
#define configUSE_TIMERS                        1
#define configTIMER_TASK_PRIORITY               4
#define configTIMER_TASK_STACK_DEPTH            128
#define configTIMER_QUEUE_LENGTH                8
#define configUSE_EVENT_GROUPS                  1
#define configUSE_MUTEXES                       1
#define configUSE_RECURSIVE_MUTEXES             1
#define configUSE_COUNTING_SEMAPHORES           1

/* Memory */
#define configMINIMAL_STACK_SIZE                128         /* words, not bytes */
#define configTOTAL_HEAP_SIZE                   8192        /* bytes */
#define configSUPPORT_DYNAMIC_ALLOCATION        1
#define configSUPPORT_STATIC_ALLOCATION         0

/* Which functions are wanted */
#define INCLUDE_vTaskDelay                      1
#define INCLUDE_xTaskDelayUntil                 1
#define INCLUDE_vTaskSuspend                    1
#define INCLUDE_eTaskGetState                   1
#define INCLUDE_uxTaskPriorityGet               1
#define INCLUDE_vTaskDelete                     1
#define INCLUDE_uxTaskGetStackHighWaterMark     1

/* 0: do not look for full stacks. 1: compare the stack pointer. 2: also look
   at the last 16 bytes. The command line may choose. */
#ifndef configCHECK_FOR_STACK_OVERFLOW
#define configCHECK_FOR_STACK_OVERFLOW          2
#endif

/* If FreeRTOS finds something wrong, it calls this. */
void rtos_failed(const char *file, int line);
#define configASSERT(x) do { if (!(x)) { rtos_failed(__FILE__, __LINE__); } } while (0)

/* The names in our startup.c */
#define vPortSVCHandler     svc
#define xPortPendSVHandler  pendsv
#define xPortSysTickHandler systick

#endif
```

```c file=rtos.c hidden part
#include <string.h>

#include "FreeRTOS.h"
#include "say.h"
#include "task.h"

void rtos_failed(const char *file, int line)
{
    const char *slash = strrchr(file, '/');     /* only the name, without the folders */

    say("FreeRTOS complains: ");
    say(slash == NULL ? file : slash + 1);
    say_number(" line", (uint32_t)line);
    stop();
}

/* FreeRTOS calls this if the stack of a task was not large enough. */
void vApplicationStackOverflowHook(TaskHandle_t task, char *name);
void vApplicationStackOverflowHook(TaskHandle_t task, char *name)
{
    (void)task;
    say("stack too small: ");
    say(name);
    say("\n");
    stop();
}
```

```c file=build.sh hidden part
set -e
KERNEL=${FREERTOS:-../../FreeRTOS-LTS/FreeRTOS/FreeRTOS-Kernel}
PORT=$KERNEL/portable/GCC/ARM_CM3
name=$1
shift
arm-none-eabi-gcc -std=gnu17 -mcpu=cortex-m3 -mthumb -Os -g -Wall -Wextra \
    -ffunction-sections -fdata-sections -Wl,--gc-sections \
    -nostartfiles --specs=nano.specs --specs=nosys.specs -T placement.ld \
    -I. -isystem "$KERNEL/include" -isystem "$PORT" \
    $name.c startup.c say.c rtos.c "$@" \
    "$KERNEL/tasks.c" "$KERNEL/queue.c" "$KERNEL/list.c" "$KERNEL/timers.c" \
    "$KERNEL/event_groups.c" "$PORT/port.c" "$KERNEL/portable/MemMang/heap_4.c" \
    -o $name.elf
```

```c file=victim.c part
#include <string.h>

#include "FreeRTOS.h"
#include "say.h"
#include "task.h"

enum { VALUES = 50 };

static uint32_t *history;                       /* the last temperatures, on the heap */

/* BROKEN - do not copy: 600 bytes on a stack that has 512. */
static void run_logger(void *context)
{
    char line[600];

    (void)context;
    memset(line, '#', sizeof line);
    line[10] = '\n';
    line[11] = '\0';
    say(line);
    vTaskDelay(portMAX_DELAY);
}

static void run_control(void *context)
{
    (void)context;
    say_number("newest value", history[VALUES - 1]);
    vTaskDelay(10);
    say_number("newest value", history[VALUES - 1]);
    stop();
}

int main(void)
{
    history = pvPortMalloc(VALUES * sizeof *history);
    if (history == NULL || xTaskCreate(run_logger, "logger", 128, NULL, 1, NULL) != pdPASS
        || xTaskCreate(run_control, "control", 128, NULL, 2, NULL) != pdPASS) {
        say("not enough memory\n");
        return 1;
    }
    for (int i = 0; i < VALUES; i++) {
        history[i] = 215;
    }
    vTaskStartScheduler();
    return 1;
}
```

(`pvPortMalloc` is the `malloc` of FreeRTOS.) `main` first takes 200 bytes for the list from the heap, and then `xTaskCreate` takes the stack of the logger. The heap hands out its memory from low addresses to high ones. So the list lies directly *below* the stack:

```layers alt="A part of the heap, from high to low addresses: the stack of the logger, 512 bytes, which grows downwards. Directly below it, the list with the temperatures. The array of 600 bytes begins at the top of the stack and reaches into the list."
Stack of the logger, 512 bytes | begins at the top and grows downwards
End of the stack | here, the room is over, but nothing stops the program
List of temperatures, 200 bytes | the newest value stands at its upper end, so it is hit first
```

A stack grows downwards. So a function that needs 600 bytes moves the stack pointer down by 600. But the stack has only 512. The lowest part of the array, with `line[0]`, lies in the list of the temperatures, and the highest part with `line[599]` near the top of the stack. When the logger fills the array with `#`, it writes into its stack *and* into the temperatures.

On a PC, there is a forbidden page behind the stack, and the program would crash at once. A microcontroller has nothing of the kind, unless you set up the [MPU](18-14-mpu-and-risc-v.md) for it. In the best case, a neighbour is destroyed that everybody notices. In the worst case, it is something that is used once a week.

::: mental-model The coat racks in the cloakroom
Each task gets a piece of a long coat rack, 128 hooks wide. Between two pieces, there is no wall, only a small sign. If somebody brings 150 coats, the last 22 hang on the hooks of the neighbour, over the coats that are already there.

The person with the 150 coats does not notice anything: all of their coats are hanging. The neighbour finds a strange coat, much later.

**Where this breaks down:** a cloakroom attendant would see that the rack is full. The processor just takes the next address.
:::

## Let FreeRTOS look [Core]

FreeRTOS can check each stack whenever it takes the processor away from a task. This is switched on in `FreeRTOSConfig.h`:

```c
#define configCHECK_FOR_STACK_OVERFLOW 2
```

And you have to provide a function that it calls if something is wrong. (A *hook*, see [First FreeRTOS program](19-03-first-freertos-program.md).) Ours is in `rtos.c`:

```c
void vApplicationStackOverflowHook(TaskHandle_t task, char *name)
{
    (void)task;
    say("stack too small: ");
    say(name);
    say("\n");
    stop();
}
```

Here is the same program twice, without and with the check:

```console needs="qemu-system-arm FreeRTOS" timeout=60 setup="board() { timeout 20 qemu-system-arm -M mps2-an385 -display none -monitor none -serial stdio -semihosting -icount shift=5 $@; }"
$ bash build.sh victim -DconfigCHECK_FOR_STACK_OVERFLOW=0
$ board -kernel victim.elf
newest value 215
##########
newest value 589505315
$ bash build.sh victim -DconfigCHECK_FOR_STACK_OVERFLOW=2
$ board -kernel victim.elf
newest value 215
##########
stack too small: logger
```

(`-D` sets the value for this one build, as you know. Without it, our configuration uses 2.)

With the check, the logger can still print its line. But as soon as it sleeps and the scheduler wants to change to another task, the check finds the damage. The device stops, and says which task it was. You do not have to search for days any more.

How does it work? There are two methods:

| Value | What is checked | What it overlooks |
|---|---|---|
| 1 | is the stack pointer outside the stack *now*? | a function that needed too much and has already returned |
| 2 | in addition: are the last 16 bytes of the stack still untouched? | a large array that jumps over these 16 bytes and leaves them as they were |

The second method uses a trick that you know from [The stack up close](07-05-the-stack-up-close.md). When a task is created, FreeRTOS fills its whole stack with the byte `0xA5`. Nobody uses exactly this pattern by chance. If one of the last 16 bytes no longer contains it, somebody was there.

But the check comes *too late*. When it finds something, the neighbour has already been destroyed. So the hook must not simply go on. It should bring the device into a safe state, note the name of the task as in [Decoding a HardFault](18-13-decoding-a-hardfault.md), and restart. In the hook, use as few functions as possible: nobody knows what else is broken. (Ours only prints and stops, because we are in an experiment.)

::: fun-fact The bird in the mine
Such a pattern at the end of a stack is often called a *canary*. In coal mines, there was a gas that one can neither see nor smell, carbon monoxide. Around 1900, the scientist John Scott Haldane suggested taking small birds along. A canary breathes much faster than a human, and so it feels the gas much earlier. If the bird fell from its perch, the miners knew that they had to leave at once. In Britain, canaries were used in this way until the 1980s. Many miners took good care of them, and there were even cages with a small bottle of oxygen, so that the bird could be saved.

In 1998, a group around Crispin Cowan used the name for a value on the stack that shows whether something has been overwritten. The option `-fstack-protector` of GCC still works in this way today.
:::

## How much is really used? [Core]

The pattern is good for one more thing. If one looks from the lower end of the stack until the first byte that is *not* `0xA5`, one knows how much was never used. This is what `uxTaskGetStackHighWaterMark` does:

```c file=marks.c part
#include <string.h>

#include "FreeRTOS.h"
#include "say.h"
#include "task.h"

enum { STACK_WORDS = 128 };

/* Works with so many bytes on the stack. */
static __attribute__((noinline)) char use(uint32_t bytes)
{
    volatile char buffer[bytes];                /* only for this test */

    for (uint32_t i = 0; i < bytes; i++) {
        buffer[i] = 1;
    }
    return buffer[0];
}

static void run_worker(void *context)
{
    const uint32_t *bytes = context;

    for (;;) {
        (void)use(*bytes);
        vTaskDelay(pdMS_TO_TICKS(10));
    }
}

static TaskHandle_t workers[3];

static void run_report(void *context)
{
    (void)context;
    vTaskDelay(pdMS_TO_TICKS(100));
    for (int i = 0; i < 3; i++) {
        uint32_t left = uxTaskGetStackHighWaterMark(workers[i]);

        say(pcTaskGetName(workers[i]));
        say_number(": words never used", left);
    }
    stop();
}

int main(void)
{
    static const uint32_t bytes[3] = {8, 100, 300};
    static const char *const names[3] = {"small", "middle", "large"};
    BaseType_t ok = xTaskCreate(run_report, "report", STACK_WORDS, NULL, 1, NULL);

    for (int i = 0; i < 3 && ok == pdPASS; i++) {
        ok = xTaskCreate(run_worker, names[i], STACK_WORDS, (void *)&bytes[i], 2, &workers[i]);
    }
    if (ok != pdPASS) {
        say("not enough memory\n");
        return 1;
    }
    vTaskStartScheduler();
    return 1;
}
```

```console needs="qemu-system-arm FreeRTOS" timeout=60 setup="board() { timeout 20 qemu-system-arm -M mps2-an385 -display none -monitor none -serial stdio -semihosting -icount shift=5 $@; }"
$ bash build.sh marks
$ board -kernel marks.elf
small: words never used 106
middle: words never used 96
large: words never used 46
```

(In `FreeRTOSConfig.h`, `INCLUDE_uxTaskGetStackHighWaterMark` must be 1. The array in `use` gets its length only while the program is running. This is a variable-length array, which you should not use in a real task, because nobody can calculate it. Here, it helps us to play three different tasks with one function.)

Each stack has 128 words. The task `large` has never used 46 of them, so at some moment, 82 were in use. `small` has used 22. The name "high water mark" comes from rivers: after a flood, a line on the wall of a house shows how high the water was.

Note that the function returns *words*, and that it returns what is *left*. A small number is bad. 0 means that the stack was full, and probably more than full.

### What the measurement does not show

The mark shows only what has happened up to now. Perhaps the task has not yet gone the way with the error message, which needs a large buffer. And there is a second point, which is easily overlooked.

This task calls a function, which calls another one, which calls another one. How much stack does it need? With `-fstack-usage`, GCC writes the size of each stack frame into files with the ending `.su`, one for each source file. For `chain.c`, it is `chain.elf-chain.su` here. (`noinline` tells the compiler to keep a function as a function of its own, and not to copy its instructions into the caller. `uxTaskGetStackHighWaterMark(NULL)` means: for the task that is asking.)

```c file=chain.c part
#include <stdint.h>
#include <string.h>

#include "FreeRTOS.h"
#include "say.h"
#include "task.h"

static uint32_t checksum(const char *text)
{
    uint32_t sum = 0;

    for (; *text != '\0'; text++) {
        sum += (unsigned char)*text;
    }
    return sum;
}

__attribute__((noinline)) static void send(const char *text)
{
    char frame[80];

    strcpy(frame, "<");
    strcat(frame, text);
    strcat(frame, ">");
    say(frame);
    say_number(" sum", checksum(frame));
}

__attribute__((noinline)) static void report(uint32_t value)
{
    char text[40];

    strcpy(text, value > 200 ? "warm" : "cold");
    send(text);
}

static void run_report(void *context)
{
    (void)context;
    report(215);
    say_number("words never used", uxTaskGetStackHighWaterMark(NULL));
    stop();
}

int main(void)
{
    if (xTaskCreate(run_report, "report", 128, NULL, 1, NULL) != pdPASS) {
        say("not enough memory\n");
        return 1;
    }
    vTaskStartScheduler();
    return 1;
}
```

```console needs="qemu-system-arm FreeRTOS" timeout=60 setup="board() { timeout 20 qemu-system-arm -M mps2-an385 -display none -monitor none -serial stdio -semihosting -icount shift=5 $@; }"
$ bash build.sh chain -fstack-usage
$ cut -f 2,1 chain.elf-chain.su
chain.c:18:39:send	88
chain.c:29:39:report.constprop	48
chain.c:37:13:run_report	8
chain.c:45:5:main	16
$ grep say_number chain.elf-say.su | cut -f 2,1
say.c:34:6:say_number	32
$ board -kernel chain.elf
<warm> sum 561
words never used 82
```

(`cut -f 2,1` shows only the first two columns of the file. The numbers at the front are the line and the column of the function. `report.constprop` is `report`: the compiler has made a special version for the only call. `checksum` is missing, because the compiler has copied it into `send`.)

Let us add up the deepest chain. Only functions that are open *at the same time* count. `send` calls `strcpy`, `strcat`, `say` and `say_number`, but one after the other. So we take only the one that needs the most, and this is `say_number`. (It calls `say` itself, but `say` needs 0 bytes.)

| Function | Bytes |
|---|---|
| `run_report` | 8 |
| `report` | 48 |
| `send` | 88 |
| `say_number` | 32 |
| **together** | **176, so 44 words** |

The measurement says: 82 of 128 words were never used, so 46 were used. This fits nearly exactly. (The two additional words are at the very top of the stack. FreeRTOS leaves them empty, so that the stack begins at an address that is divisible by 8.)

And now the point. When FreeRTOS takes the processor away from a task, it stores all registers on *its* stack: 16 words. If this happens just when the task is in `say_number`, 46 + 16 = 62 words are needed. In our run, there was no change of tasks at this moment. In a real device with many tasks and many interrupts, it will happen some day. So the measured value may be too small by up to 16 words, and nobody can see it.

So the calculation is:

**size = the most that is used + 16 words for the registers + reserve**

"The most that is used" is either the measured value (here 46) or the calculated deepest chain (here 44). If you have both, take the larger one.

::: under-the-hood Do interrupt handlers need room, too?
On a Cortex-M, nearly nothing. When an interrupt comes, the core puts 8 words onto the stack of the task. They are already contained in our 16. The handlers themselves run on the main stack, MSP, as you have seen in [Privilege and two stacks](18-08-privilege-and-two-stacks.md). So a deep handler does not make the task stacks larger. For this, the *main* stack must be large enough for all handlers that interrupt each other. FreeRTOS does not check it, because it belongs to your linker script.

On some other processors, handlers use the stack of the task that is just running. Then the deepest handler must be added to *each* task.

On chips with a unit for calculating with `float`, there are up to 34 words more for each task that uses it.
:::

## Choosing a size [Core]

In practice, one goes like this:

1. **Begin large.** During development, give each task much more than it needs, for example 256 or 512 words. Switch the check on (2).
2. **Let everything happen.** Go through all ways in the program, also the errors: pull out the sensor, fill the memory card, send nonsense over the serial port. The tests from Part 12 help here.
3. **Read the marks.** A small task or a command such as `tasks` prints them for all tasks.
4. **Calculate the deepest chain** with `-fstack-usage` for tasks where you are not sure.
5. **Set the size**: used words + 16 for the registers, and then a quarter to a half of this sum as a reserve. Round it up to a multiple of 8.
6. **Leave the check on**, also in the finished device. It costs a few instructions per change.

For our `chain.c`: 46 + 16 = 62, and with a quarter more 77.5. So 80 words are enough, in place of 128.

```flow alt="How to find the size: begin large with the check on, go through all ways, read the marks. Is nearly nothing left? Then make it larger and test again. Otherwise used words plus 16 plus a reserve."
Begin large, check on -> Go through all ways, also errors
Go through all ways, also errors -> Is little left?
Is little left? -yes-> Larger, then test again [bad]
Is little left? -no-> Used + 16 + reserve [good]
```

What needs a lot of stack? It is nearly always one of these:

| What | How much | Better |
|---|---|---|
| a local buffer for texts | its full size | `static`, if only one task uses it, or from a pool |
| `printf` and `sprintf` | some 100 bytes up to 2 KB, with `%f` even more | your own small functions such as `say_number` |
| a structure as a parameter or a result | its full size, perhaps several times | pass a pointer |
| recursion | unlimited | a loop |
| libraries for encryption and networks | often 2 to 8 KB | read the documentation, one large task for all of it |

::: in-firmware The RAM budget
A chip with 20 KB of RAM and eight tasks with 256 words each needs 8 KB for stacks alone. This is why one looks at them at the end of a project. But do not save too early: a stack that is too small costs you days, and one that is too large only a few hundred bytes. If the RAM is not enough, first ask whether each task is needed at all. Two tasks with the same priority and the same rhythm can often be one.
:::

## Common mistakes [Core]

::: mistake The check is on, and still nothing is reported
**What you see:** `configCHECK_FOR_STACK_OVERFLOW` is 2, the hook exists, and all the same, variables of other tasks are destroyed now and then.

**Why:** a function has a large array and uses only its beginning:

```c
char message[400];                      /* only the first 20 bytes are ever used */
```

Suppose that only 200 bytes of the stack are left. The stack pointer moves down by 400 bytes, over the last 16 bytes of the stack, without touching them. `message[0]` is at the lowest address, 200 bytes deep in the neighbour's memory, and the first 20 bytes are written there. Then the function returns, and the stack pointer is right again. If no change of tasks has come in the meantime, neither of the two methods notices anything.

**How to avoid it:** with `-Wframe-larger-than=200`, GCC warns at each function with a frame of more than 200 bytes. So you know where large arrays are. And on a chip with an MPU, one can put a forbidden area below each stack. (See the end of this chapter.)
:::

::: mistake Measured at the desk
**What you see:** in the laboratory, 40 words were left. At the customer's, the device reports a full stack after two weeks.

**Why:** at the customer's, the network went down. The function that reports this builds a long text with the time, the address and the reason. On the desk, the network always worked, so the measurement has never seen this way.

**How to avoid it:** cause each error on purpose before you read the marks. And calculate the chain for the ways that you cannot test.
:::

More mistakes, in one line each:

- Bytes and words are mixed up. `xTaskCreate` wants words, `.su` files show bytes, the high water mark returns words. (In the version for the ESP32, all of them are bytes.)
- `printf` is put in for searching a mistake, and the stack is now too small. The search tool causes the crash.
- The stack is measured in the debug version with `-O0` and then set for the `-Os` version, or the other way round. `-O0` needs a lot more.
- The timer task is forgotten. The functions of all software timers use *its* stack.
- The idle task is forgotten, although it has a hook that calls something.

::: tip Print them all at once
With `configUSE_TRACE_FACILITY` set to 1, `uxTaskGetSystemState` fills an array with the data of all tasks: name, state, priority and high water mark. A command `tasks` in your device that prints this table costs little, and it answers many questions within seconds.
:::

::: wondering
**Why does FreeRTOS not check in each function call?** A function call is a single instruction of the processor, and no code of FreeRTOS runs while it happens. Only the compiler could add something, and with `-fstack-protector`, it does: it checks at the end of a function whether its own frame was overwritten. But this is a different question, namely whether an *array* was too small, not whether the *stack* was.

**Is there a check in the hardware?** In newer cores, yes. The Cortex-M23, M33 and their successors have a register `PSPLIM`. If the stack pointer goes below this limit, there is a fault *before* anything is written. FreeRTOS sets it for each task by itself.

**Can the linker calculate the deepest chain?** GCC writes the size of each frame, and with `-fcallgraph-info` also who calls whom. Some tools add this up. It fails with recursion and with calls through function pointers, because nobody knows where they lead.
:::

## A wall between the stacks [Deeper]

In [MPU and RISC-V](18-14-mpu-and-risc-v.md), you put a forbidden area of 32 bytes below the main stack. The same is possible for tasks. The scheduler moves this area at each change, so that it always lies at the lower end of the stack that is just used. Then, the first write into it causes a fault, and the fault handler can say which instruction it was. Nothing has been destroyed yet.

This catches nearly everything. Only an array that is so large that it jumps over the 32 bytes as well is still not noticed. FreeRTOS has special ports with `_MPU` in their names. They go much further, and give each task its own rights to memory. Zephyr offers the simple wall as an option with the name `CONFIG_MPU_STACK_GUARD`. If your system has it, switch it on.

## Exercises [Core]

The exercises run on the PC. Save your answers in `my-work/19-08/`.

::: exercise 1 How high was the water?
This program plays the stack of a task as an array. It grows from the end to the beginning. What does it print?

```c file=ex1.c std=gnu17
#include <stdio.h>
#include <string.h>

enum { SIZE = 10 };

static char stack[SIZE + 1];

static int left(void)
{
    int n = 0;

    while (n < SIZE && stack[n] == '.') {
        n++;
    }
    return n;
}

/* A function that uses so many bytes, and returns. */
static void call(int bytes, char mark)
{
    memset(stack + SIZE - bytes, mark, (size_t)bytes);
}

int main(void)
{
    const int calls[] = {3, 6, 2, 9};

    memset(stack, '.', SIZE);
    for (int i = 0; i < 4; i++) {
        call(calls[i], (char)('a' + i));
        printf("%s left %d\n", stack, left());
    }
    return 0;
}
```

::: hint
After a function has returned, its bytes stay on the stack until somebody else writes over them.
:::

::: solution
```output for=ex1.c
.......aaa left 7
....bbbbbb left 4
....bbbbcc left 4
.ddddddddd left 1
```

After the third call, 4 are still left, although this call used only 2 bytes. The mark never goes down. This is exactly what we want: the worst moment.
:::
:::

::: exercise 2 Your own high water mark
Complete `words_left`. It returns how many words at the lower end of the stack still contain the pattern `0xA5A5A5A5`.

```c file=ex2-start.c std=gnu17 starter
#include <stdint.h>
#include <stdio.h>

enum { WORDS = 16 };

#define PATTERN 0xA5A5A5A5u

static size_t words_left(const uint32_t stack[], size_t words)
{
    /* TODO */
    (void)stack;
    return words;
}

int main(void)
{
    uint32_t stack[WORDS];

    for (int i = 0; i < WORDS; i++) {
        stack[i] = PATTERN;
    }
    printf("%zu\n", words_left(stack, WORDS));
    stack[15] = 1;
    stack[14] = 2;
    printf("%zu\n", words_left(stack, WORDS));
    stack[6] = 3;                       /* the words between are part of an array */
    printf("%zu\n", words_left(stack, WORDS));
    stack[0] = 4;
    printf("%zu\n", words_left(stack, WORDS));
    return 0;
}
```

::: hint
Begin at index 0, and count until the first word that is different. Do not run beyond the end.
:::

::: solution
```c file=ex2.c std=gnu17
#include <stdint.h>
#include <stdio.h>

enum { WORDS = 16 };

#define PATTERN 0xA5A5A5A5u

static size_t words_left(const uint32_t stack[], size_t words)
{
    size_t n = 0;

    while (n < words && stack[n] == PATTERN) {
        n++;
    }
    return n;
}

int main(void)
{
    uint32_t stack[WORDS];

    for (int i = 0; i < WORDS; i++) {
        stack[i] = PATTERN;
    }
    printf("%zu\n", words_left(stack, WORDS));
    stack[15] = 1;
    stack[14] = 2;
    printf("%zu\n", words_left(stack, WORDS));
    stack[6] = 3;                       /* the words between are part of an array */
    printf("%zu\n", words_left(stack, WORDS));
    stack[0] = 4;
    printf("%zu\n", words_left(stack, WORDS));
    return 0;
}
```

```output for=ex2.c
16
14
6
0
```

Why from the lower end, and not from the upper one? At the third step, there are untouched words *between* used ones. From above, one would stop at index 13 and think that 14 words were free.
:::
:::

::: exercise 3 The wrong unit
This program calculates the size of a stack in words, from the numbers of the compiler in bytes: the frames are added up, 16 words for the registers are added, then a quarter as a reserve, and the result is rounded up to a multiple of 8 words. For the example of this chapter (frames of 8, 48, 88 and 32 bytes), it should print `80 words`. Correct `size_of_stack`.

```c file=ex3-start.c std=gnu17 starter
#include <stdio.h>

enum { REGISTERS = 16 };                /* words */

static int size_of_stack(const int frames[], int count)
{
    int sum = 0;

    for (int i = 0; i < count; i++) {
        sum += frames[i];
    }
    sum += REGISTERS;
    sum = sum * 5 / 4;
    return sum / 8 * 8;
}

int main(void)
{
    const int chain[] = {8, 48, 88, 32};
    const int tiny[] = {8};

    printf("%d words\n", size_of_stack(chain, 4));
    printf("%d words\n", size_of_stack(tiny, 1));
    return 0;
}
```

::: hint
There are two mistakes: the frames are in bytes, and `sum / 8 * 8` rounds down.
:::

::: solution
```c file=ex3.c std=gnu17
#include <stdio.h>

enum { REGISTERS = 16 };                /* words */

static int size_of_stack(const int frames[], int count)
{
    int sum = 0;

    for (int i = 0; i < count; i++) {
        sum += frames[i];
    }
    sum = (sum + 3) / 4 + REGISTERS;            /* now in words */
    sum = (sum * 5 + 3) / 4;                    /* a quarter more, rounded up */
    return (sum + 7) / 8 * 8;
}

int main(void)
{
    const int chain[] = {8, 48, 88, 32};
    const int tiny[] = {8};

    printf("%d words\n", size_of_stack(chain, 4));
    printf("%d words\n", size_of_stack(tiny, 1));
    return 0;
}
```

```output for=ex3.c
80 words
24 words
```

176 bytes are 44 words. 44 + 16 = 60, with a quarter 75, rounded up 80. With sizes, one always rounds up in each step.
:::
:::

::: exercise 4 The list of all tasks
Write `ex4.c`. It reads what a device has reported: one task per line, `NAME WORDS LEFT`, with the size of its stack and the high water mark, both in words. For each one, it suggests a new size: used words + 16, then a quarter more (rounded up), and then rounded up to a multiple of 8. For

```text
control 128 82
logger 256 20
timer 128 0
```

it prints

```text
control: used 46, 128 -> 80
logger: used 236, 256 -> 320
timer: used 128, FULL
total 512 -> 528
```

If nothing is left, nobody knows how much was really needed. Then print `FULL` in place of a suggestion, and count the old size for the new total. The exit status is 0 if no task is full, otherwise 1. NAME has at most 15 characters, WORDS is from 1 to 100,000, and LEFT from 0 to WORDS. A wrong line: `line N: wrong` on stderr and exit status 2. Without any task, print `total 0 -> 0`.

::: hint
A quarter more, rounded up: `(n * 5 + 3) / 4`. A multiple of 8, rounded up: `(n + 7) / 8 * 8`.
:::

::: solution
```c file=ex4.c std=gnu17 input="control 128 82\nlogger 256 20\ntimer 128 0\n" exit=1
#include <stdio.h>
#include <string.h>

int main(void)
{
    char line[100];
    long before = 0;
    long after = 0;
    int full = 0;

    for (int number = 1; fgets(line, sizeof line, stdin) != NULL; number++) {
        char name[17] = "";
        char rest[2] = "";
        long words = 0;
        long left = 0;

        if (sscanf(line, "%16s %ld %ld %1s", name, &words, &left, rest) != 3 || strlen(name) > 15
            || words < 1 || words > 100000 || left < 0 || left > words) {
            fprintf(stderr, "line %d: wrong\n", number);
            return 2;
        }

        long used = words - left;
        long size = ((used + 16) * 5 + 3) / 4;

        size = (size + 7) / 8 * 8;
        before += words;
        if (left == 0) {
            printf("%s: used %ld, FULL\n", name, used);
            after += words;
            full++;
        } else {
            printf("%s: used %ld, %ld -> %ld\n", name, used, words, size);
            after += size;
        }
    }
    printf("total %ld -> %ld\n", before, after);
    return full > 0;
}
```

```output for=ex4.c stream=stdout
control: used 46, 128 -> 80
logger: used 236, 256 -> 320
timer: used 128, FULL
total 512 -> 528
```

```output for=ex4.c stream=stdout input="a 1000 990\n" exit=0
a: used 10, 1000 -> 40
total 1000 -> 40
```

```output for=ex4.c stream=stdout input="" exit=0
total 0 -> 0
```

```output for=ex4.c input="a 100 101\n" exit=2
a 100 101
line 1: wrong
```

The logger has become *larger*. It has never been full, but only 20 words were left, and with an interruption at the deepest place, only 4.
:::
:::

::: challenge 5 The deepest chain
Write `ex5.c`. It calculates the depth of the stack from a list of functions. Standard input contains lines of two kinds, in any order:

- `NAME BYTES`: a function and the size of its frame
- `NAME > NAME`: the first function calls the second one

`./ex5 TASK` prints the deepest chain from the function TASK on, and its sum. For `./ex5 run` and

```text
run 8
report 48
send 88
say 0
say_number 32
run > report
report > send
send > say
send > say_number
say_number > say
```

it prints

```text
run > report > send > say_number > say
176 bytes, 44 words
```

If two ways are equally deep, the call that comes first in the input counts. The words are rounded up. If a function that can be reached calls itself, directly or over others, print `recursion: NAME` on stderr with the first function that is found a second time on the way, and end with exit status 1. (Follow the calls in the order of the input.)

Names have at most 23 characters, BYTES is from 0 to 1,000,000, there are at most 100 functions and 300 calls. A function in a call may have no line with its size. If TASK or a function that can be reached from it has none, print `unknown: NAME` on stderr, and end with 1. A wrong line, a second size for the same function, or too many: `line N: wrong` on stderr, exit status 2. Wrong use: `Usage: ex5 TASK` on stderr and 2.

::: hint
Write a recursive function `depth(k)`: its own size plus the largest `depth` of all functions it calls. Mark `k` as "on the way" at the beginning, and remove the mark at the end.
:::

::: hint
Note for each function which of its calls was the deepest one. Then you can print the chain afterwards. And store results that are finished, so that no function is calculated twice.
:::

::: solution
```c file=ex5.c std=gnu17 args="run" input="run 8\nreport 48\nsend 88\nsay 0\nsay_number 32\nrun > report\nreport > send\nsend > say\nsend > say_number\nsay_number > say\n"
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { FUNCTIONS = 100, CALLS = 300, NAME = 24 };

struct function {
    char name[NAME];
    long bytes;                                 /* -1: not known */
    long depth;                                 /* -1: not calculated yet */
    int deepest;                                /* this call is the deepest, or -1 */
    bool on_the_way;
};

static struct function functions[FUNCTIONS];
static int function_count;
static int calls[CALLS][2];
static int call_count;

/* The index of the function, also of a new one. -1: too many, or too long. */
static int find(const char *name)
{
    for (int i = 0; i < function_count; i++) {
        if (strcmp(functions[i].name, name) == 0) {
            return i;
        }
    }
    if (function_count == FUNCTIONS || strlen(name) >= NAME) {
        return -1;
    }

    struct function *f = &functions[function_count];

    snprintf(f->name, NAME, "%s", name);
    f->bytes = -1;
    f->depth = -1;
    f->deepest = -1;
    function_count++;
    return function_count - 1;
}

static bool parse(const char *line)
{
    char a[NAME + 1] = "";
    char b[NAME + 1] = "";
    char rest[2] = "";
    long bytes = 0;

    if (sscanf(line, "%24s > %24s %1s", a, b, rest) == 2) {
        int from = find(a);
        int to = find(b);

        if (from < 0 || to < 0 || call_count == CALLS) {
            return false;
        }
        calls[call_count][0] = from;
        calls[call_count][1] = to;
        call_count++;
        return true;
    }
    if (sscanf(line, "%24s %ld %1s", a, &bytes, rest) == 2 && bytes >= 0 && bytes <= 1000000) {
        int k = find(a);

        if (k < 0 || functions[k].bytes >= 0) {
            return false;
        }
        functions[k].bytes = bytes;
        return true;
    }
    return false;
}

/* The depth from function k on. Ends the program if there is none. */
static long depth(int k)
{
    struct function *f = &functions[k];
    long most = -1;

    if (f->on_the_way) {
        fprintf(stderr, "recursion: %s\n", f->name);
        exit(1);
    }
    if (f->bytes < 0) {
        fprintf(stderr, "unknown: %s\n", f->name);
        exit(1);
    }
    if (f->depth >= 0) {
        return f->depth;
    }
    f->on_the_way = true;
    for (int i = 0; i < call_count; i++) {
        if (calls[i][0] == k) {
            long d = depth(calls[i][1]);

            if (d > most) {
                most = d;
                f->deepest = calls[i][1];
            }
        }
    }
    f->on_the_way = false;
    f->depth = f->bytes + (most > 0 ? most : 0);
    return f->depth;
}

int main(int argc, char *argv[])
{
    char line[200];

    if (argc != 2 || strlen(argv[1]) >= NAME) {
        fprintf(stderr, "Usage: ex5 TASK\n");
        return 2;
    }
    for (int number = 1; fgets(line, sizeof line, stdin) != NULL; number++) {
        if (!parse(line)) {
            fprintf(stderr, "line %d: wrong\n", number);
            return 2;
        }
    }

    int task = find(argv[1]);

    if (task < 0) {
        fprintf(stderr, "unknown: %s\n", argv[1]);
        return 1;
    }

    long bytes = depth(task);

    printf("%s", functions[task].name);
    for (int k = functions[task].deepest; k >= 0; k = functions[k].deepest) {
        printf(" > %s", functions[k].name);
    }
    printf("\n%ld bytes, %ld words\n", bytes, (bytes + 3) / 4);
    return 0;
}
```

```output for=ex5.c stream=stdout
run > report > send > say_number > say
176 bytes, 44 words
```

```output for=ex5.c stream=stdout args="say" input="say 5\n" exit=0
say
5 bytes, 2 words
```

```output for=ex5.c stream=stderr args="a" input="a 8\nb 8\na > b\nb > a\n" exit=1
recursion: a
```

```output for=ex5.c stream=stderr args="a" input="a 8\na > b\n" exit=1
unknown: b
```

```output for=ex5.c stream=stderr args="a" input="a 8\na 9\n" exit=2
line 2: wrong
```

```output for=ex5.c args="" input="" exit=2
Usage: ex5 TASK
```

This is a depth-first search, as in [Graphs](14-12-graphs.md). Real tools for this task work in the same way. Their greatest difficulty is not the calculation, but the list of calls: a call through a function pointer does not appear in it.
:::
:::

## Quiz [Core]

```quiz
Q: The stack of a task is too small. Who is damaged first?
- [ ] always the task itself :: It often goes on as if nothing had happened.
- [x] whoever lies below it in memory :: Yes. This can be the data of a completely different task.
- [ ] nobody, because the core reports a fault :: Only with an MPU or a stack limit in the hardware.
why: So the place of the crash is often not the place of the mistake.

Q: `uxTaskGetStackHighWaterMark` returns 12 for a stack of 128 words. What does this mean?
- [ ] At present, 12 words are in use. :: The function does not say anything about the present.
- [ ] At most 12 words were used. :: It is the other way round.
- [x] At the worst moment so far, 12 words were left. :: Yes. This is too little: a change of the task alone needs 16.
why: Small numbers are bad.

Q: Why do you add 16 words to the measured value?
- [x] because perhaps no change of the task came at the deepest place :: Yes. All registers are stored on the stack of the task.
- [ ] because FreeRTOS uses 16 words for the name :: The name is in the TCB.
- [ ] because the interrupt handlers run on the stack of the task :: On a Cortex-M, they use the main stack.
why: A measurement shows only what has happened.

Q: The check with the value 2 finds a mistake. What should the hook do?
- [ ] make the stack larger, and go on :: A stack cannot be made larger while the task is running.
- [ ] print a warning, and go on :: Other data are perhaps already destroyed.
- [x] note the name, go into the safe state, restart :: Yes. Nobody knows what is still right.
why: The check comes after the damage.

Q: Which line needs the most stack in a task?
- [ ] `static char buffer[500];` :: It is not on the stack, but in `.bss`.
- [x] `char buffer[500];` :: Yes, 500 bytes, even if only 10 of them are used.
- [ ] `char *buffer = pool_take();` :: Only the pointer is on the stack.
why: Large local arrays are the most frequent reason for a full stack.
```

::: summary
- Behind the stack of a task, there is somebody else's memory, and no wall.
- `configCHECK_FOR_STACK_OVERFLOW` 2, with a hook that stops safely. Leave it on. It comes too late, but it says who it was.
- `uxTaskGetStackHighWaterMark(task)`: the words that were never used, up to now.
- `-fstack-usage`: bytes per function. Add up the deepest chain.
- Size = deepest chain + 16 words + reserve.
- Large local arrays, `printf` and recursion need the most.

| You see | Think of |
|---|---|
| a variable contains strange text | the stack of a neighbour was too small |
| crashes since you have added a `printf` | the same |
| mark below 16 | too small, although nothing has happened yet |
| the check is silent, but data are destroyed | a large array that is hardly used |
:::

You now know the most important parts of an RTOS. The device runs, and is delivered. Then somebody finds a mistake in the software, and there are ten thousand devices in ten thousand cellars. How does the new version get there, without a cable and without a person? For this, the device needs a second, very small program, which starts before the first one: a bootloader.
