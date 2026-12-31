# Queues

A sensor task measures every millisecond. It stores two numbers that belong together: the time, and the measured value. To make it easy to check, the value is always ten times the time. A less important display task reads both numbers, again and again, and counts how many times they do not fit together. After 1000 ticks, so after one second, it stops:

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

```c file=mixed.c part
#include "FreeRTOS.h"
#include "say.h"
#include "task.h"

struct sample {
    uint32_t time;
    uint32_t value;                             /* always 10 times the time */
};

static volatile struct sample shared;

static void run_sensor(void *context)
{
    (void)context;
    for (uint32_t t = 1;; t++) {
        shared.time = t;
        shared.value = 10 * t;
        vTaskDelay(1);
    }
}

/* BROKEN - do not copy: reads two values that belong together one by one. */
static void run_display(void *context)
{
    uint32_t wrong = 0;

    (void)context;
    while (xTaskGetTickCount() < 1000) {
        uint32_t time = shared.time;
        uint32_t value = shared.value;

        wrong += value != 10 * time;
    }
    say(wrong > 0 ? "some samples were mixed\n" : "all samples were right\n");
    stop();
}

int main(void)
{
    if (xTaskCreate(run_sensor, "sensor", 128, NULL, 2, NULL) != pdPASS
        || xTaskCreate(run_display, "display", 128, NULL, 1, NULL) != pdPASS) {
        say("not enough memory\n");
        return 1;
    }
    vTaskStartScheduler();
    return 1;
}
```

```console needs="qemu-system-arm FreeRTOS" timeout=60 setup="board() { timeout 20 qemu-system-arm -M mps2-an385 -display none -monitor none -serial stdio -semihosting -icount shift=5 $@; }"
$ bash build.sh mixed
$ board -kernel mixed.elf
some samples were mixed
```

At least once, the display has got a time and a value that do not belong together. You have probably guessed how. The display reads `shared.time`. Exactly now, the sensor task wakes up, and because it is more important, it interrupts the display and writes both numbers anew. Then the display goes on and reads `shared.value`, but this is already the new one.

You know this mistake from [interrupts](18-03-sharing-data-with-interrupts.md) and from [threads](13-11-threads.md). One could lock the interrupts for a moment. But there is something else that is missing here. The display cannot know when there is a new value. So it reads the same numbers thousands of times, and uses all the time that is left. It would be better if it could sleep until a new value is there.

A **queue** solves both problems at once. It is the most important tool of every RTOS.

::: goals
- Pass data from one task to another with a queue
- Let a task sleep until something arrives, or until a time limit
- Decide what to do if a queue is full
- Choose between copies and pointers, and say who owns a buffer
- Calculate how long a queue must be
:::

## A ring with a waiting room [Core]

A queue in FreeRTOS is a ring buffer, as you have built it several times: a number of places of equal size, one side puts something in, the other side takes it out, in the same order. Two things are new:

1. **It is safe.** Any number of tasks may use it at the same time. Nobody ever sees a half-written element.
2. **One can wait at it.** If the queue is empty, a task can sleep until something comes. If it is full, a task can sleep until there is room.

The second point makes the difference. The task that waits is *blocked*. It needs no time at all. When an element arrives, the scheduler makes it ready, and if it is the most important one, it runs at once.

This is the sensor with a queue:

```c file=measure.c part
#include <stdbool.h>

#include "FreeRTOS.h"
#include "queue.h"
#include "say.h"
#include "task.h"

struct sample {
    TickType_t time;
    int32_t tenths;                             /* 215 is 21.5 degrees */
};

static QueueHandle_t samples;

static void run_sensor(void *context)
{
    TickType_t due = 0;
    int32_t tenths = 210;

    (void)context;
    for (;;) {
        struct sample s = {.time = due, .tenths = tenths};

        if (xQueueSend(samples, &s, 0) != pdPASS) {
            say("queue full\n");
        }
        tenths += 5;                            /* plays a warmer room */
        xTaskDelayUntil(&due, pdMS_TO_TICKS(100));
    }
}

static void run_display(void *context)
{
    struct sample s;

    (void)context;
    for (int i = 0; i < 4; i++) {
        if (xQueueReceive(samples, &s, portMAX_DELAY) == pdPASS) {
            say_number("time", s.time);
            say_number("  tenths", (uint32_t)s.tenths);
        }
    }
    stop();
}

int main(void)
{
    samples = xQueueCreate(8, sizeof(struct sample));

    if (samples == NULL || xTaskCreate(run_sensor, "sensor", 128, NULL, 2, NULL) != pdPASS
        || xTaskCreate(run_display, "display", 128, NULL, 1, NULL) != pdPASS) {
        say("not enough memory\n");
        return 1;
    }
    vTaskStartScheduler();
    return 1;
}
```

```console needs="qemu-system-arm FreeRTOS" timeout=60 setup="board() { timeout 20 qemu-system-arm -M mps2-an385 -display none -monitor none -serial stdio -semihosting -icount shift=5 $@; }"
$ bash build.sh measure
$ board -kernel measure.elf
time 0
  tenths 210
time 100
  tenths 215
time 200
  tenths 220
time 300
  tenths 225
```

There are three new functions:

| Function | What it does |
|---|---|
| `xQueueCreate(8, sizeof(struct sample))` | creates a queue with 8 places of this size. Returns a handle, or `NULL` if there is not enough memory |
| `xQueueSend(queue, &s, 0)` | *copies* `s` into the queue. The last number says how many ticks one wants to wait if it is full. `pdPASS` if it worked |
| `xQueueReceive(queue, &s, portMAX_DELAY)` | copies the oldest element into `s` and removes it from the queue. Waits if the queue is empty |

