# First FreeRTOS program

In the last chapter, you wrote a scheduler with about 150 lines. Here is how a task looks with it, and how the same task looks with FreeRTOS, a system that is used in a huge number of devices:

| Your scheduler | FreeRTOS |
|---|---|
| `task_create(&t, run_valve, stack, 128, 3)` | `xTaskCreate(run_valve, "valve", 128, NULL, 3, &t)` |
| `task_sleep(10)` | `vTaskDelay(10)` |
| `task_sleep_until(due)` | `xTaskDelayUntil(&due, 10)` |
| `ticks_now()` | `xTaskGetTickCount()` |
| `tasks_start()` | `vTaskStartScheduler()` |
| `choose`, called by PendSV | `vTaskSwitchContext`, called by PendSV |

You already know what is behind each of these lines. So this chapter is not about new magic. It is about getting a real RTOS to run on our board: which files it needs, what one has to tell it about the chip, and what its strange names mean. At the end, valve, buttons and display run under FreeRTOS, and the numbers will look familiar.

::: goals
- Know the few files that belong to the kernel of FreeRTOS
- Write a `FreeRTOSConfig.h` for our board, and explain each line
- Create tasks and hand each one its own data
- Say in which state a task is, and why
- Know what Zephyr is, and when one takes which system
:::

## Get the source [Core]

FreeRTOS is free software with the MIT licence. You may use it in your own products, also commercial ones. It is not installed like a program. It is source code that you compile together with your own.

You find it at `https://www.freertos.org`, or on GitHub under the name `FreeRTOS/FreeRTOS-LTS`. LTS means *long term support*: for two years, such a version gets corrections, but no changes that could break your program. This chapter was tested with the version 202604-LTS. Its kernel has the number 11.3.1.

Unpack it into the folder of the book, so that the new folder is called `FreeRTOS-LTS`. It has over 100 megabytes, because it also contains libraries for networks and all supported processors. We need only this part of it:

```layers alt="The files that we need from the FreeRTOS kernel: tasks.c with the scheduler, list.c with the linked lists, queue.c with queues, port.c for the Cortex-M3 with pendsv, and heap_4.c for the memory."
tasks.c | the scheduler: creating, sleeping, choosing | your `mini.c`
list.c | linked lists of tasks: who is ready, who sleeps until when | your array `tasks`
queue.c | tools with which tasks exchange data, from chapter 19-05 on
portable/GCC/ARM_CM3/port.c | everything that depends on the core and the compiler | your `pendsv`
portable/MemMang/heap_4.c | hands out memory for stacks | your `static` arrays
```

The core of an operating system is called its **kernel**, here as with Linux. This kernel is only a handful of C files. The part that depends on the processor is called the **port**. There are ports for some 40 kinds of processors. If you change from a Cortex-M3 to a RISC-V chip, you take another `port.c`, and your tasks stay as they are.

::: fun-fact One person, one kernel
FreeRTOS was started around 2003 by Richard Barry, and for more than ten years, a small company of his took care of it. The idea was a kernel that is so small that one person can read and understand it, with a strict quality like that of commercial systems, but free of charge.

It spread to nearly every kind of microcontroller, because makers of chips put it into their examples. In 2017, the project went to Amazon, which wanted to connect small devices to its cloud. Barry went along and continued to work on it. With this step, the licence also became simpler: since then, it is the MIT licence.

The kernel has stayed small all the same. You can really read `tasks.c`. A large part of its lines are comments.
:::

## Tell it about the chip [Core]

FreeRTOS cannot know how fast your chip is, or how much memory you want to give away. It asks for a header file with the name `FreeRTOSConfig.h`, and *you* have to write it. This is ours:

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

```c file=deadline.h hidden
#ifndef DEADLINE_H
#define DEADLINE_H

#include <stdint.h>

/* Watches one job. Set limit, and leave the others at 0. */
struct deadline {
    uint32_t limit;                     /* longest response time allowed */
    uint32_t worst;                     /* longest one so far */
    uint32_t late;                      /* so many times too late */
};

/* Call it when the job is finished. due: when it was due. */
static inline void deadline_done(struct deadline *d, uint32_t due, uint32_t now)
{
    uint32_t response = now - due;      /* also right after an overflow */

    if (response > d->worst) {
        d->worst = response;
    }
    if (response > d->limit) {
        d->late++;
    }
}

#endif
```

```c file=FreeRTOSConfig.h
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
#define INCLUDE_vTaskDelete                     1

/* If FreeRTOS finds something wrong, it calls this. */
void rtos_failed(const char *file, int line);
#define configASSERT(x) do { if (!(x)) { rtos_failed(__FILE__, __LINE__); } } while (0)

/* The names in our startup.c */
#define vPortSVCHandler     svc
#define xPortPendSVHandler  pendsv
#define xPortSysTickHandler systick

#endif
```

It is long, but each line is a simple statement:

| Line | What it says |
|---|---|
| `configCPU_CLOCK_HZ` | our core runs with 25 MHz. FreeRTOS sets up SysTick with it |
| `configTICK_RATE_HZ` | 1000 ticks per second, so one tick is one millisecond |
| `configTICK_TYPE_WIDTH_IN_BITS` | the counter for the ticks has 32 bits |
| `configKERNEL_INTERRUPT_PRIORITY` | SysTick and PendSV get the priority 255. For the NVIC, this largest number is the least important one, as in our `mini.c` |
| `configMAX_SYSCALL_INTERRUPT_PRIORITY` | says which of our own interrupt handlers may call FreeRTOS. We have none yet, so ignore it until chapter 19-07 |
| `configUSE_PREEMPTION` | 1: preemptive. With 0, it would be cooperative |
| `configUSE_TIME_SLICING` | 1: tasks with the same priority take turns in every tick |
| `configMAX_PRIORITIES` | 5: the priorities go from 0 (the idle task) to 4. **The larger number is more important** |
| `configMAX_TASK_NAME_LEN` | a task has a name of at most 11 characters, plus the null character |
| `configUSE_IDLE_HOOK`, `configUSE_TICK_HOOK` | a *hook* is a function of yours that FreeRTOS calls at a certain moment, here in the idle task or in each tick. 0: we have none |
| `configMINIMAL_STACK_SIZE` | the stack of the idle task, in *words* |
| `configTOTAL_HEAP_SIZE` | so many *bytes* FreeRTOS may hand out for stacks and other things |
| `configSUPPORT_DYNAMIC_ALLOCATION`, `..._STATIC_...` | FreeRTOS takes the memory for tasks from its own heap. The other way comes at the end of this chapter |
| `INCLUDE_...` | which functions are compiled at all. What you do not need takes no flash |

