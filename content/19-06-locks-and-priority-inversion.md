# Locks and priority inversion

On 4 July 1997, the space probe Pathfinder landed on Mars, with a small rover on board. The pictures went around the world. A few days later, the computer of the lander began to restart by itself, again and again. Each time, the work of the rest of the day was lost and had to wait until the next day.

The software ran on an RTOS, with many tasks. Three of them are important for this story:

| Task | Priority | What it did |
|---|---|---|
| distribution of data | high | brought data to all others, many times per second, and had to be finished in time |
| communication and others | middle | long work, sometimes for many milliseconds |
| weather station | low | measured wind and air pressure, now and then |

The first one and the last one used the same storage for data. So that they would not disturb each other, there was a lock: whoever had it could use the storage, and the other one had to wait. The weather station held the lock only for a very short time. What could go wrong?

One day, the following happened. The weather station had the lock. Just then, the distribution wanted it, and had to wait, as planned. But before the weather station could give it back, a task of *middle* priority woke up. It was more important than the weather station, so it interrupted it, and it worked for a long time. Now the unimportant weather station waited for the middle task, and the most important task of all waited for the weather station.

Another task checked regularly whether the distribution had finished its work in time. It had not. So it did what it was made for: it restarted the computer.

On the Earth, the team tried the same software on a copy of the lander, and recorded every change of a task. After about 18 hours, they had caught the mistake. The repair consisted of changing one setting of the lock from "off" to "on". (What this setting does, you will see in this chapter.) They sent it to Mars, and the restarts were over.

In this chapter, you build the same mistake on our board, with three similar tasks, and repair it with a single word.

::: goals
- Protect a common thing with a mutex
- Explain what a semaphore is, and what it is not
- Recognise priority inversion, and say why priority inheritance helps
- Avoid deadlocks with a fixed order
- Decide when no lock is needed at all
:::

## A key for one [Core]

Two tasks with the same priority print a line each. The serial port is slow here: after each word, the task sleeps for one tick, as a real driver would do:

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
    "$KERNEL/tasks.c" "$KERNEL/queue.c" "$KERNEL/list.c" "$PORT/port.c" "$KERNEL/portable/MemMang/heap_4.c" \
    -o $name.elf
```

```c file=lines.c part
#include "FreeRTOS.h"
#include "say.h"
#include "semphr.h"
#include "task.h"

static SemaphoreHandle_t port;                  /* whoever has it may print */

static void say_line(const char *text)
{
    if (USE_LOCK) {
        xSemaphoreTake(port, portMAX_DELAY);
    }
    for (const char *p = text; *p != '\0'; p++) {
        const char one[2] = {*p, '\0'};

        say(one);
        if (*p == ' ') {
            vTaskDelay(1);                      /* a slow port */
        }
    }
    if (USE_LOCK) {
        xSemaphoreGive(port);
    }
}

static void run_talker(void *context)
{
    say_line(context);
    vTaskDelay(portMAX_DELAY);                  /* sleeps forever */
}

static void run_end(void *context)
{
    (void)context;
    vTaskDelay(pdMS_TO_TICKS(100));             /* by then, both are finished */
    stop();
}

int main(void)
{
    static char first[] = "the door is open\n";
    static char second[] = "21 degrees outside\n";

    port = xSemaphoreCreateMutex();
    if (port == NULL || xTaskCreate(run_talker, "first", 128, first, 1, NULL) != pdPASS
        || xTaskCreate(run_talker, "second", 128, second, 1, NULL) != pdPASS
        || xTaskCreate(run_end, "end", 128, NULL, 1, NULL) != pdPASS) {
        say("not enough memory\n");
        return 1;
    }
    vTaskStartScheduler();
    return 1;
}
```

(`USE_LOCK` is defined on the command line, so that we can see both cases.)

```console needs="qemu-system-arm FreeRTOS" timeout=60 setup="board() { timeout 20 qemu-system-arm -M mps2-an385 -display none -monitor none -serial stdio -semihosting -icount shift=5 $@; }"
$ bash build.sh lines -DUSE_LOCK=0
$ board -kernel lines.elf
the 21 door degrees is outside
open
$ bash build.sh lines -DUSE_LOCK=1
$ board -kernel lines.elf
the door is open
21 degrees outside
```

Without the lock, the scheduler changes after each word, and the two sentences are woven into each other. With the lock, one line is finished before the other one begins. (Why does the second task come first? Both have the same priority. In this case, FreeRTOS begins with the one that was created last. Never rely on such an order.)

The lock is a **mutex** (from *mutual exclusion*). You know it from [Threads](13-11-threads.md). In FreeRTOS, it is used like this:

| Function | What it does |
|---|---|
| `xSemaphoreCreateMutex()` | creates a mutex that is free. Returns a handle, or `NULL` |
| `xSemaphoreTake(mutex, ticks)` | takes it. If somebody else has it, the task sleeps until it is free, or until the time is over. Returns `pdTRUE` if the task has it now, and `pdFALSE` if the time is over |
| `xSemaphoreGive(mutex)` | gives it back. Whoever waits for it is woken up |

The header is `semphr.h`. The part between `Take` and `Give` is the **critical section** of this mutex. Unlike a section with locked interrupts, it stops only those who want the *same* mutex. All others go on.

::: mental-model The key on the hook
A petrol station has one toilet, and one key that hangs on a hook. Whoever wants to go in takes the key. If the hook is empty, you wait until somebody brings the key back. Nobody checks whether you really go in only with the key. It works because everybody keeps to it.

**Where this breaks down:** a person in front of the empty hook can see who is inside, and knock. A task can only wait. And the lock does not know what it protects. This is known only to you, so write it into a comment beside the handle.
:::

## Counting: semaphores [Core]

Sometimes, a thing exists more than once. There are two charging stations and four cars. A **semaphore** is a counter at which one can sleep. `Take` makes it smaller by one. If it is already 0, the task waits. `Give` makes it larger by one, and wakes up somebody who waits.

```c file=rooms.c part
#include "FreeRTOS.h"
#include "say.h"
#include "semphr.h"
#include "task.h"