`portMAX_DELAY` means "without a limit". The display has no `vTaskDelay` at all, and still does not waste any time. It sleeps in `xQueueReceive`, and each new sample wakes it up.

And now something important: `&s` in `run_sensor` is the address of a local variable. In the chapter about FreeRTOS tasks, this was a mistake. Here, it is right, because `xQueueSend` *copies* the bytes at once. When the function returns, the sample is in the queue, and `s` can be used for something else.

```timeline alt="The sensor works for a moment every 100 milliseconds and sends. Directly afterwards, the display runs and receives. In between, both are blocked."
unit: steps
sensor | 0-2 sends, 8-10 sends, 16-18 sends
display | 2-4 receives, 10-12 receives, 18-20 receives
idle task | 4-8 nothing to do, 12-16 nothing to do
```

(This drawing is not to scale. In reality, sending and receiving take a few microseconds, and the time between them 100 milliseconds.)

::: mental-model The hatch between kitchen and dining room
In a restaurant, there is a hatch in the wall, with room for eight plates. The cook puts a finished plate there, and goes on cooking. The waiter takes the plate that has been there for the longest time. The two need not meet, and they need not work equally fast.

If the hatch is empty, the waiter sits down and rests. A small bell wakes them when a plate arrives. If the hatch is full, the cook has a problem: wait with the plate in the hand, or throw it away.

**Where this breaks down:** a plate exists only once. A queue *copies* the bytes. The cook still has the original, and may go on changing it without any effect on the copy in the hatch.
:::

::: fun-fact How many telephone lines?
In 1909, Agner Krarup Erlang worked for the telephone company of Copenhagen. At that time, people at a switchboard connected every call by hand. The company wanted to know how many lines and how many people it needed. Too few, and the customers wait for a long time. Too many, and it costs too much.

Erlang found out that one can calculate this, although nobody knows when the next call will come. So he became the founder of the mathematics of queues. One of its surprising results: a queue does not become longer evenly. Take one person at a switchboard, and calls that come by chance. If this person is busy for half of the time, there is on average one customer, who is just being served or is waiting. At 90 percent, there are nine. At 99 percent, there are 99.

The same is true in your device wherever events come by chance. This is another reason not to plan with 100 percent load. A programming language for telephone exchanges was named after him: Erlang.
:::

## When the queue is full [Core]

A queue does not make the receiver faster. It only helps if somebody is slower for a *short* time. In this program, one task sends six numbers as fast as it can. The other one needs 40 milliseconds for each. The queue has only three places, and the sender waits for at most 25 milliseconds:

```c file=burst.c part
#include "FreeRTOS.h"
#include "queue.h"
#include "say.h"
#include "task.h"

static QueueHandle_t numbers;

static void run_fast(void *context)
{
    (void)context;
    for (uint32_t i = 1; i <= 6; i++) {
        if (xQueueSend(numbers, &i, pdMS_TO_TICKS(25)) == pdPASS) {
            say_number("sent", i);
        } else {
            say_number("LOST", i);
        }
    }
    vTaskDelay(pdMS_TO_TICKS(500));
    stop();
}

static void run_slow(void *context)
{
    uint32_t n = 0;

    (void)context;
    for (;;) {
        vTaskDelay(pdMS_TO_TICKS(40));          /* works for a long time */
        while (xQueueReceive(numbers, &n, 0) == pdPASS) {
            say_number("    received", n);
            vTaskDelay(pdMS_TO_TICKS(40));
        }
    }
}

int main(void)
{
    numbers = xQueueCreate(3, sizeof(uint32_t));
    if (numbers == NULL || xTaskCreate(run_fast, "fast", 128, NULL, 2, NULL) != pdPASS
        || xTaskCreate(run_slow, "slow", 128, NULL, 1, NULL) != pdPASS) {
        say("not enough memory\n");
        return 1;
    }
    vTaskStartScheduler();
    return 1;
}
```

```console needs="qemu-system-arm FreeRTOS" timeout=60 setup="board() { timeout 20 qemu-system-arm -M mps2-an385 -display none -monitor none -serial stdio -semihosting -icount shift=5 $@; }"
$ bash build.sh burst
$ board -kernel burst.elf
sent 1
sent 2
sent 3
LOST 4
sent 5
    received 1
LOST 6
    received 2
    received 3
    received 5
```

Go through it step by step:

1. The numbers 1, 2 and 3 find room, all at time 0. The slow task begins with a pause of 40 milliseconds, so it takes nothing out yet.
2. For 4, there is no room. The sender sleeps for up to 25 milliseconds. Nobody takes anything out in this time, so the number is lost.
3. At 25, the sender tries 5, and sleeps again. At 40, the slow task takes out the 1. Now there is a free place. The sender wakes up at once, because it is more important, and puts the 5 in. It prints "sent 5" even before the slow task can print "received 1".
4. For 6, there is no room again, and 25 milliseconds later, at 65, it is given up. The slow task takes out its next number only at 80.

What should your program do in such a case? The third parameter of `xQueueSend` is the answer, and there is no value that is always right:

| Time to wait | Good for |
|---|---|
| 0 | tasks with hard deadlines. They must not wait for a slower one. Count the lost elements |
| a few ms | short peaks. But add this time to the response time of the task |
| `portMAX_DELAY` | data that must not be lost, if the sender has time |