Pay attention to two things. The sizes of stacks are counted in words of 4 bytes, but the size of the heap in bytes. And the priorities of the tasks are the other way round from those of the interrupts in the NVIC, where 0 is the most important one.

The last three lines are for the vector table. The port has three handlers: for SVC (it starts the first task), for PendSV (it changes tasks) and for SysTick (the tick). In our `startup.c`, they are called `svc`, `pendsv` and `systick`. `port.c` includes our `FreeRTOSConfig.h`. So when it is compiled, the preprocessor replaces its name `vPortSVCHandler` by `svc` everywhere. The function of FreeRTOS is then really called `svc`, and it takes the place of the default handler in `startup.c`.

### configASSERT: the most useful line

`configASSERT(x)` is an `assert` for the kernel. FreeRTOS uses it in hundreds of places to check whether *you* are using it correctly. Our version calls this function:

```c file=rtos.c part
#include "FreeRTOS.h"
#include "say.h"

void rtos_failed(const char *file, int line)
{
    say("FreeRTOS complains: ");
    say(file);
    say_number(" line", (uint32_t)line);
    stop();
}
```

Never leave it out during development. Without it, a wrong priority or a call at the wrong place is a crash some minutes later. With it, you get a file and a line. And above this line in the source, there is nearly always a comment that explains the mistake.

## The first program [Core]

```c file=first.c part
#include "FreeRTOS.h"
#include "say.h"
#include "task.h"

static void run_fast(void *context)
{
    (void)context;                              /* not needed here */
    for (;;) {
        say_number("fast", xTaskGetTickCount());
        vTaskDelay(pdMS_TO_TICKS(100));
    }
}

static void run_slow(void *context)
{
    (void)context;
    for (int i = 0; i < 3; i++) {
        say_number("  slow", xTaskGetTickCount());
        vTaskDelay(pdMS_TO_TICKS(250));
    }
    stop();                                     /* only for our experiments */
}

int main(void)
{
    if (xTaskCreate(run_fast, "fast", 128, NULL, 2, NULL) != pdPASS
        || xTaskCreate(run_slow, "slow", 128, NULL, 1, NULL) != pdPASS) {
        say("not enough memory\n");
        return 1;
    }
    vTaskStartScheduler();
    say("the scheduler could not start\n");
    return 1;
}
```

To build it, all files must go to the compiler. This is no longer a command for typing, so we write it into a small script. It gets the name of the program, and builds it together with the kernel:

```bash file=build.sh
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
    "$KERNEL/tasks.c" "$KERNEL/queue.c" "$KERNEL/list.c" "$PORT/port.c" "$KERNEL/portable/MemMang/heap_4.c" \
    -o $name.elf
```

`$1` is the name of the program. `shift` removes it, so that `"$@"` contains only what comes behind it, for example further files. `$KERNEL` is the folder with the source. `${FREERTOS:-...}` means: if there is an environment variable with the name FREERTOS, take it, otherwise the path that fits if you work in `my-work/19-03/`. `-isystem` is like `-I`, but the compiler shows no warnings for these headers, because they are not ours. `--specs=nano.specs` adds the small C library, because the kernel uses `memset` and `memcpy`.

```console needs="qemu-system-arm FreeRTOS" timeout=60 setup="board() { timeout 20 qemu-system-arm -M mps2-an385 -display none -monitor none -serial stdio -semihosting -icount shift=5 $@; }"
$ bash build.sh first
$ board -kernel first.elf
fast 0
  slow 0
fast 100
fast 200
  slow 250
fast 300
fast 400
fast 500
  slow 500
fast 600
fast 700
```

Two tasks, two rhythms, and none of the two knows anything about the other. At 0, both want to run. `fast` has the larger priority and comes first. At 500, both are due again, and the order is the same.

Now line by line, what is new:

**`static void run_fast(void *context)`.** The function of a task gets one parameter of the type `void *`. You know this from callbacks: it can be the address of anything. Here, we do not need it.

**`vTaskDelay(pdMS_TO_TICKS(100))`.** FreeRTOS counts everything in ticks, not in milliseconds. The macro `pdMS_TO_TICKS` converts. With our 1000 ticks per second, both are the same. But if somebody later sets 100 ticks per second to save power, the program still sleeps for the right time.

**`xTaskCreate(...)`** has six parameters:

| Parameter | In our example | Meaning |
|---|---|---|
| function | `run_fast` | where the task begins |
| name | `"fast"` | only for you and for the debugger |
| stack | `128` | words, so 512 bytes |
| parameter | `NULL` | is given to the function as `context` |
| priority | `2` | larger is more important |
| handle | `NULL` | the address of a variable of the type `TaskHandle_t`. `xTaskCreate` writes a *handle* into it, a kind of ticket. With it, other functions know later which task you mean. `NULL`: not needed |

It returns `pdPASS` if everything went well. FreeRTOS takes the memory for the stack from its heap, so it can run out. Therefore, always check the result, as with `malloc`.

**`vTaskStartScheduler()`** starts the most important task, and `main` is over with it. Normally, this function never returns. There is one exception: if there is not enough memory for the idle task, it gives up and returns. Then the next line prints a message.

### The strange names

The small letters at the beginning tell you what a function returns:

| Prefix | Meaning | Example |
|---|---|---|
| `v` | returns nothing (`void`) | `vTaskDelay` |
| `x` | returns a `BaseType_t` or another type of FreeRTOS | `xTaskCreate` |
| `e` | returns a value of an `enum` | `eTaskGetState` |
| `pv` | returns a `void *` | `pvPortMalloc` |

Behind it, there is often the name of the file, `Task` or `Queue`. Names with `pd` or `config` at the beginning are not functions but macros, for fixed values and settings: `pdPASS`, `pdTRUE`, `configASSERT`.