enum { CARS = 4, PLACES = 2 };

static SemaphoreHandle_t free_places;
static SemaphoreHandle_t port;
static uint32_t finished;                       /* only while holding port */

static void report(uint32_t car, const char *what)
{
    xSemaphoreTake(port, portMAX_DELAY);
    say_number(what, car);
    xSemaphoreGive(port);
}

static void run_car(void *context)
{
    const uint32_t *number = context;

    xSemaphoreTake(free_places, portMAX_DELAY);         /* one place less */
    report(*number, "charging begins, car");
    vTaskDelay(pdMS_TO_TICKS(100 + 10 * *number));
    report(*number, "  charging ends, car");
    xSemaphoreGive(free_places);                        /* one place more */
    xSemaphoreTake(port, portMAX_DELAY);
    finished++;
    if (finished == CARS) {
        stop();
    }
    xSemaphoreGive(port);
    vTaskDelay(portMAX_DELAY);
}

int main(void)
{
    static const uint32_t numbers[CARS] = {1, 2, 3, 4};

    free_places = xSemaphoreCreateCounting(PLACES, PLACES);
    port = xSemaphoreCreateMutex();
    if (free_places == NULL || port == NULL) {
        return 1;
    }
    for (int i = 0; i < CARS; i++) {
        if (xTaskCreate(run_car, "car", 128, (void *)&numbers[i],
                        (UBaseType_t)(CARS - i), NULL) != pdPASS) {
            say("not enough memory\n");
            return 1;
        }
    }
    vTaskStartScheduler();
    return 1;
}
```

```console needs="qemu-system-arm FreeRTOS" timeout=60 setup="board() { timeout 20 qemu-system-arm -M mps2-an385 -display none -monitor none -serial stdio -semihosting -icount shift=5 $@; }"
$ bash build.sh rooms
$ board -kernel rooms.elf
charging begins, car 1
charging begins, car 2
  charging ends, car 1
charging begins, car 3
  charging ends, car 2
charging begins, car 4
  charging ends, car 3
  charging ends, car 4
```

(The cars have the priorities 4 to 1 here, only so that they arrive in the order of their numbers. `UBaseType_t` is the type of a priority.)

There are never more than two cars charging at the same time. As soon as one is finished, the next one begins. `xSemaphoreCreateCounting(2, 2)` means: at most 2, and 2 at the beginning.

A semaphore that only knows 0 and 1 is called a **binary semaphore**. At first sight, it looks exactly like a mutex. But they are made for different things:

| | Mutex | Binary semaphore |
|---|---|---|
| Question | who may use this thing? | has something happened? |
| Who gives it back? | always the task that has taken it | anybody, usually *another* task or an interrupt handler |
| At the beginning | free | empty: nothing has happened yet |
| Knows its owner | yes | no |

With a binary semaphore, a handler tells a task: "wake up, there is something to do". You will see this in the next chapter. It is a signal. As a lock, it seems to work as well. The Pathfinder shows what is missing.

## The Pathfinder on our board [Core]

Now we do on purpose what one should not do, and use a *binary semaphore* as a lock. `xSemaphoreCreateBinary` creates one. At first, it is empty, so `main` gives it once: "the bus is free".

There are three tasks, as on the Pathfinder. `low` plays the weather station, `middle` the communication, and `high` the distribution of data. `low` holds the bus for 5 milliseconds. `high` wants it at 2. `middle` does not need the bus at all, but has a lot to do from 3 on:

```c file=inversion.c part
#include <stdbool.h>

#include "FreeRTOS.h"
#include "say.h"
#include "semphr.h"
#include "task.h"

#ifndef CREATE
#define CREATE xSemaphoreCreateBinary           /* BROKEN - do not copy */
#endif

static SemaphoreHandle_t bus;

/* Busy for about so many milliseconds of its own time. Measured in QEMU. */
static void work(uint32_t ms)
{
    for (volatile uint32_t i = 0; i < ms * 4600; i++) {
        /* busy */
    }
}

/* The weather station: not important. Uses the bus for 5 ms. */
static void run_low(void *context)
{
    (void)context;
    xSemaphoreTake(bus, portMAX_DELAY);
    say_number("low:    has the bus at", xTaskGetTickCount());
    work(5);
    say_number("low:    gives it back at", xTaskGetTickCount());
    xSemaphoreGive(bus);
    vTaskDelay(portMAX_DELAY);
}

/* The communication: works for a long time, and does not need the bus. */
static void run_middle(void *context)
{
    (void)context;
    vTaskDelay(pdMS_TO_TICKS(3));
    say_number("middle: begins at", xTaskGetTickCount());
    work(100);
    say_number("middle: ends at", xTaskGetTickCount());
    vTaskDelay(portMAX_DELAY);
}