If you do not check the result of `xQueueSend`, elements disappear without a sound. This is one of the most frequent mistakes. With `portMAX_DELAY`, the call can only succeed, but then the sender stands still for as long as the receiver likes.

### How long must it be?

Look at the worst peak. How many elements come in how short a time, and how many can the receiver process in the same time? An example: a radio delivers up to 20 packets, one every 2 milliseconds. The receiver needs 5 milliseconds for each.

- The peak lasts for 20 × 2 = 40 milliseconds.
- In this time, the receiver finishes 40 / 5 = 8 packets.
- So 20 − 8 = 12 packets must wait. The queue needs at least 12 places. With a reserve, one takes perhaps 16.

And then, the receiver needs a pause in which it can catch up. If on *average* more comes in than can be processed, no queue is long enough. It is only full a little later.

`uxQueueMessagesWaiting(queue)` tells you how many elements are in the queue. Let a task look at it from time to time and note the largest number. Then you know how close you are to the limit.

## Copies or pointers? [Core]

An element of 8 bytes is copied quickly. But what about a picture line of 640 bytes, or a text of 200? Each element would be copied twice, once into the queue and once out of it, and a queue with 8 texts of 200 bytes would need 1600 bytes.

So one sends only the *address*. The element of the queue is now a pointer, 4 bytes long. `xQueueSend` always wants to know *where the element is*. So if the pointer is in the variable `address`, one gives it `&address`, the address of the pointer. The queue copies the 4 bytes that are there.

But now, both tasks have the same memory in front of them, and the old danger is back:

::: mistake Three messages, one buffer
```c file=same.c part
#include "FreeRTOS.h"
#include "queue.h"
#include "say.h"
#include "task.h"

static QueueHandle_t messages;

/* BROKEN - do not copy: sends the address of a buffer, and uses it again. */
static void run_sender(void *context)
{
    static char text[8];
    const char *address = text;

    (void)context;
    for (char c = 'A'; c <= 'C'; c++) {
        text[0] = c;
        text[1] = '\n';
        xQueueSend(messages, &address, 0);
    }
    vTaskDelay(portMAX_DELAY);
}

static void run_receiver(void *context)
{
    const char *address = NULL;

    (void)context;
    while (xQueueReceive(messages, &address, pdMS_TO_TICKS(10)) == pdPASS) {
        say(address);
    }
    stop();
}

int main(void)
{
    messages = xQueueCreate(4, sizeof(const char *));
    if (messages == NULL || xTaskCreate(run_sender, "sender", 128, NULL, 2, NULL) != pdPASS
        || xTaskCreate(run_receiver, "receiver", 128, NULL, 1, NULL) != pdPASS) {
        say("not enough memory\n");
        return 1;
    }
    vTaskStartScheduler();
    return 1;
}
```

```console needs="qemu-system-arm FreeRTOS" timeout=60 setup="board() { timeout 20 qemu-system-arm -M mps2-an385 -display none -monitor none -serial stdio -semihosting -icount shift=5 $@; }"
$ bash build.sh same
$ board -kernel same.elf
C
C
C
```

**What you see:** three messages have been sent, A, B and C, and three have arrived. But all of them say C.

**Why:** the queue has copied three *addresses*, and all three are the same. The sender is more important, so it sends all three messages before the receiver runs for the first time. By then, only the last text is in the only buffer.

**How to avoid it:** a buffer must not be touched after its address has been sent. It now belongs to the receiver. The sender needs a different buffer for the next message. This is what the next program does.
:::

The rule is the same as with `malloc` in [Ownership](07-04-ownership-and-memory-bugs.md): each buffer has exactly *one* owner at every moment. Sending means giving away. But how does the sender get a new buffer, and how does it know which one is free? With a second queue, in the other direction:

```c file=pool.c part
#include <string.h>

#include "FreeRTOS.h"
#include "queue.h"
#include "say.h"
#include "task.h"

enum { BLOCKS = 3, SIZE = 200 };

static char blocks[BLOCKS][SIZE];
static QueueHandle_t empty;                     /* addresses of blocks that nobody uses */
static QueueHandle_t full;                      /* addresses of blocks with a text */

static void run_sender(void *context)
{
    (void)context;
    for (char c = 'A'; c <= 'E'; c++) {
        char *block = NULL;

        xQueueReceive(empty, &block, portMAX_DELAY);    /* now it is ours */
        memset(block, c, 5);
        block[5] = '\n';
        block[6] = '\0';
        xQueueSend(full, &block, portMAX_DELAY);        /* now no longer */
    }
    vTaskDelay(portMAX_DELAY);
}

static void run_receiver(void *context)
{
    char *block = NULL;

    (void)context;
    while (xQueueReceive(full, &block, pdMS_TO_TICKS(10)) == pdPASS) {
        say(block);
        xQueueSend(empty, &block, portMAX_DELAY);       /* give it back */
    }
    stop();
}

int main(void)
{
    empty = xQueueCreate(BLOCKS, sizeof(char *));
    full = xQueueCreate(BLOCKS, sizeof(char *));
    if (empty == NULL || full == NULL
        || xTaskCreate(run_sender, "sender", 128, NULL, 2, NULL) != pdPASS
        || xTaskCreate(run_receiver, "receiver", 128, NULL, 1, NULL) != pdPASS) {
        say("not enough memory\n");
        return 1;
    }
    for (int i = 0; i < BLOCKS; i++) {
        char *block = blocks[i];

        xQueueSend(empty, &block, 0);
    }
    vTaskStartScheduler();
    return 1;
}
```