`BaseType_t` is the type that the processor handles best, here a 32-bit number, and `UBaseType_t` is the same without a sign. `TickType_t` is the type for times. You need not copy this style in your own code. It is a habit from a time when editors could not show types.

## States of a task [Core]

In our `mini.c`, a task was asleep or not. FreeRTOS knows four states:

- **Running**: this is the task that the processor executes at the moment. There is always exactly one.
- **Ready**: it could run, but a more important one (or one with the same priority) is running.
- **Blocked**: it waits for something, either for a time or for an event, and does not want to run before. `vTaskDelay` brings a task into this state.
- **Suspended**: somebody has taken it out of the game with `vTaskSuspend`. No time and no event wakes it, only `vTaskResume`.

```flow alt="States of a task. Ready becomes running when the scheduler chooses it. Running becomes ready when a more important task is ready, blocked when it waits for a time or an event, and suspended with vTaskSuspend. Blocked and suspended become ready again."
Ready: could run -the scheduler chooses it-> Running
Running -> Does it call vTaskDelay?
Does it call vTaskDelay? -yes-> Blocked, until the time has come, then ready
Does it call vTaskDelay? -no-> Does somebody call vTaskSuspend?
Does somebody call vTaskSuspend? -yes-> Suspended, until vTaskResume, then ready
Does somebody call vTaskSuspend? -no-> Is a more important task ready?
Is a more important task ready? -yes-> Ready again
Is a more important task ready? -no-> It goes on running
```

There is no direct way from *blocked* to *running*. When the time has come, a task only becomes ready. Whether it really runs is decided by the scheduler. If a more important one is running, it has to wait on.

This program looks at the states of two tasks. One of them is always busy, the other one nearly always asleep:

```c file=states.c part
#include "FreeRTOS.h"
#include "say.h"
#include "task.h"

static TaskHandle_t worker;
static TaskHandle_t waiter;

static void show(const char *who, TaskHandle_t task)
{
    static const char *const names[] = {
        [eRunning] = "running\n", [eReady] = "ready\n", [eBlocked] = "blocked\n",
        [eSuspended] = "suspended\n", [eDeleted] = "deleted\n"
    };

    say(who);
    say(names[eTaskGetState(task)]);
}

static void run_worker(void *context)
{
    (void)context;
    for (;;) {
        /* always busy */
    }
}

static void run_waiter(void *context)
{
    (void)context;
    for (;;) {
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}

static void run_watcher(void *context)
{
    (void)context;
    vTaskDelay(pdMS_TO_TICKS(10));              /* let the other two begin */
    show("watcher: ", xTaskGetCurrentTaskHandle());
    show("worker:  ", worker);
    show("waiter:  ", waiter);
    vTaskSuspend(worker);
    show("worker:  ", worker);
    vTaskResume(worker);
    show("worker:  ", worker);
    vTaskDelete(worker);
    show("worker:  ", worker);
    stop();
}

int main(void)
{
    if (xTaskCreate(run_worker, "worker", 128, NULL, 1, &worker) != pdPASS
        || xTaskCreate(run_waiter, "waiter", 128, NULL, 2, &waiter) != pdPASS
        || xTaskCreate(run_watcher, "watcher", 128, NULL, 3, NULL) != pdPASS) {
        say("not enough memory\n");
        return 1;
    }
    vTaskStartScheduler();
    return 1;
}
```

```console needs="qemu-system-arm FreeRTOS" timeout=60 setup="board() { timeout 20 qemu-system-arm -M mps2-an385 -display none -monitor none -serial stdio -semihosting -icount shift=5 $@; }"
$ bash build.sh states
$ board -kernel states.elf
watcher: running
worker:  ready
waiter:  blocked
worker:  suspended
worker:  ready
worker:  deleted
```

A task that asks about *itself* always gets "running". Otherwise, it could not ask. `worker` never sleeps, but at this moment, it cannot run, because the watcher is running. So it is ready.

Here you can also see what the handle is good for. `main` gives `&worker` to `xTaskCreate`, which stores the handle of the new task there. Later, `vTaskSuspend(worker)` says which task is meant.

At the end, the watcher deletes the worker with `vTaskDelete`. A deleted task never runs again, and its memory is given back. "Deleted" is only what one can still see for a short time, until this has happened.

::: mental-model Players at the edge of the field
Think of a sport in which only *one* player per team is on the field. The players on the bench who are warmed up and can go in at once are *ready*. Somebody at the doctor is *blocked*: they come back when the treatment is finished, not when the coach wants it. Somebody who was sent off by the coach is *suspended*, and waits until the coach calls them again. The scheduler is the coach, and always sends in the best player who is ready.

**Where this breaks down:** a coach also thinks about who is tired. The scheduler of FreeRTOS always takes the most important one who is ready, even if all others never play.
:::

## The valve, for the third time [Core]

Valve, buttons and display do the same three things: wait for the next time, work, note the response time. So one function is enough for all three. Each task gets its own data through the parameter:

```c file=three.c part
#include <stdbool.h>

#include "FreeRTOS.h"
#include "deadline.h"
#include "say.h"
#include "task.h"

enum { STACK_WORDS = 128 };

/* What a task has to do. One such structure for each task. */
struct job {
    const char *name;
    uint32_t period;                            /* ms */
    uint32_t work;                              /* ms */
    struct deadline deadline;
};

static struct job jobs[] = {
    {.name = "valve", .period = 10, .work = 1, .deadline = {.limit = 5}},
    {.name = "buttons", .period = 50, .work = 2, .deadline = {.limit = 50}},
    {.name = "display", .period = 200, .work = 30, .deadline = {.limit = 200}}
};

/* Busy for about so many milliseconds of its own time. Measured in QEMU. */
static void work(uint32_t ms)
{
    for (volatile uint32_t i = 0; i < ms * 4600; i++) {
        /* busy */
    }
}

/* All three tasks run this function. Each one gets its own job. */
static void run_job(void *context)
{
    struct job *job = context;
    TickType_t due = 0;

    for (;;) {
        xTaskDelayUntil(&due, pdMS_TO_TICKS(job->period));  /* also moves due */
        work(job->work);
        deadline_done(&job->deadline, due, xTaskGetTickCount());
    }
}

static void run_report(void *context)
{
    (void)context;
    vTaskDelay(pdMS_TO_TICKS(1100));
    for (int i = 0; i < 3; i++) {
        say(jobs[i].name);
        say_number(": worst", jobs[i].deadline.worst);
        say_number("  late", jobs[i].deadline.late);
    }
    stop();
}

int main(void)
{
    bool ok = xTaskCreate(run_report, "report", STACK_WORDS, NULL, 4, NULL) == pdPASS;

    for (int i = 0; i < 3; i++) {               /* priorities 3, 2, 1 */
        ok = ok && xTaskCreate(run_job, jobs[i].name, STACK_WORDS, &jobs[i], (UBaseType_t)(3 - i),
                               NULL) == pdPASS;
    }
    if (!ok) {
        say("not enough memory\n");
        return 1;
    }
    vTaskStartScheduler();
    return 1;
}
```