/* The distribution of data: important. Needs the bus for a moment. */
static void run_high(void *context)
{
    (void)context;
    vTaskDelay(pdMS_TO_TICKS(2));
    say_number("high:   wants the bus at", xTaskGetTickCount());
    xSemaphoreTake(bus, portMAX_DELAY);
    say_number("high:   has it at", xTaskGetTickCount());
    xSemaphoreGive(bus);
    vTaskDelay(pdMS_TO_TICKS(200));
    stop();
}

int main(void)
{
    bus = CREATE();
    if (bus == NULL || xTaskCreate(run_low, "low", 128, NULL, 1, NULL) != pdPASS
        || xTaskCreate(run_middle, "middle", 128, NULL, 2, NULL) != pdPASS
        || xTaskCreate(run_high, "high", 128, NULL, 3, NULL) != pdPASS) {
        say("not enough memory\n");
        return 1;
    }
    xSemaphoreGive(bus);                        /* free. (A mutex already is.) */
    vTaskStartScheduler();
    return 1;
}
```

```console needs="qemu-system-arm FreeRTOS" timeout=60 setup="board() { timeout 20 qemu-system-arm -M mps2-an385 -display none -monitor none -serial stdio -semihosting -icount shift=5 $@; }"
$ bash build.sh inversion
$ board -kernel inversion.elf
low:    has the bus at 0
high:   wants the bus at 2
middle: begins at 3
middle: ends at 106
low:    gives it back at 108
high:   has it at 108
```

`high` wanted the bus at 2 and got it at 108. It is the most important task, and it had to wait for more than 100 milliseconds. The lock itself was only held for 5 milliseconds of work.

```timeline alt="Without inheritance: low runs from 0 to 3 and has the bus, middle runs from 3 to 106, low runs from 106 to 108, and only then high runs."
unit: ms
high | 2-3 wants the bus, 108-110 has it
middle | 3-106 works for a long time
low | 0-3 has the bus, 106-108 finishes
```

(At 2 and at 108, `high` runs only for an instant, too short to be drawn. At 2, it asks for the bus and goes to sleep again, and `low` goes on until 3. `middle` ends at 106 and not at 103, because the ticks also take a little time.)

Look at who waits for whom. `high` waits for `low`, because `low` has the bus. This is planned. `low` waits for `middle`, because `middle` is more important. This is also correct. But together, it means that `high` waits for `middle`, although it is more important, and the two have nothing to do with each other. The order of the priorities is turned round. This is called **priority inversion**.

The worst thing about it: nobody can say how long it will take. It does not depend on how long `low` holds the lock. It depends on how much all tasks in the middle have to do. So no calculation from the [Will it meet its deadline?](19-04-will-it-meet-its-deadline.md) is right any more.

### One word

`CREATE` in this program is a macro. Now we set it to `xSemaphoreCreateMutex`, and change nothing else:

```console needs="qemu-system-arm FreeRTOS" timeout=60 setup="board() { timeout 20 qemu-system-arm -M mps2-an385 -display none -monitor none -serial stdio -semihosting -icount shift=5 $@; }"
$ bash build.sh inversion -DCREATE=xSemaphoreCreateMutex
$ board -kernel inversion.elf
low:    has the bus at 0
high:   wants the bus at 2
low:    gives it back at 5
high:   has it at 5
middle: begins at 5
middle: ends at 108
```

`high` gets the bus at 5. What has happened?

A mutex knows who has it. When `high` begins to wait at 2, FreeRTOS sees that `low` has the mutex, and lifts `low` up to the priority of `high`, for as long as it holds it. This is called **priority inheritance**. `middle` wakes up at 3, but now, `low` is more important. So `low` finishes its 5 milliseconds, gives the mutex back, and falls down to its old priority at once. Then `high` runs, and then `middle`.

The waiting time is now the length of the critical section of `low`, and no more. This is the "longest lock" of our formula. One can calculate with it again.

On the Pathfinder, the lock was a real mutex. But the RTOS used there (VxWorks) has a setting for each mutex that says whether it inherits, and here, it was switched off. So it behaved like our binary semaphore. In FreeRTOS, there is no such setting. A mutex always inherits, and a binary semaphore never does. So choosing the right one of the two is the same decision.

::: bug-story What the team wrote about it
Glenn Reeves, who led the software team, described the case later. Two details are remarkable.

First, the mistake had been seen before the start. On the Earth, there had been one or two restarts that nobody could explain. The team could not make them happen again. There was a lot to do before the start, and so the question remained open. This is a lesson for everybody: a mistake that has appeared once is there, also if it does not come back for weeks.

Second, the recording of all task changes was built into the software that flew to Mars. It would have been usual to remove such test tools before the start. The team left them in, on the principle that one should test what one flies, and fly what one has tested. Without them, it would have taken far longer than 18 hours.
:::

## Two locks: the deadly embrace [Core]

The logger takes the bus first, and then the memory card. The updater takes the card first, and then the bus:

```c file=dead.c part
#include "FreeRTOS.h"
#include "say.h"
#include "semphr.h"
#include "task.h"

static SemaphoreHandle_t bus;
static SemaphoreHandle_t card;

/* BROKEN - do not copy: the two tasks take the locks in a different order. */
static void run_logger(void *context)
{
    (void)context;
    xSemaphoreTake(bus, portMAX_DELAY);
    say("logger: has the bus\n");
    vTaskDelay(1);
    xSemaphoreTake(card, portMAX_DELAY);
    say("logger: has both\n");
    vTaskDelay(portMAX_DELAY);
}