```console needs="qemu-system-arm FreeRTOS" timeout=60 setup="board() { timeout 20 qemu-system-arm -M mps2-an385 -display none -monitor none -serial stdio -semihosting -icount shift=5 $@; }"
$ bash build.sh pool
$ board -kernel pool.elf
AAAAA
BBBBB
CCCCC
DDDDD
EEEEE
```

At the beginning, all buffers are free. So `main` puts their three addresses into `empty`, before the scheduler starts. (This is allowed, as long as it does not have to wait.) The receiver ends the program when nothing has come for 10 milliseconds.

At every moment, each of them is in one of four places: in the queue `empty`, in the hands of the sender, in the queue `full`, or in the hands of the receiver. The addresses travel in a circle:

```flow alt="A buffer travels in a circle: from the queue empty to the sender, who fills it, from there to the queue full, then to the receiver, who reads it, and back to the queue empty."
Queue "empty" -> Sender fills it
Sender fills it -> Queue "full"
Queue "full" -> Receiver reads it
Receiver reads it -> Queue "empty"
```

This is a [memory pool](08-10-memory-pools.md), in which two queues do the work. If all buffers are in use, `empty` is empty, and the sender sleeps there until one comes back. No byte of the text is copied, and no `malloc` is needed.

| | Copy the element | Send a pointer |
|---|---|---|
| Good for | small things, as a rule of thumb up to about 32 bytes | large things |
| Memory | each place has the full size | buffers extra, places of 4 bytes |
| Danger | nearly none | somebody writes although it is no longer the owner |

Begin with copies. Take pointers only if you have calculated that copies are too expensive.

## Good patterns [Core]

### One owner for each device

In [First FreeRTOS program](19-03-first-freertos-program.md), several tasks used `say` directly, and it only went well by luck. The usual solution: only *one* task may use the serial port. All others send their texts to its queue. This is called a **gatekeeper**. Texts can no longer be mixed. And the other tasks do not have to wait for the slow port any more. Only the gatekeeper waits for it, and it has a low priority. Its queue can contain short texts as copies, or the addresses of buffers from a pool, as in `pool.c`.

### One queue, many kinds of messages

A task can wait at only one queue at a time. Think of a task `control` that decides what the whole device does. If it has to react to buttons, *and* to measured values, *and* to commands, one does not build three queues. One builds a single one, with a structure that says what it contains:

```c
enum kind { KEY, TEMPERATURE, COMMAND };

struct message {
    enum kind kind;
    union {
        int key;
        int32_t tenths;
        char command[12];
    } as;
};
```

You know this tagged union from [Unions](08-05-unions.md). The task then consists of one loop: wait for a message, `switch` over `kind`, do something, wait again. It is the event queue of [chapter 18-02](18-02-fast-and-safe-handlers.md), and it goes very well together with a [state machine](18-06-state-machines.md).

### Only the newest value

For a display, old temperatures are worthless. If it was busy for a second, it does not want to see ten old values one after the other. It wants the newest one. For this, there is a queue with only *one* place and two special functions:

```c file=latest.c part
#include "FreeRTOS.h"
#include "queue.h"
#include "say.h"
#include "task.h"

static QueueHandle_t latest;                    /* one place: only the newest value */

static void run_sensor(void *context)
{
    (void)context;
    for (uint32_t value = 1;; value++) {
        xQueueOverwrite(latest, &value);
        vTaskDelay(pdMS_TO_TICKS(10));
    }
}

static void run_display(void *context)
{
    uint32_t value = 0;

    (void)context;
    for (int i = 0; i < 3; i++) {
        vTaskDelay(pdMS_TO_TICKS(95));
        xQueuePeek(latest, &value, portMAX_DELAY);      /* look, but leave it there */
        say_number("newest value", value);
    }
    stop();
}

int main(void)
{
    latest = xQueueCreate(1, sizeof(uint32_t));
    if (latest == NULL || xTaskCreate(run_sensor, "sensor", 128, NULL, 2, NULL) != pdPASS
        || xTaskCreate(run_display, "display", 128, NULL, 1, NULL) != pdPASS) {
        say("not enough memory\n");
        return 1;
    }
    vTaskStartScheduler();
    return 1;
}
```

```console needs="qemu-system-arm FreeRTOS" timeout=60 setup="board() { timeout 20 qemu-system-arm -M mps2-an385 -display none -monitor none -serial stdio -semihosting -icount shift=5 $@; }"
$ bash build.sh latest
$ board -kernel latest.elf
newest value 10
newest value 20
newest value 29
```

`xQueueOverwrite` always works: if there is an old value, it is replaced. `xQueuePeek` looks at the element, but leaves it in the queue. So several tasks can read the same value. (The third output is 29 and not 30, because the display looks at 285 milliseconds, and the sensor writes the 30 only at 290.)

This replaces the global variable from the beginning of this chapter, and nothing can be mixed any more. But a task that only peeks is not woken up by a new value, because there is always one there. It needs its own rhythm, here the pause of 95 milliseconds. FreeRTOS calls such a queue a *mailbox*.

::: tip Let the time limit work for you
A task that waits for messages should rarely use `portMAX_DELAY`. Say "at most one second". If nothing has come in a second, something is wrong: the sensor task hangs, or the cable is broken. So the receiver notices a silent sender, and can report it, or go into a safe state.
:::

::: in-firmware Tasks as stations
Many devices are built like a small factory: one task fetches bytes from the serial port, the next one makes messages out of them, the third one acts, the fourth one answers. Between them, there are queues. Each task knows only the queue in front of it and the one behind it. One can test each station alone on the PC: put something in at the front, look at what comes out at the back.
:::