```console needs="qemu-system-arm FreeRTOS" timeout=60 setup="board() { timeout 20 qemu-system-arm -M mps2-an385 -display none -monitor none -serial stdio -semihosting -icount shift=5 $@; }"
$ bash build.sh three
$ board -kernel three.elf
valve: worst 1
  late 0
buttons: worst 3
  late 0
display: worst 37
  late 0
```

These are the same numbers as with your own scheduler: 1, 3 and 37 milliseconds. FreeRTOS does nothing else.

(Always compare the result of `xTaskCreate` with `pdPASS`, and do not write `if (xTaskCreate(...))`. If there is no memory, it returns −1, and for an `if`, this is true as well.)

Look at `run_job`. Three tasks execute the same function at the same time. This is no problem. The *code* is in the flash only once, but each task has its own stack, and so its own `job` and `due`.

`xTaskDelayUntil(&due, period)` sleeps until `due + period`, and also writes the new time into `due`. So the period stays exact, however long the work takes. This is the right function for everything that should happen regularly. `vTaskDelay` is for pauses. Here, `due` begins with 0, and the task sleeps *first*. So the valve works for the first time at 10.

## Where does the memory come from? [Core]

Each `xTaskCreate` takes two pieces from the heap of FreeRTOS: the stack, and a structure in which the kernel remembers the task. This structure is called the **task control block**, or **TCB**. It is what `struct task` was in `mini.c`, with a few more members.

This program creates tasks until there is no memory left. Our heap has 8192 bytes:

```c file=full.c part
#include "FreeRTOS.h"
#include "say.h"
#include "task.h"

static void run_nothing(void *context)
{
    (void)context;
    for (;;) {
        vTaskDelay(1000);
    }
}

int main(void)
{
    uint32_t tasks = 0;

    while (xTaskCreate(run_nothing, "nothing", 256, NULL, 1, NULL) == pdPASS) {
        tasks++;
        say_number("free", xPortGetFreeHeapSize());
    }
    say_number("tasks created", tasks);
    return 0;
}
```

```console needs="qemu-system-arm FreeRTOS" timeout=60 setup="board() { timeout 20 qemu-system-arm -M mps2-an385 -display none -monitor none -serial stdio -semihosting -icount shift=5 $@; }"
$ bash build.sh full
$ board -kernel full.elf
free 7064
free 5952
free 4840
free 3728
free 2616
free 1504
free 392
tasks created 7
```

From line to line, 1112 bytes are gone: 1024 for the 256 words of the stack, and 88 for the TCB and for small entries in which the heap notes the size of each piece. (At the very beginning, another 16 bytes are lost, with which the heap marks its end.) The eighth task did not find enough room in the last 392 bytes, and `xTaskCreate` said so. Even with the seven, the scheduler could not start: the idle task needs about 600 bytes itself. If you do not look at the result, the task is simply missing, and nobody tells you.

The file `heap_4.c` is one of five. You choose one of them by compiling it:

| File | What it can do | For |
|---|---|---|
| `heap_1.c` | only hand out, never take back | all tasks are created at the start, and live forever. The simplest and safest one |
| `heap_2.c` | take back, but does not join free pieces | old, only for old projects |
| `heap_3.c` | calls `malloc` and `free` of the C library | rarely |
| `heap_4.c` | take back, and join neighbours | the usual choice |
| `heap_5.c` | like 4, but with several separate areas of RAM | chips with divided memory |

In [Memory without malloc](18-09-memory-without-malloc.md), you learned why a device should not ask for memory all the time. This is still true. Creating everything once at the start and checking each result is fine.

## Common mistakes [Core]

::: mistake The parameter is already gone
The task should get a number. The author puts it into a local variable:

```c file=local.c part
#include "FreeRTOS.h"
#include "say.h"
#include "task.h"

static void run_counter(void *context)
{
    const uint32_t *number = context;

    say_number("my number is", *number);
    vTaskDelay(pdMS_TO_TICKS(10));
    stop();
}

/* BROKEN - do not copy: number lives on the stack of this function. */
static void create(void)
{
    uint32_t number = 7;

    if (xTaskCreate(run_counter, "counter", 128, &number, 1, NULL) != pdPASS) {
        say("not enough memory\n");
    }
}

int main(void)
{
    create();
    vTaskStartScheduler();
    return 1;
}
```

```console needs="qemu-system-arm FreeRTOS" timeout=60 setup="board() { timeout 20 qemu-system-arm -M mps2-an385 -display none -monitor none -serial stdio -semihosting -icount shift=5 $@; }" match="my number is (?!7$)"
$ bash build.sh local
$ board -kernel local.elf
my number is 536870912
```

**What you see:** a strange number in place of 7. On another day, it may even be right.

**Why:** `xTaskCreate` does not start the task. It only notes the *address*. The task runs later, after `vTaskStartScheduler`. By then, `create` has long returned, and its stack has been used for other things. The task reads through a dangling pointer. This is undefined behaviour.

The data must live as long as the task. With `static`, they do:

```c file=kept.c part
#include "FreeRTOS.h"
#include "say.h"
#include "task.h"

static void run_counter(void *context)
{
    const uint32_t *number = context;

    say_number("my number is", *number);
    vTaskDelay(pdMS_TO_TICKS(10));
    stop();
}

/* number is static, so it lives as long as the program. */
static void create(void)
{
    static uint32_t number = 7;

    if (xTaskCreate(run_counter, "counter", 128, &number, 1, NULL) != pdPASS) {
        say("not enough memory\n");
    }
}

int main(void)
{
    create();
    vTaskStartScheduler();
    return 1;
}
```