static void run_updater(void *context)
{
    (void)context;
    xSemaphoreTake(card, portMAX_DELAY);
    say("updater: has the card\n");
    vTaskDelay(1);
    xSemaphoreTake(bus, portMAX_DELAY);
    say("updater: has both\n");
    vTaskDelay(portMAX_DELAY);
}

static void run_watcher(void *context)
{
    (void)context;
    vTaskDelay(pdMS_TO_TICKS(1000));
    say("a second later: nothing\n");
    stop();
}

int main(void)
{
    bus = xSemaphoreCreateMutex();
    card = xSemaphoreCreateMutex();
    if (bus == NULL || card == NULL
        || xTaskCreate(run_logger, "logger", 128, NULL, 1, NULL) != pdPASS
        || xTaskCreate(run_updater, "updater", 128, NULL, 1, NULL) != pdPASS
        || xTaskCreate(run_watcher, "watcher", 128, NULL, 2, NULL) != pdPASS) {
        say("not enough memory\n");
        return 1;
    }
    vTaskStartScheduler();
    return 1;
}
```

```console needs="qemu-system-arm FreeRTOS" timeout=60 setup="board() { timeout 20 qemu-system-arm -M mps2-an385 -display none -monitor none -serial stdio -semihosting -icount shift=5 $@; }"
$ bash build.sh dead
$ board -kernel dead.elf
logger: has the bus
updater: has the card
a second later: nothing
```

The two pauses of one tick make sure that each task gets its first lock before the other one asks for its second. Without them, it would go well nearly always, and this is what makes the mistake so unpleasant.

Now each one has what the other one wants, and waits for what the other one has. No task will ever give anything back. This is a **deadlock**, as with the philosophers in [Waiting and deadlock](13-12-threads-working-together.md).

On a device, a deadlock is especially unpleasant. All other tasks go on. The display still shows the time, the LED still blinks. Only the logger and the updater are silent. If the task that feeds the watchdog is not one of the two, nobody notices.

There are three remedies, and the first one is the best:

1. **A fixed order.** Write down in one place: "first the bus, then the card". If *all* tasks keep to it, a circle is impossible. Whoever only needs the card takes only the card.
2. **Never hold two at once.** Copy the data out of the first thing, give its lock back, and only then take the second one.
3. **Wait with a limit.** `xSemaphoreTake(card, pdMS_TO_TICKS(100))`. If it does not work, give back everything, report it, and try again later. This does not prevent the mistake, but the device does not stand still forever.

```flow alt="Two tasks in a circle: the logger has the bus and waits for the card, the updater has the card and waits for the bus."
Logger has the bus -waits for-> Card
Card -belongs to-> Updater
Updater -waits for-> Bus
Bus -belongs to-> Logger has the bus
```

## Do you need the lock? [Core]

Each lock is a place at which a task can stand still. Before you create one, ask whether it can be done without:

| Situation | Better than a mutex |
|---|---|
| several tasks print | a gatekeeper task with a queue |
| a task passes values on | a queue |
| only the newest value counts | a queue with one place and `xQueueOverwrite` |
| one 32-bit number, *one* task writes, others read | `volatile`, because the access is indivisible |
| two or three variables for a few instructions | `taskENTER_CRITICAL()` and `taskEXIT_CRITICAL()` |

The last line is the critical section that you know from `critical.h`, in the version of FreeRTOS. It locks interrupts, so it also works between tasks and handlers. But it holds up everybody, so it is only for a few instructions. A mutex is for longer things, such as a transfer over a bus.

And if it must be a mutex, then make the section as short as possible. Prepare everything before it, and evaluate everything after it.

## Common mistakes [Core]

::: mistake The way out without giving back
**What you see:** the device works. After the first reading error of the sensor, sometimes days later, everything that uses the bus stands still.

```c
/* BROKEN - do not copy */
bool read_sensor(int *value)
{
    xSemaphoreTake(bus, portMAX_DELAY);
    if (!i2c_read(SENSOR, value)) {
        return false;                   /* and the bus stays locked */
    }
    xSemaphoreGive(bus);
    return true;
}
```

**Why:** on the way with the error, `xSemaphoreGive` is missing. No tool complains. The mutex belongs to this task forever.

```c
bool read_sensor(int *value)
{
    bool ok = false;

    xSemaphoreTake(bus, portMAX_DELAY);
    ok = i2c_read(SENSOR, value);
    xSemaphoreGive(bus);
    return ok;
}
```

**How to avoid it:** between `Take` and `Give`, there is no `return`, no `break` out of the section, and no `goto`. One entrance, one exit. The best way is one small function per device in which both calls stand, and nobody else touches the mutex.
:::

::: mistake A mutex in an interrupt handler
**What you see:** "FreeRTOS complains", or a device that stands still.

**Why:** a handler cannot sleep. If the mutex is taken, the handler would have to wait for a task, but no task can run as long as the handler is running. And a mutex belongs to a *task*, so inheritance makes no sense for a handler.

**How to avoid it:** a handler never takes a mutex. It puts the data into a queue or wakes up a task, and the task takes the mutex.
:::

More mistakes, in one line each:

- `vTaskDelay` or waiting for a queue while holding a mutex. All others wait along. (`lines.c` does it, to play a slow port. For a port that is really so slow, a gatekeeper would be better.)
- The same task takes a normal mutex twice, for example in a function that calls another one. It waits for itself. (See the end of the chapter.)
- One mutex for everything. Then the display waits because somebody reads the clock.
- Two mutexes for the same data, one in each file. Then it is as if there were none.
- A binary semaphore as a lock. No inheritance, and a wrong `Give` by another task is not noticed.

::: tip Give the lock a time limit, always
Many teams forbid `portMAX_DELAY` for mutexes. If a bus is normally free after 5 milliseconds, then a waiting time of 100 is a sure sign of a mistake. With `configASSERT(xSemaphoreTake(bus, pdMS_TO_TICKS(100)) == pdTRUE)`, a deadlock during development becomes a message with a file and a line, in place of silence.
:::

::: in-firmware Hidden locks
Some locks you do not see. `printf` and `malloc` of the C library have locks of their own, if they are prepared for an RTOS at all. (With newlib, these are the functions `__malloc_lock` and `__malloc_unlock` from [A small C library](16-11-a-small-c-library.md).) If they are not prepared, two tasks may destroy the heap together. Drivers of the chip makers sometimes contain a flag "I am busy", and *refuse* the second call with an error, in place of waiting. So before several tasks use a library, look in its documentation for the words "thread-safe" or "reentrant".
:::

::: wondering
**Does inheritance solve everything?** No. It limits the waiting to the critical sections, but these waiting times remain. If a task needs three mutexes, it can be held up three times. And against a deadlock, inheritance does not help at all.

**Why not simply switch the scheduler off during the access?** This is possible with `vTaskSuspendAll()`. Then no other task runs at all, also none that has nothing to do with the bus. For a few microseconds, this is all right. For 5 milliseconds, it would hold up every task of the device, also those with the shortest deadlines.

**Why does the binary semaphore not simply inherit as well?** It does not know who will give it back. If it is a handler, there is no task whose priority could be raised.
:::

## The same key twice [Deeper]

Sometimes, a function that holds the mutex must call another one that also takes it. For this, there is the *recursive mutex*: `xSemaphoreCreateRecursiveMutex`, with `xSemaphoreTakeRecursive` and `xSemaphoreGiveRecursive`. It counts how many times its owner has taken it, and becomes free only when it has been given back as many times.

It is convenient, but often a sign that the borders in the program are not clear. The usual way without it: divide the module into outer functions that take the mutex and then call an inner function, and inner functions that expect that it is already taken. For example, `card_write` takes the mutex, and `card_write_locked` may be called only if one already has it.

## The priority ceiling [Expert]

Inheritance acts only when somebody already waits. There is a stricter method: each mutex gets a fixed priority, the highest one of all tasks that ever use it. Whoever takes it has this priority at once, for as long as they hold it. This is called the *immediate priority ceiling* protocol.

It has two pleasant properties on a processor with one core. A task is held up *at most once*, at its very beginning. And a deadlock is impossible, as long as nobody sleeps while holding a lock: until it is given back, no task that might want the same one runs at all. In return, one must know all users of each lock in advance. FreeRTOS does not offer it, but some systems for cars do (OSEK, AUTOSAR), and so does POSIX, with `PTHREAD_PRIO_PROTECT`.

For interrupt handlers, you already know the same idea: with `BASEPRI` from [chapter 18-01](18-01-the-interrupt-controller.md), one locks all handlers up to the most important one that uses the data.

## Exercises [Core]

The exercises run on the PC. Save your answers in `my-work/19-06/`.

::: exercise 1 Count along
What does this program print? `take` returns 0 if the semaphore is at 0. (A real task would sleep here.)

```c file=ex1.c std=gnu17
#include <stdio.h>