## Common mistakes [Core]

The most important one, a buffer that is used again too early, was in the middle of this chapter. Here is a second one.

::: mistake The queue is created too late
**What you see:** "FreeRTOS complains", with a line in `queue.c`, right after the start. Sometimes only after somebody has changed a priority.

**Why:** the queue is created in the receiver task, at its beginning. But the sender is more important, so it runs first, and sends to a handle that is still `NULL`. A `configASSERT` at the beginning of `xQueueSend` notices this. Without the check, FreeRTOS would take the numbers at address 0, which is the vector table, for a queue, and write to some wrong place.

**How to avoid it:** create all queues in `main`, before the first task is created. Then every task finds them ready.
:::

More mistakes, in one line each:

- `xQueueSend(full, block, 0)` in place of `xQueueSend(full, &block, 0)`. Then the first 4 bytes of the *text* are copied, and the receiver takes them for an address. The compiler does not notice, because both are pointers.
- The size of the element does not fit the variable in `xQueueReceive`: FreeRTOS copies as many bytes as were given at the creation, and overwrites what lies behind the variable.
- A structure with a pointer inside is copied. Only the pointer is copied, not what it points to.
- Two tasks send to each other's queue with `portMAX_DELAY`, and both queues are full. Then both wait forever.
- `xQueueSend` in an interrupt handler. For this, there is `xQueueSendFromISR`, see [Events, timers and ISR-safe calls](19-07-events-timers-and-isr-safe-calls.md).

::: wondering
**If several tasks wait at the same queue, who gets the element?** The most important one. With equal priorities, the one that has waited for the longest time. Each element goes to only *one* task. If all are to get it, each one needs its own queue.

**What happens inside, so that nobody sees half an element?** FreeRTOS locks the interrupts that may use it for the short time of the copying. It is a critical section, as in your `event_put`. So very large elements are bad also because they hold up others.

**Is a queue not slower than a global variable?** Yes, a call takes some 100 to 200 cycles in place of 5. (This is an estimate.) A message needs two calls, so a thousand messages per second cost up to 400,000 cycles. On our board with 25 million cycles per second, this is less than 2 percent. But one does not send each single sample of a sound through a queue.
:::

## Streams and sets of queues [Deeper]

FreeRTOS has some relatives of the queue for special cases:

- **Stream buffer**: for bytes without borders, such as from a serial port. One sends any number of bytes, and receives any number. It is faster than a queue, but only *one* task may send, and only one may receive.
- **Message buffer**: the same, but each message keeps its length. Good for texts of different length.
- **Queue set**: a task can wait at several queues at the same time, like `poll` on Linux. It works, but it makes the program harder to understand. The single queue with a `kind` is nearly always better.

In addition, each task has something like a small built-in queue with one place, the *task notification*. It holds one 32-bit number, needs no queue at all, and is the fastest way to wake up a certain task. You will meet it in chapter 19-07.

## Exercises [Core]

The exercises run on the PC. Save your answers in `my-work/19-05/`.

::: exercise 1 Order and loss
This program plays a queue with three places. What does it print?

```c file=ex1.c std=gnu17
#include <stdbool.h>
#include <stdio.h>

enum { PLACES = 3 };

static char ring[PLACES];
static unsigned int in;
static unsigned int out;

static bool send(char c)
{
    if (in - out == PLACES) {
        return false;
    }
    ring[in % PLACES] = c;
    in++;
    return true;
}

static bool receive(char *c)
{
    if (in == out) {
        return false;
    }
    *c = ring[out % PLACES];
    out++;
    return true;
}

int main(void)
{
    const char *actions = "ab-cde--f---";      /* a letter: send it. '-': receive */

    for (const char *p = actions; *p != '\0'; p++) {
        char c = '?';

        if (*p != '-') {
            printf("%s %c\n", send(*p) ? "sent" : "lost", *p);
        } else {
            bool ok = receive(&c);

            printf("%s %c\n", ok ? "  got" : "  nothing", c);
        }
    }
    return 0;
}
```

::: hint
Write down after each step which letters are in the queue.
:::

::: solution
```output for=ex1.c
sent a
sent b
  got a
sent c
sent d
lost e
  got b
  got c
sent f
  got d
  got f
  nothing ?
```

After `a`, `b`, `-`, `c`, `d`, the queue contains `b`, `c` and `d`, so there is no room for `e`. At the end, the queue is empty, and the last `-` finds nothing.
:::
:::

::: exercise 2 Your own xQueueCreate
FreeRTOS does not know the type of your elements. It only knows their size, and copies bytes. Complete `queue_send` and `queue_receive`. They return `false` if the queue is full or empty.

```c file=ex2-start.c std=gnu17 starter
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

struct queue {
    unsigned char *memory;              /* places * size bytes */
    size_t places;
    size_t size;                        /* of one element */
    size_t in;                          /* sent since the start */
    size_t out;                         /* received since the start */
};

static bool queue_send(struct queue *q, const void *element)
{
    /* TODO */
    (void)q;
    (void)element;
    return false;
}

static bool queue_receive(struct queue *q, void *element)
{
    /* TODO */
    (void)q;
    (void)element;
    return false;
}

struct sample {
    int time;
    double value;
};

int main(void)
{
    static unsigned char memory[3 * sizeof(struct sample)];
    struct queue q = {.memory = memory, .places = 3, .size = sizeof(struct sample)};
    struct sample s = {0};

    for (int i = 1; i <= 5; i++) {
        s = (struct sample){.time = i, .value = i * 1.5};
        printf("send %d: %s\n", i, queue_send(&q, &s) ? "ok" : "full");
    }
    while (queue_receive(&q, &s)) {
        printf("%d %.1f\n", s.time, s.value);
    }
    s = (struct sample){.time = 9, .value = 9.5};
    queue_send(&q, &s);
    queue_receive(&q, &s);
    printf("%d %.1f\n", s.time, s.value);
    return 0;
}
```