```console needs="qemu-system-arm FreeRTOS" timeout=60 setup="board() { timeout 20 qemu-system-arm -M mps2-an385 -display none -monitor none -serial stdio -semihosting -icount shift=5 $@; }"
$ bash build.sh kept
$ board -kernel kept.elf
my number is 7
```

**How to avoid it:** give a task only addresses of `static` or global data. Be careful with loops: `&i` is the same address for all tasks. In `three.c`, each task got the address of its own element, `&jobs[i]`.
:::

::: mistake Nothing happens at all
**What you see:** the program is built without a message. Each task runs once, up to its first `vTaskDelay`. Then the board says nothing more. In the debugger, it is in `unexpected` in `startup.c`.

**Why:** the line with `xPortSysTickHandler` is missing in `FreeRTOSConfig.h`. The kernel has its handler, but it is not in the vector table. At the first tick, the default handler is called, and it never returns.

If one of the other two lines is missing, you get a message: "FreeRTOS complains", with a line in `port.c`. This version checks SVC and PendSV at the start with `configASSERT`. It does not check SysTick, because one may also use another timer for the tick. With an older version, or without `configASSERT`, the board stays silent in these cases, too.

**How to avoid it:** put all three `#define` lines into `FreeRTOSConfig.h`. If a new project stands still, first ask the debugger where it is.
:::

More mistakes, in one line each:

- `vTaskDelay(5)` with 100 ticks per second: these are 50 milliseconds, not 5. Always use `pdMS_TO_TICKS`.
- `pdMS_TO_TICKS(5)` with 100 ticks per second: this is 0, and the task does not sleep at all.
- A stack size in bytes instead of words: four times too large, and the heap is empty soon.
- A priority of 5 or more with `configMAX_PRIORITIES` 5. `configASSERT` reports it.
- Work in `main` after `vTaskStartScheduler()`. It never comes to this.

::: tip Look things up in the source
For most questions about FreeRTOS, the quickest answer is in the headers. `include/task.h` has a comment above each function, with all parameters and a small example. `grep -n "xTaskDelayUntil" include/task.h` takes you there.
:::

## Zephyr and others [Core]

FreeRTOS is not the only RTOS. The most important alternative today is **Zephyr**. It is free software as well (Apache 2.0 licence), and it is looked after by the Linux Foundation, together with many makers of chips.

The two follow different ideas. FreeRTOS is a *kernel*. It can switch tasks, and gives them tools for working together. Drivers, file systems and Bluetooth come from somewhere else, mostly from the maker of the chip. Zephyr is a *whole system*: kernel, drivers for hundreds of boards, network, Bluetooth, file system, and its own tools for building.

A task is called a *thread* in Zephyr. This is what the first program would look like:

```c
/* NOT TESTED: Zephyr is not installed for this book. */
#include <zephyr/kernel.h>

static void run_fast(void *a, void *b, void *c)
{
    for (;;) {
        printk("fast %u\n", k_uptime_get_32());
        k_msleep(100);
    }
}

K_THREAD_DEFINE(fast, 1024, run_fast, NULL, NULL, NULL, 7, 0, 0);
```

You recognise everything: a function with an endless loop, a stack size (here in bytes), a priority (7), and sleeping. But in Zephyr, the *smaller* number is more important, as in the NVIC. So always look this up before you take over priorities from another system.

| | FreeRTOS | Zephyr |
|---|---|---|
| What you get | a kernel of a few files | a complete system with drivers |
| Starting is | quick: some files and one header | longer: own tools, own description of the hardware (the *devicetree*, a text file) |
| Changing the chip | new drivers from the new maker | often only another board name, if everything is supported |
| Good for | small devices, existing projects | new devices with a network, Bluetooth and several boards |

There are more: ThreadX (today Eclipse ThreadX), RIOT, NuttX, and commercial ones such as VxWorks and QNX, or embOS. If you understand tasks, states, queues and locks, you find your way in each of them within a few days. Only the names change.

::: in-firmware The maker already has a version for you
If you work with the tools of a chip maker, such as STM32CubeIDE or ESP-IDF, FreeRTOS is already included. A click creates the project with a finished `FreeRTOSConfig.h`. On an ESP32, it even runs from the beginning: your program begins with a function `app_main` in place of `main`, and this is already a task.

This is convenient. But look at the configuration all the same. Is `configASSERT` defined? How large is the heap? How many ticks per second are there? Is the check for full stacks switched on? Such questions are easy to answer now, because you have done it by hand once.
:::

::: wondering
**Is `main` a task?** No. It only prepares everything. When the scheduler starts, `main` is left behind, as with our own one. FreeRTOS even begins with an empty main stack again, and the handlers use it. So local variables of `main` are lost, too. In `local.c`, this is one of the reasons for the strange number.

**Where is the idle task?** `vTaskStartScheduler` creates it. This is why the heap must also have room for its stack and its TCB.

**Why do the texts of the two tasks not get mixed up?** Pure luck. `say` takes very little time here, and the two tasks wake up at different times. When both print at 0, `fast` is finished first, because it is more important. If two tasks print at the same moment, the lines do get mixed up. How to prevent this is the subject of [Locks and priority inversion](19-06-locks-and-priority-inversion.md).
:::

## Without a heap [Deeper]

For devices with strict rules, even a heap that is only used at the start is not welcome. With `configSUPPORT_STATIC_ALLOCATION` set to 1, you can bring all the memory yourself:

```c
static StaticTask_t valve_block;                /* the TCB */
static StackType_t valve_stack[128];

xTaskCreateStatic(run_valve, "valve", 128, NULL, 3, valve_stack, &valve_block);
```

This is nearly exactly our `task_create`. It cannot fail for lack of memory: if the RAM is not enough, the linker says so on your PC, and not the device at the customer's. In return, you have to provide the memory of the idle task, too, in a function with the name `vApplicationGetIdleTaskMemory`. If *all* objects are created in this way, no `heap_x.c` is needed at all.