enum { MOST = 2 };

static int count = MOST;

static int take(void)
{
    if (count == 0) {
        return 0;
    }
    count--;
    return 1;
}

static int give(void)
{
    if (count == MOST) {
        return 0;
    }
    count++;
    return 1;
}

int main(void)
{
    const char *actions = "ttgtttggg";          /* t: take, g: give */

    for (const char *p = actions; *p != '\0'; p++) {
        int ok = *p == 't' ? take() : give();

        printf("%c %s, count %d\n", *p, ok ? "ok" : "no", count);
    }
    return 0;
}
```

::: hint
Write the count beside each letter. It never becomes less than 0 and never more than 2.
:::

::: solution
```output for=ex1.c
t ok, count 1
t ok, count 0
g ok, count 1
t ok, count 0
t no, count 0
t no, count 0
g ok, count 1
g ok, count 2
g no, count 2
```

The fifth and the sixth letter want something that is not there. The last `g` gives back more than there was in the first place. This is a mistake in the program, and the semaphore refuses it.
:::
:::

::: exercise 2 A mutex that knows its owner
Complete `mutex_take` and `mutex_give`. `owner` is the number of the task that has the mutex, or `NOBODY`. Both functions return `false` if it does not work: `take` if anybody has it, also the same task, and `give` if it does not belong to this task.

```c file=ex2-start.c std=gnu17 starter
#include <stdbool.h>
#include <stdio.h>

enum { NOBODY = -1 };

struct mutex {
    int owner;
};

static bool mutex_take(struct mutex *m, int task)
{
    /* TODO */
    (void)m;
    (void)task;
    return true;
}

static bool mutex_give(struct mutex *m, int task)
{
    /* TODO */
    (void)m;
    (void)task;
    return true;
}

static void show(const char *what, bool ok, const struct mutex *m)
{
    printf("%s: %s, owner %d\n", what, ok ? "ok" : "refused", m->owner);
}