::: hint
The place number `k` begins at `memory + k * size`. Copy with `memcpy`.
:::

::: solution
```c file=ex2.c std=gnu17
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

struct queue {
    unsigned char *memory;              /* places * size bytes */
    size_t places;
    size_t size;                        /* of one element */
    size_t in;                          /* sent since the start */
    size_t out;                         /* received since the start */
};

static bool queue_send(struct queue *q, const void *element)
{
    if (q->in - q->out == q->places) {
        return false;
    }
    memcpy(q->memory + q->in % q->places * q->size, element, q->size);
    q->in++;
    return true;
}

static bool queue_receive(struct queue *q, void *element)
{
    if (q->in == q->out) {
        return false;
    }
    memcpy(element, q->memory + q->out % q->places * q->size, q->size);
    q->out++;
    return true;
}

struct sample {
    int time;
    double value;
};

int main(void)
{
    static unsigned char memory[3 * sizeof(struct sample)];
    struct queue q = {.memory = memory, .places = 3, .size = sizeof(struct sample)};
    struct sample s = {0};

    for (int i = 1; i <= 5; i++) {
        s = (struct sample){.time = i, .value = i * 1.5};
        printf("send %d: %s\n", i, queue_send(&q, &s) ? "ok" : "full");
    }
    while (queue_receive(&q, &s)) {
        printf("%d %.1f\n", s.time, s.value);
    }
    s = (struct sample){.time = 9, .value = 9.5};
    queue_send(&q, &s);
    queue_receive(&q, &s);
    printf("%d %.1f\n", s.time, s.value);
    return 0;
}
```

```output for=ex2.c
send 1: ok
send 2: ok
send 3: ok
send 4: full
send 5: full
1 1.5
2 3.0
3 4.5
9 9.5
```

This works for every type, without a single cast. What is missing for a real queue: a critical section around both functions, and the waiting. (There is one more trap: if the counters overflow, `% places` is only right for a power of two. With 64 bits, this will not happen. FreeRTOS uses pointers in place of counters.)
:::
:::

::: exercise 3 The text that changes
This program plays two tasks. The sender sends three messages, and then the receiver prints them. It should print `door open`, `21 degrees`, `alarm off`. Correct the program so that the queue contains *copies* of the texts.

```c file=ex3-start.c std=gnu17 starter
#include <stdio.h>
#include <string.h>

enum { PLACES = 4, LENGTH = 16 };

static const char *ring[PLACES];
static int count;

static void send(const char *text)
{
    ring[count] = text;
    count++;
}

int main(void)
{
    char buffer[LENGTH];

    snprintf(buffer, sizeof buffer, "door open");
    send(buffer);
    snprintf(buffer, sizeof buffer, "%d degrees", 21);
    send(buffer);
    snprintf(buffer, sizeof buffer, "alarm off");
    send(buffer);
    for (int i = 0; i < count; i++) {
        printf("%s\n", ring[i]);
    }
    return 0;
}
```

::: hint
The element of the queue must be an array of characters, not a pointer.
:::

::: solution
```c file=ex3.c std=gnu17
#include <stdio.h>

enum { PLACES = 4, LENGTH = 16 };

static char ring[PLACES][LENGTH];
static int count;

static void send(const char *text)
{
    snprintf(ring[count], LENGTH, "%s", text);
    count++;
}

int main(void)
{
    char buffer[LENGTH];

    snprintf(buffer, sizeof buffer, "door open");
    send(buffer);
    snprintf(buffer, sizeof buffer, "%d degrees", 21);
    send(buffer);
    snprintf(buffer, sizeof buffer, "alarm off");
    send(buffer);
    for (int i = 0; i < count; i++) {
        printf("%s\n", ring[i]);
    }
    return 0;
}
```

```output for=ex3.c
door open
21 degrees
alarm off
```

The queue now needs 64 bytes for the texts. In FreeRTOS, one would put the array into a structure, and give `sizeof(struct message)` to `xQueueCreate`.
:::
:::

::: exercise 4 How many places?
Write `ex4.c`. It finds out how long a queue must be. `./ex4 WORK` reads the times at which elements arrive from standard input, in milliseconds, one per line, never smaller than the one before. The receiver takes them out in this order, and needs WORK milliseconds for each. It takes the next one out as soon as it has finished the last one. For `./ex4 5` and the lines `0`, `2`, `4`, `6`, `30`, it prints

```text
5 elements
at most 2 waiting
longest wait 9 ms
```

"Waiting" are elements that have arrived but have not been taken out yet. If the receiver has nothing to do, it takes out an element in the same moment in which it arrives, so this one does not count. If an element arrives in the same moment in which another one is taken out, the other one is taken out first. "Wait" is the time from arriving to being taken out.

WORK is from 1 to 10,000, the times are from 0 to 1,000,000,000, and there are at most 1000 elements. Without any element, print `0 elements`, `at most 0 waiting` and `longest wait 0 ms`. A line that is not a single whole number in this range, a time smaller than the one before, or too many: `line N: wrong` on stderr and exit status 2. A wrong WORK: `Usage: ex4 WORK` on stderr and 2.