## Exercises [Core]

The exercises run on the PC. Save your answers in `my-work/19-03/`. In addition, change the programs of this chapter and run them in the emulator: it is the best practice.

::: exercise 1 Milliseconds and ticks
What does this program print? This device has only 100 ticks per second.

```c file=ex1.c std=gnu17
#include <stdio.h>

#define configTICK_RATE_HZ 100
#define pdMS_TO_TICKS(ms) ((ms) * configTICK_RATE_HZ / 1000)

int main(void)
{
    const int times[] = {1000, 250, 25, 10, 5};

    for (int i = 0; i < 5; i++) {
        int ticks = pdMS_TO_TICKS(times[i]);

        printf("%d ms: %d ticks, sleeps for %d ms\n", times[i], ticks, ticks * 10);
    }
    return 0;
}
```

Which two of the five times does this device not get right? And what would have to be changed?

::: hint
Integer division cuts off everything after the point.
:::

::: solution
```output for=ex1.c
1000 ms: 100 ticks, sleeps for 1000 ms
250 ms: 25 ticks, sleeps for 250 ms
25 ms: 2 ticks, sleeps for 20 ms
10 ms: 1 ticks, sleeps for 10 ms
5 ms: 0 ticks, sleeps for 0 ms
```

25 milliseconds become 20, and 5 milliseconds become nothing at all. A task with `vTaskDelay(pdMS_TO_TICKS(5))` in its loop would never sleep here, and all less important ones would starve. Either the tick must be faster (`configTICK_RATE_HZ` 1000), or for such short times, one takes a timer of the hardware.

(With `vTaskDelay(n)`, the real pause is between n - 1 and n ticks, because the first tick can come at once. So for "at least 10 ms", one takes one tick more.)
:::
:::

::: exercise 2 From state to state
Complete `next_state`. It says which state a task has after an event. The events are the arrows of the drawing in this chapter:

| Event | Meaning |
|---|---|
| `CHOSEN` | the scheduler has chosen the task |
| `DISPLACED` | a more important task has taken the processor away |
| `DELAY` | the task has called `vTaskDelay` |
| `TIME_OVER` | the time of its `vTaskDelay` has come |
| `SUSPEND`, `RESUME` | somebody has called `vTaskSuspend` or `vTaskResume` for this task |

If the event does not fit the state, the state stays the same. In one point, the drawing is not complete: `SUSPEND` works in *every* state, not only for a running task.

```c file=ex2-start.c std=gnu17 starter
#include <stdio.h>

enum state { READY, RUNNING, BLOCKED, SUSPENDED };
enum event { CHOSEN, DISPLACED, DELAY, TIME_OVER, SUSPEND, RESUME };

static enum state next_state(enum state state, enum event event)
{
    /* TODO */
    (void)event;
    return state;
}

int main(void)
{
    static const char *const names[] = {"ready", "running", "blocked", "suspended"};
    const enum event events[] = {CHOSEN, DISPLACED, CHOSEN, DELAY, CHOSEN, TIME_OVER,
                                 SUSPEND, TIME_OVER, RESUME, CHOSEN};
    enum state state = READY;

    for (int i = 0; i < 10; i++) {
        state = next_state(state, events[i]);
        printf("%s\n", names[state]);
    }
    return 0;
}
```


::: hint
Write a `switch` over the events, and check in each case whether the present state fits.
:::

::: solution
```c file=ex2.c std=gnu17
#include <stdio.h>

enum state { READY, RUNNING, BLOCKED, SUSPENDED };
enum event { CHOSEN, DISPLACED, DELAY, TIME_OVER, SUSPEND, RESUME };

static enum state next_state(enum state state, enum event event)
{
    switch (event) {
    case CHOSEN:
        return state == READY ? RUNNING : state;
    case DISPLACED:
        return state == RUNNING ? READY : state;
    case DELAY:
        return state == RUNNING ? BLOCKED : state;
    case TIME_OVER:
        return state == BLOCKED ? READY : state;
    case SUSPEND:
        return SUSPENDED;
    case RESUME:
        return state == SUSPENDED ? READY : state;
    }
    return state;
}

int main(void)
{
    static const char *const names[] = {"ready", "running", "blocked", "suspended"};
    const enum event events[] = {CHOSEN, DISPLACED, CHOSEN, DELAY, CHOSEN, TIME_OVER,
                                 SUSPEND, TIME_OVER, RESUME, CHOSEN};
    enum state state = READY;

    for (int i = 0; i < 10; i++) {
        state = next_state(state, events[i]);
        printf("%s\n", names[state]);
    }
    return 0;
}
```

```output for=ex2.c
running
ready
running
blocked
blocked
ready
suspended
suspended
ready
running
```

The fifth event is `CHOSEN` for a blocked task. This cannot happen, so the state stays. And `TIME_OVER` does not wake a suspended task.
:::
:::

::: exercise 3 The clock that is always late
A task measures the temperature every 100 ms. Each measurement takes 7 ms. This program simulates the time. `delay` and `delay_until` do what `vTaskDelay` and `xTaskDelayUntil` do. The measurements should begin at 0, 100, 200, 300 and 400. Correct `run_measure`. Leave `main` as it is. (It sets the clock back to 0 afterwards and tries `delay_until` once, so that the last line is always the same.)

```c file=ex3-start.c std=gnu17 starter
#include <stdio.h>

static int now;                                 /* ms */

static void delay(int ms)
{
    now += ms;
}

/* Sleeps until *due + period, and moves *due along. */
static void delay_until(int *due, int period)
{
    *due += period;
    if (*due > now) {
        now = *due;
    }
}

static void measure(void)
{
    printf("measured at %d\n", now);
    now += 7;
}

static void run_measure(void)
{
    for (int i = 0; i < 5; i++) {
        measure();
        delay(100);
    }
}

int main(void)
{
    int due = 0;

    run_measure();
    now = 0;
    delay_until(&due, 1000);
    printf("end at %d\n", now);
    return 0;
}
```

::: hint
`run_measure` needs its own variable `due`, which begins with 0.
:::