int main(void)
{
    struct mutex m = {.owner = NOBODY};

    show("1 takes", mutex_take(&m, 1), &m);
    show("2 takes", mutex_take(&m, 2), &m);
    show("2 gives", mutex_give(&m, 2), &m);
    show("1 takes again", mutex_take(&m, 1), &m);
    show("1 gives", mutex_give(&m, 1), &m);
    show("1 gives again", mutex_give(&m, 1), &m);
    show("2 takes", mutex_take(&m, 2), &m);
    return 0;
}
```

::: hint
Both functions consist of one check, one assignment and one `return true`.
:::

::: solution
```c file=ex2.c std=gnu17
#include <stdbool.h>
#include <stdio.h>

enum { NOBODY = -1 };

struct mutex {
    int owner;
};

static bool mutex_take(struct mutex *m, int task)
{
    if (m->owner != NOBODY) {
        return false;
    }
    m->owner = task;
    return true;
}

static bool mutex_give(struct mutex *m, int task)
{
    if (m->owner != task) {
        return false;
    }
    m->owner = NOBODY;
    return true;
}

static void show(const char *what, bool ok, const struct mutex *m)
{
    printf("%s: %s, owner %d\n", what, ok ? "ok" : "refused", m->owner);
}

int main(void)
{
    struct mutex m = {.owner = NOBODY};

    show("1 takes", mutex_take(&m, 1), &m);
    show("2 takes", mutex_take(&m, 2), &m);
    show("2 gives", mutex_give(&m, 2), &m);
    show("1 takes again", mutex_take(&m, 1), &m);
    show("1 gives", mutex_give(&m, 1), &m);
    show("1 gives again", mutex_give(&m, 1), &m);
    show("2 takes", mutex_take(&m, 2), &m);
    return 0;
}
```

```output for=ex2.c
1 takes: ok, owner 1
2 takes: refused, owner 1
2 gives: refused, owner 1
1 takes again: refused, owner 1
1 gives: ok, owner -1
1 gives again: refused, owner -1
2 takes: ok, owner 2
```

(In `main`, `mutex_take(...)` and `&m` are arguments of the same call. The order in which they are evaluated does not matter here, because `show` reads `m->owner` only afterwards, through the pointer.)

In a real RTOS, both functions run in a critical section, and "refused" for `take` means: put this task on the waiting list.
:::
:::

::: exercise 3 The bus that stays locked
After the second reading, this program can no longer read anything. The sensor delivers an error once, and this must not block the bus. The output should be `21`, `error`, `23`, `24`, one per line. Correct `read_sensor`.

```c file=ex3-start.c std=gnu17 starter
#include <stdbool.h>
#include <stdio.h>

static bool locked;

static bool take(void)
{
    bool ok = !locked;

    locked = true;
    return ok;
}

static void give(void)
{
    locked = false;
}

/* Plays a sensor. The second reading fails. */
static bool sensor(int *value)
{
    static int reading = 20;

    reading++;
    *value = reading;
    return reading != 22;
}

static bool read_sensor(int *value)
{
    if (!take()) {
        printf("the bus is locked\n");
        return false;
    }
    if (!sensor(value)) {
        return false;
    }
    give();
    return true;
}

int main(void)
{
    for (int i = 0; i < 4; i++) {
        int value = 0;

        if (read_sensor(&value)) {
            printf("%d\n", value);
        } else {
            printf("error\n");
        }
    }
    return 0;
}
```

::: hint
Store the result of `sensor` in a variable, give the bus back, and return the result only then.
:::

::: solution
```c file=ex3.c std=gnu17
#include <stdbool.h>
#include <stdio.h>

static bool locked;

static bool take(void)
{
    bool ok = !locked;

    locked = true;
    return ok;
}

static void give(void)
{
    locked = false;
}

/* Plays a sensor. The second reading fails. */
static bool sensor(int *value)
{
    static int reading = 20;

    reading++;
    *value = reading;
    return reading != 22;
}

static bool read_sensor(int *value)
{
    bool ok = false;

    if (!take()) {
        printf("the bus is locked\n");
        return false;
    }
    ok = sensor(value);
    give();
    return ok;
}

int main(void)
{
    for (int i = 0; i < 4; i++) {
        int value = 0;

        if (read_sensor(&value)) {
            printf("%d\n", value);
        } else {
            printf("error\n");
        }
    }
    return 0;
}
```

```output for=ex3.c
21
error
23
24
```

The first `return false` may stay, because there, the bus has not been taken.
:::
:::

::: exercise 4 Who held it for how long?
For the calculation of response times, you need the longest critical section of each lock. A device has recorded every `take` and `give`. Write `ex4.c`. It reads lines of the form `TICK TASK take LOCK` or `TICK TASK give LOCK` from standard input. For

```text
0 low take bus
5 low give bus
6 high take bus
7 high give bus
8 low take card
20 low give card
```

it prints one line for each lock, in the order in which they first appear:

```text
bus: 2 times, longest 5 by low
card: 1 times, longest 12 by low
```

If two sections are equally long, the first one counts. The recording must make sense. If not, print one of these messages on stderr, and end with exit status 1:

- `line N: LOCK belongs to TASK` if somebody takes a lock that is not free, or gives back a lock that belongs to somebody else. (TASK is the present owner.)
- `line N: LOCK is free` if somebody gives back a lock that nobody has.
- `TASK still has LOCK` if, at the end, a lock has not been given back. Only the first such lock is reported.

In these cases, no other line is printed. TICK is from 0 to 1,000,000,000 and never becomes smaller. TASK and LOCK have at most 15 characters, and there are at most 20 locks. For a line that does not have this form, or breaks one of these limits: `line N: wrong` on stderr and exit status 2.

::: hint
One structure per lock: name, owner (an empty text means free), since when, how many times, the longest time, and by whom.
:::

::: solution
```c file=ex4.c std=gnu17 input="0 low take bus\n5 low give bus\n6 high take bus\n7 high give bus\n8 low take card\n20 low give card\n"
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