::: hint
For each element, calculate when it is taken out: at its arrival, or when the receiver has finished the one before, whichever is later.
:::

::: hint
Store these times in an array. When element `i` arrives, all earlier ones whose time is later than now are still waiting, and perhaps `i` itself.
:::

::: solution
```c file=ex4.c std=gnu17 args="5" input="0\n2\n4\n6\n30\n"
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

enum { MOST = 1000 };

static bool parse(const char *text, long least, long most, long *value)
{
    char *end = NULL;

    *value = strtol(text, &end, 10);
    return end != text && (*end == '\0' || *end == '\n') && *value >= least && *value <= most;
}

int main(int argc, char *argv[])
{
    static long taken[MOST];            /* when each element is taken out */
    char line[100];
    long work = 0;
    long before = 0;
    long longest = 0;
    int count = 0;
    int most = 0;

    if (argc != 2 || !parse(argv[1], 1, 10000, &work)) {
        fprintf(stderr, "Usage: ex4 WORK\n");
        return 2;
    }
    while (fgets(line, sizeof line, stdin) != NULL) {
        long now = 0;

        if (count == MOST || !parse(line, before, 1000000000, &now)) {
            fprintf(stderr, "line %d: wrong\n", count + 1);
            return 2;
        }

        long ready = count > 0 ? taken[count - 1] + work : 0;
        int waiting = 0;

        taken[count] = ready > now ? ready : now;
        longest = taken[count] - now > longest ? taken[count] - now : longest;
        count++;
        for (int i = count - 1; i >= 0 && taken[i] > now; i--) {
            waiting++;
        }
        most = waiting > most ? waiting : most;
        before = now;
    }
    printf("%d elements\n", count);
    printf("at most %d waiting\n", most);
    printf("longest wait %ld ms\n", longest);
    return 0;
}
```

```output for=ex4.c stream=stdout
5 elements
at most 2 waiting
longest wait 9 ms
```

```output for=ex4.c stream=stdout args="3" input="0\n0\n0\n0\n" exit=0
4 elements
at most 3 waiting
longest wait 9 ms
```

```output for=ex4.c stream=stdout args="3" input="" exit=0
0 elements
at most 0 waiting
longest wait 0 ms
```

```output for=ex4.c args="3" input="5\n4\n" exit=2
5
4
line 2: wrong
```

```output for=ex4.c args="0" input="" exit=2
Usage: ex4 WORK
```

With a list of times that a real device has recorded, this program tells you what the smallest possible queue would be. Then add a reserve.
:::
:::

::: challenge 5 Three kinds of messages
Write `ex5.c`, a control task with one queue for everything. `./ex5 PLACES` reads messages from standard input. Each line begins with the time of its arrival in milliseconds, which never becomes smaller:

- `TIME key N`: a button. N is from 0 to 99. Processing takes 1 ms
- `TIME temp N`: tenths of a degree, from -999 to 9999. Processing takes 2 ms
- `TIME text WORD`: a word of up to 12 characters. Processing takes 1 ms per character

The queue has PLACES places (1 to 50). As in exercise 4, a message is taken out as soon as the control has finished the one before, and taking out comes before a new arrival in the same millisecond. If all places are taken when a message arrives, it is lost. If the control has nothing to do and the queue is empty, a new message goes through directly.

For each message, print one line at the time at which it is *taken out*, and at the end the number of the lost ones. For `./ex5 1` and

```text
0 text hello
1 key 7
2 temp 215
20 temp -5
```

it prints

```text
0: text "hello"
5: key 7
20: temperature -0.5
lost 1
```

The line with `lost` is always printed. The exit status is 0 if nothing was lost, otherwise 1. A line that does not have one of the three forms, or breaks one of the limits: `line N: wrong` on stderr and exit status 2. (The lines that were printed before stay.) A wrong PLACES: `Usage: ex5 PLACES` on stderr and 2.

::: hint
Before you put in a new message with the time `now`, take out everything whose turn comes at `now` or earlier. At the end, take out the rest.
:::

::: hint
−5 tenths are "-0.5". `-5 / 10` is 0, and the sign gets lost. Print the sign separately.
:::