::: solution
```c file=ex3.c std=gnu17
#include <stdio.h>

static int now;                                 /* ms */

/* Sleeps until *due + period, and moves *due along. */
static void delay_until(int *due, int period)
{
    *due += period;
    if (*due > now) {
        now = *due;
    }
}

static void measure(void)
{
    printf("measured at %d\n", now);
    now += 7;
}

static void run_measure(void)
{
    int due = 0;

    for (int i = 0; i < 5; i++) {
        measure();
        delay_until(&due, 100);
    }
}

int main(void)
{
    int due = 0;

    run_measure();
    now = 0;
    delay_until(&due, 1000);
    printf("end at %d\n", now);
    return 0;
}
```

```output for=ex3.c
measured at 0
measured at 100
measured at 200
measured at 300
measured at 400
end at 1000
```

The wrong version measures at 0, 107, 214, 321 and 428. After one hour, it is more than two hundred seconds behind, and nobody notices, because each single pause is right. (The compiler warns that `delay` is no longer used, so it was deleted.)
:::
:::

::: exercise 4 Will it fit?
Write `ex4.c`. It calculates in advance whether the heap is large enough for all tasks. `./ex4 HEAP` gets the size of the heap in bytes, and reads one task per line from standard input: `NAME WORDS`. A task needs WORDS × 4 bytes, rounded up to a multiple of 8, plus 88 bytes. (We ignore the 16 bytes at the end of the heap.) For `./ex4 4096` and the lines

```text
valve 128
network 600
display 256
```

it prints

```text
valve: 600 bytes, 3496 left
network: 2488 bytes, 1008 left
display: 1112 bytes, NOT ENOUGH
2 of 3 tasks fit
```

A task that does not fit takes nothing away, and the next ones are still tried. The exit status is 0 if all fit, otherwise 1. NAME has at most 15 characters, WORDS is from 1 to 100,000, and HEAP from 0 to 10,000,000. A wrong line: `line N: wrong` on stderr and exit status 2. A wrong HEAP: `Usage: ex4 HEAP` on stderr and 2. If there is no task, print `0 of 0 tasks fit`.

::: hint
Rounding up to a multiple of 8: `(bytes + 7) / 8 * 8`.
:::

::: solution
```c file=ex4.c std=gnu17 args="4096" input="valve 128\nnetwork 600\ndisplay 256\n" exit=1
#include <stdio.h>
#include <stdlib.h>

enum { EXTRA = 88 };                            /* TCB and notes of the heap */

int main(int argc, char *argv[])
{
    char line[100];
    char *end = NULL;
    long left = argc == 2 ? strtol(argv[1], &end, 10) : -1;
    int tasks = 0;
    int fit = 0;

    if (argc != 2 || end == argv[1] || *end != '\0' || left < 0 || left > 10000000) {
        fprintf(stderr, "Usage: ex4 HEAP\n");
        return 2;
    }
    while (fgets(line, sizeof line, stdin) != NULL) {
        char name[17] = "";
        char rest[2] = "";
        long words = 0;

        tasks++;
        if (sscanf(line, "%16s %ld %1s", name, &words, rest) != 2 || name[15] != '\0'
            || words < 1 || words > 100000) {
            fprintf(stderr, "line %d: wrong\n", tasks);
            return 2;
        }

        long bytes = (words * 4 + 7) / 8 * 8 + EXTRA;

        printf("%s: %ld bytes, ", name, bytes);
        if (bytes > left) {
            printf("NOT ENOUGH\n");
            continue;
        }
        left -= bytes;
        fit++;
        printf("%ld left\n", left);
    }
    printf("%d of %d tasks fit\n", fit, tasks);
    return fit == tasks ? 0 : 1;
}
```

```output for=ex4.c stream=stdout
valve: 600 bytes, 3496 left
network: 2488 bytes, 1008 left
display: 1112 bytes, NOT ENOUGH
2 of 3 tasks fit
```

```output for=ex4.c stream=stdout args="1000" input="a 1\nb 2\n" exit=0
a: 96 bytes, 904 left
b: 96 bytes, 808 left
2 of 2 tasks fit
```

```output for=ex4.c stream=stdout args="0" input="" exit=0
0 of 0 tasks fit
```

```output for=ex4.c args="1000" input="a 1\nb\n" exit=2
a 1
a: 96 bytes, 904 left
b
line 2: wrong
```

```output for=ex4.c args="x" input="" exit=2
Usage: ex4 HEAP
```

Do not forget the idle task, which FreeRTOS creates itself. It needs `configMINIMAL_STACK_SIZE` words, and one has to add it to the list by hand.
:::
:::

::: challenge 5 Play the kernel
Write `ex5.c`. It reads commands from standard input, one per line, and plays what FreeRTOS does. After each command, it prints which task is running now:

| Command | Meaning |
|---|---|
| `create NAME PRIORITY` | `xTaskCreate`. The new task is ready |
| `delay N` | the *running* task calls `vTaskDelay(N)` |
| `tick` | one tick passes |
| `suspend NAME` | `vTaskSuspend` for this task |
| `resume NAME` | `vTaskResume`. Does nothing if the task is not suspended |

For the input

```text
create log 1
create valve 3
delay 2
tick
tick
suspend valve
resume valve
```

it prints

```text
log
valve
log
log
valve
log
valve
```

If no task is ready, print `idle`. Priorities are from 1 to 100, and no two tasks have the same one. NAME has at most 15 characters, and no two tasks have the same name. N is from 1 to 1000. There are at most 20 tasks. A delayed task that is suspended forgets its delay: after `resume`, it is ready. Everything that breaks these rules, also a `delay` while `idle` is running or an unknown name, ends the program with `line N: wrong` on stderr and exit status 2. Otherwise, the exit status is 0.

::: hint
For each task: name, priority, `delay` (ticks that are left, 0 means none), and `suspended`. A task is ready if `delay` is 0 and it is not suspended.
:::

::: hint
Do not store who is running. After each command, look for the ready task with the largest priority.
:::