enum { MOST = 20, NAME = 17 };                  /* one more than allowed, to notice it */

struct lock {
    char name[NAME];
    char owner[NAME];                           /* empty: free */
    long since;
    int times;
    long longest;
    char by[NAME];
};

static struct lock locks[MOST];
static int count;

/* The lock with this name. If there is none, a new one. NULL: too many. */
static struct lock *find(const char *name)
{
    for (int i = 0; i < count; i++) {
        if (strcmp(locks[i].name, name) == 0) {
            return &locks[i];
        }
    }
    if (count == MOST) {
        return NULL;
    }
    snprintf(locks[count].name, NAME, "%s", name);
    locks[count].longest = -1;
    count++;
    return &locks[count - 1];
}

int main(void)
{
    char line[200];
    long before = 0;

    for (int number = 1; fgets(line, sizeof line, stdin) != NULL; number++) {
        char task[NAME] = "";
        char action[6] = "";
        char name[NAME] = "";
        char rest[2] = "";
        long tick = 0;
        struct lock *k = NULL;

        if (sscanf(line, "%ld %16s %5s %16s %1s", &tick, task, action, name, rest) != 4
            || strlen(task) > 15 || strlen(name) > 15 || tick < before || tick > 1000000000
            || (strcmp(action, "take") != 0 && strcmp(action, "give") != 0)
            || (k = find(name)) == NULL) {
            fprintf(stderr, "line %d: wrong\n", number);
            return 2;
        }
        before = tick;

        bool take = action[0] == 't';

        if (!take && k->owner[0] == '\0') {
            fprintf(stderr, "line %d: %s is free\n", number, name);
            return 1;
        }
        if (k->owner[0] != '\0' && (take || strcmp(k->owner, task) != 0)) {
            fprintf(stderr, "line %d: %s belongs to %s\n", number, name, k->owner);
            return 1;
        }
        if (take) {
            snprintf(k->owner, NAME, "%s", task);
            k->since = tick;
            k->times++;
        } else {
            k->owner[0] = '\0';
            if (tick - k->since > k->longest) {
                k->longest = tick - k->since;
                snprintf(k->by, NAME, "%s", task);
            }
        }
    }
    for (int i = 0; i < count; i++) {
        if (locks[i].owner[0] != '\0') {
            fprintf(stderr, "%s still has %s\n", locks[i].owner, locks[i].name);
            return 1;
        }
    }
    for (int i = 0; i < count; i++) {
        printf("%s: %d times, longest %ld by %s\n", locks[i].name, locks[i].times,
               locks[i].longest, locks[i].by);
    }
    return 0;
}
```

```output for=ex4.c stream=stdout
bus: 2 times, longest 5 by low
card: 1 times, longest 12 by low
```

```output for=ex4.c input="0 a take bus\n3 b give bus\n" exit=1
0 a take bus
3 b give bus
line 2: bus belongs to a
```

```output for=ex4.c input="0 a take bus\n3 a take bus\n" exit=1
0 a take bus
3 a take bus
line 2: bus belongs to a
```

```output for=ex4.c input="0 a give bus\n" exit=1
0 a give bus
line 1: bus is free
```

```output for=ex4.c input="0 a take bus\n" exit=1
0 a take bus
a still has bus
```

```output for=ex4.c input="5 a take bus\n4 a give bus\n" exit=2
5 a take bus
4 a give bus
line 2: wrong
```


FreeRTOS can record such things: it has macros such as `traceTAKE_MUTEX` for this, which are empty and which you can fill in `FreeRTOSConfig.h`. The team of the Pathfinder had something very similar.
:::
:::

::: challenge 5 Is a deadlock possible?
A deadlock needs a circle. So one can find it without running the program, if one knows in which order each task takes its locks. Write `ex5.c`. Each line from standard input contains a task and then the locks that it takes one after the other, while it still holds the earlier ones: `TASK LOCK LOCK ...`. For

```text
logger bus card
updater card display
```

there is an order that fits for everybody, and the program prints it:

```text
order: bus card display
```

If several locks could be the next one, take the one that appears first in the input. If there is no such order, print `deadlock possible`, and end with exit status 1. A lock that appears twice in the same line is such a case, too.

Names have at most 15 characters, there are at most 20 different locks, and a line has at most 199 characters. A line with only a task and no lock is allowed. An empty line, a name that is too long, or too many locks: `line N: wrong` on stderr and exit status 2. Without any lock, print `order:`.

::: hint
Note for each pair of locks whether one was taken directly before the other: `before[a][b] = true`. This is a graph, as in [chapter 14-12](14-12-graphs.md).
:::

::: hint
Then again and again: look for the first lock that is not placed yet and that has no predecessor that is not placed yet. If there is none, but some are left, there is a circle.
:::

::: solution
```c file=ex5.c std=gnu17 input="logger bus card\nupdater card display\n"
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

enum { MOST = 20, NAME = 16 };

static char names[MOST][NAME];
static int count;
static bool before[MOST][MOST];                 /* before[a][b]: a is taken before b */