::: solution
```c file=ex5.c std=gnu17 args="1" input="0 text hello\n1 key 7\n2 temp 215\n20 temp -5\n" exit=1
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { MOST = 50 };
enum kind { KEY, TEMPERATURE, TEXT };

struct message {
    enum kind kind;
    long time;
    union {
        int key;
        int tenths;
        char text[14];
    } as;
};

static struct message ring[MOST];
static unsigned int in;
static unsigned int out;
static long ready;                              /* when the control is free again */

static bool parse(const char *line, struct message *m)
{
    char word[14] = "";
    char rest[2] = "";
    int n = 0;

    if (sscanf(line, "%ld key %d %1s", &m->time, &n, rest) == 2) {
        m->kind = KEY;
        m->as.key = n;
        return n >= 0 && n <= 99;
    }
    if (sscanf(line, "%ld temp %d %1s", &m->time, &n, rest) == 2) {
        m->kind = TEMPERATURE;
        m->as.tenths = n;
        return n >= -999 && n <= 9999;
    }
    if (sscanf(line, "%ld text %13s %1s", &m->time, word, rest) == 2) {
        m->kind = TEXT;
        snprintf(m->as.text, sizeof m->as.text, "%s", word);
        return strlen(word) <= 12;
    }
    return false;
}

/* Prints the message, and returns how long its processing takes. */
static long process(const struct message *m)
{
    int size = 0;

    switch (m->kind) {
    case KEY:
        printf("key %d\n", m->as.key);
        return 1;
    case TEMPERATURE:
        size = abs(m->as.tenths);
        printf("temperature %s%d.%d\n", m->as.tenths < 0 ? "-" : "", size / 10, size % 10);
        return 2;
    case TEXT:
        printf("text \"%s\"\n", m->as.text);
        return (long)strlen(m->as.text);
    }
    return 0;
}

/* Takes out everything whose turn comes until now. */
static void run_until(long now, unsigned int places)
{
    while (in != out) {
        const struct message *m = &ring[out % places];
        long start = ready > m->time ? ready : m->time;

        if (start > now) {
            return;
        }
        printf("%ld: ", start);
        ready = start + process(m);
        out++;
    }
}

int main(int argc, char *argv[])
{
    char line[100];
    char *end = NULL;
    long places = argc == 2 ? strtol(argv[1], &end, 10) : 0;
    long before = 0;
    int number = 0;
    int lost = 0;

    if (argc != 2 || end == argv[1] || *end != '\0' || places < 1 || places > MOST) {
        fprintf(stderr, "Usage: ex5 PLACES\n");
        return 2;
    }

    unsigned int size = (unsigned int)places;

    while (fgets(line, sizeof line, stdin) != NULL) {
        struct message m = {0};

        number++;
        if (!parse(line, &m) || m.time < before || m.time > 1000000000) {
            fflush(stdout);
            fprintf(stderr, "line %d: wrong\n", number);
            return 2;
        }
        before = m.time;
        run_until(m.time, size);
        if (in - out == size) {
            lost++;
        } else {
            ring[in % size] = m;
            in++;
            run_until(m.time, size);
        }
    }
    run_until(2000000000, size);
    printf("lost %d\n", lost);
    return lost > 0;
}
```

```output for=ex5.c stream=stdout
0: text "hello"
5: key 7
20: temperature -0.5
lost 1
```

```output for=ex5.c stream=stdout args="5" input="0 text hello\n1 key 7\n2 temp 215\n20 temp -5\n" exit=0
0: text "hello"
5: key 7
6: temperature 21.5
20: temperature -0.5
lost 0
```

```output for=ex5.c stream=stdout args="2" input="" exit=0
lost 0
```

```output for=ex5.c args="2" input="0 key 1\n5 key 100\n" exit=2
0 key 1
0: key 1
5 key 100
line 2: wrong
```

```output for=ex5.c args="51" input="" exit=2
Usage: ex5 PLACES
```

The union stores only what belongs to the kind, and the `switch` without `default` lets the compiler warn if somebody adds a fourth kind and forgets it here.
:::
:::

## Quiz [Core]

```quiz
Q: What does `xQueueSend(queue, &s, 0)` store in the queue?
- [ ] the address of `s` :: It uses the address only to find the bytes.
- [x] a copy of the bytes of `s` :: Yes. After the call, `s` may be changed.
- [ ] a pointer that is copied only when it is received :: Then `s` would have to stay unchanged until then.
why: Queues copy. If you want to send a pointer, the pointer itself is the element.

Q: A task calls `xQueueReceive(queue, &s, portMAX_DELAY)`, and the queue is empty. What does the task cost in the meantime?
- [x] no processor time, only its memory :: Yes. It is blocked until something comes.
- [ ] all the time that is left over :: This would be the case for a loop that asks again and again.
- [ ] a look at the queue in every tick :: The sender wakes the receiver. Nobody has to look.
why: Waiting through the scheduler is free.

Q: 100 messages per second come in, and the receiver can process 90. How long must the queue be?
- [ ] 10 places :: They are full after a second.
- [ ] 100 places :: They are full after ten seconds.
- [x] No length is enough :: Yes. A queue helps only with short peaks.
why: On average, the receiver must be faster than the sender.

Q: You have sent the address of a buffer through a queue. When may the sender write to it again?
- [ ] as soon as `xQueueSend` has returned :: Only the address has been copied, not the contents.
- [ ] after a pause of some milliseconds :: Nobody knows whether this is enough.
- [x] when the receiver has given it back :: Yes, for example through a second queue.
why: Each buffer has exactly one owner at every moment.

Q: A display wants only the newest temperature. What fits best?
- [ ] a queue with 100 places, so that nothing is lost :: Then it shows old values one after the other.
- [x] a queue with one place, and `xQueueOverwrite` :: Yes. The old value is replaced.
- [ ] a global structure :: Then two values that belong together can be mixed.
why: For states, only the newest value counts. For events, each one counts.
```

::: summary
- A queue is a safe ring buffer at which tasks can sleep.
- `xQueueCreate(places, size)`, `xQueueSend(q, &x, ticks)`, `xQueueReceive(q, &x, ticks)`. Always check the result.
- Queues copy. Small things as copies, large ones as pointers, with exactly one owner.
- Two queues, "empty" and "full", make a pool of buffers.
- A queue levels out short peaks. On average, the receiver must be faster.
- Gatekeeper: one task per device. One queue with a `kind` for many sources. One place with `xQueueOverwrite` for the newest value.
- Create all queues before the first task.

| You see | Think of |
|---|---|
| values that do not belong together | global data without protection |
| all messages are equal | the same buffer sent several times |
| messages are missing | queue full, result not checked |
| a task stands still | sends with `portMAX_DELAY` to a full queue |
:::

With queues, tasks need no common data at all. This is the best way, but it does not always work. Sometimes, two tasks must use the same thing: a bus, a file, a table. Then only one may do so at a time. In 1997, such a lock nearly cost NASA a mission on Mars. This is the story of the next chapter.