::: solution
```c file=ex5.c std=gnu17 input="create log 1\ncreate valve 3\ndelay 2\ntick\ntick\nsuspend valve\nresume valve\n"
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

enum { MOST = 20, NAME = 16 };

struct task {
    char name[NAME];
    int priority;
    int delay;                          /* ticks that are left */
    bool suspended;
};

static struct task tasks[MOST];
static int count;

static struct task *find(const char *name)
{
    for (int i = 0; i < count; i++) {
        if (strcmp(tasks[i].name, name) == 0) {
            return &tasks[i];
        }
    }
    return NULL;
}

static struct task *running(void)
{
    struct task *best = NULL;

    for (int i = 0; i < count; i++) {
        struct task *t = &tasks[i];

        if (t->delay == 0 && !t->suspended && (best == NULL || t->priority > best->priority)) {
            best = t;
        }
    }
    return best;
}

static bool create(const char *name, int priority)
{
    if (count == MOST || strlen(name) >= NAME || find(name) != NULL || priority < 1
        || priority > 100) {
        return false;
    }
    for (int i = 0; i < count; i++) {
        if (tasks[i].priority == priority) {
            return false;
        }
    }
    snprintf(tasks[count].name, NAME, "%s", name);
    tasks[count].priority = priority;
    count++;
    return true;
}

static bool execute(const char *line)
{
    char word[10] = "";
    char name[20] = "";
    char rest[2] = "";
    int number = 0;
    struct task *t = NULL;

    if (sscanf(line, "create %19s %d %1s", name, &number, rest) == 2) {
        return create(name, number);
    }
    if (sscanf(line, "delay %d %1s", &number, rest) == 1) {
        t = running();
        if (t == NULL || number < 1 || number > 1000) {
            return false;
        }
        t->delay = number;
        return true;
    }
    if (sscanf(line, "%9s %19s %1s", word, name, rest) == 1 && strcmp(word, "tick") == 0) {
        for (int i = 0; i < count; i++) {
            tasks[i].delay -= tasks[i].delay > 0;
        }
        return true;
    }
    t = find(name);
    if (t == NULL || rest[0] != '\0') {
        return false;
    }
    if (strcmp(word, "suspend") == 0) {
        t->suspended = true;
        t->delay = 0;
        return true;
    }
    if (strcmp(word, "resume") == 0) {
        t->suspended = false;
        return true;
    }
    return false;
}

int main(void)
{
    char line[100];

    for (int number = 1; fgets(line, sizeof line, stdin) != NULL; number++) {
        if (!execute(line)) {
            fprintf(stderr, "line %d: wrong\n", number);
            return 2;
        }

        const struct task *t = running();

        printf("%s\n", t == NULL ? "idle" : t->name);
    }
    return 0;
}
```

```output for=ex5.c stream=stdout
log
valve
log
log
valve
log
valve
```

```output for=ex5.c stream=stdout input="tick\ncreate a 5\nsuspend a\ntick\nresume a\ndelay 3\nresume a\n" exit=0
idle
a
idle
idle
a
idle
idle
```

```output for=ex5.c input="create a 5\ncreate b 5\n" exit=2
create a 5
a
create b 5
line 2: wrong
```

```output for=ex5.c input="delay 1\n" exit=2
delay 1
line 1: wrong
```

```output for=ex5.c input="create a 5\nsuspend b\n" exit=2
create a 5
a
suspend b
line 2: wrong
```

Note the third line of the first example. Directly after `create valve 3`, the valve runs, because it is more important than `log`. In the real FreeRTOS, it is the same, if the scheduler has already been started: `xTaskCreate` does not even return to the less important task before the new one has run.
:::
:::

## Quiz [Core]

```quiz
Q: A task calls `vTaskDelay(10)`. In which state is it then?
- [ ] ready :: Then it could run at once.
- [x] blocked :: Yes. It waits for a time and needs no processor.
- [ ] suspended :: This happens only with `vTaskSuspend`, and it has no end by itself.
why: Blocked means waiting for a time or an event.

Q: `xTaskCreate(run, "x", 256, NULL, 1, NULL)`. How large is the stack?
- [ ] 256 bytes :: The number is not in bytes.
- [x] 1024 bytes :: Yes. 256 words with 4 bytes each.
- [ ] 256 kilobytes :: No chip of this kind has so much RAM.
why: Stacks are counted in words, but `configTOTAL_HEAP_SIZE` in bytes.

Q: Which task runs, if both are ready?
- [ ] the one with priority 1, because 1 is more important than 4 :: This is how the NVIC counts.
- [x] the one with priority 4 :: Yes. For FreeRTOS tasks, the larger number wins.
- [ ] both take turns :: Only if they have the same priority.
why: Zephyr and the NVIC count the other way round. Always look it up.

Q: Which file must be replaced if the project moves to a RISC-V chip?
- [ ] `tasks.c` :: It contains only plain C, and is the same for all processors.
- [x] `port.c` :: Yes. There is everything that depends on the core.
- [ ] all your tasks :: They do not notice.
why: The kernel is divided into a common part and a port.

Q: A task should measure exactly every 100 ms. Which function is right?
- [ ] `vTaskDelay`, because it is simpler :: The time for the work is added in each round.
- [ ] `vTaskSuspend` :: Then somebody else would have to wake it.
- [x] `xTaskDelayUntil` :: Yes. It counts from the last planned time.
why: A pause is not a period.
```

::: summary
- FreeRTOS is a kernel of a few C files, a port for your processor, and a `FreeRTOSConfig.h` that you write yourself.
- `configASSERT` finds most mistakes in using it. Always define it.
- `xTaskCreate(function, name, words, parameter, priority, &handle)`. Check for `pdPASS`.
- The parameter of a task must live as long as the task.
- Running, ready, blocked, suspended. Blocked tasks need no processor time.
- `vTaskDelay` for a pause, `xTaskDelayUntil` for a period. Times with `pdMS_TO_TICKS`.
- Larger numbers are more important for FreeRTOS tasks.
- Zephyr is a whole system with drivers, FreeRTOS is a kernel.

| You see | Think of |
|---|---|
| nothing at all | names of the three handlers, heap too small |
| "FreeRTOS complains" | look at the named line in the source |
| a task gets wrong data | its parameter was a local variable |
| a task is missing | `xTaskCreate` failed, nobody looked |
:::

We gave the valve priority 3, the buttons 2 and the display 1, and it worked. But was this the right order? And how can you be sure, before the device is built, that all three will *always* be in time? The next chapter shows how to calculate it.