/* The number of this lock, or -1 if it is too long or one too many. */
static int number_of(const char *name)
{
    for (int i = 0; i < count; i++) {
        if (strcmp(names[i], name) == 0) {
            return i;
        }
    }
    if (count == MOST || strlen(name) >= NAME) {
        return -1;
    }
    snprintf(names[count], NAME, "%s", name);
    count++;
    return count - 1;
}

static bool parse(char *line)
{
    char *word = strtok(line, " \n");
    int last = -1;

    if (word == NULL || strlen(word) >= NAME) {
        return false;
    }
    while ((word = strtok(NULL, " \n")) != NULL) {
        int k = number_of(word);

        if (k < 0) {
            return false;
        }
        if (last >= 0) {
            before[last][k] = true;
        }
        last = k;
    }
    return true;
}

/* The first lock that is not placed and has no open predecessor, or -1. */
static int next_lock(const bool placed[])
{
    for (int k = 0; k < count; k++) {
        bool open = false;

        for (int i = 0; i < count; i++) {
            open = open || (before[i][k] && !placed[i]);
        }
        if (!placed[k] && !open) {
            return k;
        }
    }
    return -1;
}

int main(void)
{
    char line[200];
    bool placed[MOST] = {false};
    int order[MOST];

    for (int number = 1; fgets(line, sizeof line, stdin) != NULL; number++) {
        if (!parse(line)) {
            fprintf(stderr, "line %d: wrong\n", number);
            return 2;
        }
    }
    for (int i = 0; i < count; i++) {
        order[i] = next_lock(placed);
        if (order[i] < 0) {
            printf("deadlock possible\n");
            return 1;
        }
        placed[order[i]] = true;
    }
    printf("order:");
    for (int i = 0; i < count; i++) {
        printf(" %s", names[order[i]]);
    }
    printf("\n");
    return 0;
}
```

```output for=ex5.c stream=stdout
order: bus card display
```

```output for=ex5.c stream=stdout input="logger bus card\nupdater card bus\n" exit=1
deadlock possible
```

```output for=ex5.c stream=stdout input="a x y\nb y z\nc z x\n" exit=1
deadlock possible
```

```output for=ex5.c stream=stdout input="a x x\n" exit=1
deadlock possible
```

```output for=ex5.c stream=stdout input="idle\nb card\na bus card\n" exit=0
order: bus card
```

```output for=ex5.c input="a x\n\n" exit=2
a x

line 2: wrong
```

Why is it enough to note only *direct* neighbours? If a task takes `x`, `y` and `z`, then `x` before `z` follows from the other two. In the third example, no two tasks have the same pair the wrong way round, and still there is a circle of three. A human easily overlooks this. The kernel of Linux contains a tool with the name *lockdep* that checks exactly this while the system is running.
:::
:::

## Quiz [Core]

```quiz
Q: What is priority inversion?
- [ ] Two tasks have exchanged their priorities by mistake. :: This would be a normal mistake in the table.
- [x] An important task waits for an unimportant one, which is itself held up by a task in the middle. :: Yes. The order is turned round.
- [ ] A task with a low priority never gets a turn. :: This is starving.
why: The waiting time then depends on tasks that have nothing to do with the lock.

Q: What does priority inheritance do?
- [ ] It gives the lock to the more important task at once. :: Nobody takes a lock away from somebody else.
- [ ] It gives all tasks the same priority. :: Then all deadlines would be in danger.
- [x] It raises the owner of the mutex for as long as a more important task waits. :: Yes. So it is finished quickly.
why: Afterwards, the owner gets its old priority back.

Q: A handler wants to tell a task that data are there. What fits?
- [x] a binary semaphore :: Yes. It is a signal, and anybody may give it.
- [ ] a mutex :: A mutex belongs to a task, and is given back by the same one.
- [ ] a deadlock :: This is a mistake, not a tool.
why: Mutex: who may use it? Semaphore: has something happened?

Q: Which rule makes a deadlock with several mutexes impossible?
- [ ] take each mutex only for a short time :: This only makes it rarer.
- [ ] use only mutexes with inheritance :: This does not help against a circle.
- [x] all tasks take them in the same order :: Yes. Then there can be no circle.
why: Write the order down in one place.

Q: Five tasks print texts on the same serial port. What is usually the best solution?
- [ ] a mutex per task :: Then each one has its own key, and nobody has to wait.
- [x] one task that owns the port, and a queue :: Yes. Then no lock is needed, and nobody waits for the slow port.
- [ ] lock the interrupts while printing :: This would take milliseconds and hold up everything.
why: The best lock is the one that is not needed.
```

::: summary
- Mutex: a key for one. `xSemaphoreCreateMutex`, `Take` with a time limit, `Give` on every way out.
- Semaphore: a counter for sleeping. Binary: a signal, often from a handler.
- Priority inversion: the important one waits for the unimportant one, and this one for all in the middle. A mutex with inheritance limits it, a binary semaphore does not.
- Deadlock: a circle of waiting. A fixed order prevents it.
- Never `return`, sleep or wait between `Take` and `Give`.
- First ask whether a queue makes the lock unnecessary.

| You see | Think of |
|---|---|
| mixed output | two tasks, one device |
| an important task is late now and then | priority inversion |
| some tasks stand still, others go on | deadlock, or a `Give` is missing |
| stands still after the first error | `return` without `Give` |
:::

In both of the last chapters, there was an open question: how does an interrupt handler talk to a task? It must not wait, and it must not take a mutex. FreeRTOS has special functions for this. And for "wait until *this and that* has happened", there is something as well. This is the next chapter.
