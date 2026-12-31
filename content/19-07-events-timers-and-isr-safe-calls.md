# Events, timers and ISR-safe calls

Think of a small radio with a display, a memory card and a sensor. Inside, there is a task with the name `control`, which decides what the device does. These are the events of one second:

| Time | What happens | What the device should do |
|---|---|---|
| 0 ms | power is switched on | wait until sensor, memory card *and* radio are ready, but at most one second |
| 310 ms | somebody presses a button: an interrupt | the control wakes up at once |
| 310 ms | | the light of the display is switched on |
| 450 ms | the button again | the light stays on for a longer time |
| 750 ms | 300 ms without a button | the light is switched off |

With what you know so far, you could build this. A task with `vTaskDelay(1)` could look again and again whether all is ready. Another one could count milliseconds for the light. But then two tasks with 512 bytes of stack each would exist only to count.

An RTOS has a finished tool for each of these three things: a way from a handler into a task, a wait for several events at once, and timers that need no task of their own. This chapter is about these three. And about the most frequent beginner's mistake with FreeRTOS, which you make in interrupt handlers.

::: goals
- Wake up a task from an interrupt handler, at once and safely
- Say which interrupts may call FreeRTOS at all
- Wait for several events with an event group
- Let something happen later, once or regularly, with software timers
- Use a task notification as the cheapest signal
:::

## From a handler into a task [Core]

A handler should be short: note it, and go. The long work belongs somewhere else. In [Fast and safe handlers](18-02-fast-and-safe-handlers.md), this was `main`, or a second handler with a lower priority. With an RTOS, it is a *task* that sleeps until the handler wakes it up.

Here, a button is played by interrupt number 8, which we trigger ourselves. (Its handler has the name `timer0` in our `startup.c`, but there is no timer in this program.) The control is an important task, and it waits for the button. The display is less important, and it is just drawing when the button is pressed:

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

```c file=nvic.h hidden
#ifndef NVIC_H
#define NVIC_H

#include <stdint.h>

/* The interrupt controller of the Cortex-M3. number: the number of the
   peripheral in the manual of the chip, from 0 on. */
#define NVIC_ISER ((volatile uint32_t *)0xE000E100)     /* permit */
#define NVIC_ICER ((volatile uint32_t *)0xE000E180)     /* forbid */
#define NVIC_ISPR ((volatile uint32_t *)0xE000E200)     /* make it wait */
#define NVIC_ICPR ((volatile uint32_t *)0xE000E280)     /* forget it */
#define NVIC_IPR  ((volatile uint8_t *)0xE000E400)      /* priorities, one byte each */

static inline void nvic_enable(unsigned int number)
{
    NVIC_ISER[number / 32] = 1u << number % 32;
}

static inline void nvic_disable(unsigned int number)
{
    NVIC_ICER[number / 32] = 1u << number % 32;
    __asm__ volatile ("dsb\n\tisb");            /* really off from here on */
}

/* As if the peripheral had reported just now. */
static inline void nvic_trigger(unsigned int number)
{
    NVIC_ISPR[number / 32] = 1u << number % 32;
    __asm__ volatile ("dsb\n\tisb");
}

static inline void nvic_forget(unsigned int number)
{
    NVIC_ICPR[number / 32] = 1u << number % 32;
}

static inline void nvic_priority(unsigned int number, uint8_t priority)
{
    NVIC_IPR[number] = priority;
}

#endif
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

void rtos_failed(const char *file, int line)
{
    const char *slash = strrchr(file, '/');     /* only the name, without the folders */

    say("FreeRTOS complains: ");
    say(slash == NULL ? file : slash + 1);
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
    "$KERNEL/tasks.c" "$KERNEL/queue.c" "$KERNEL/list.c" "$KERNEL/timers.c" \
    "$KERNEL/event_groups.c" "$PORT/port.c" "$KERNEL/portable/MemMang/heap_4.c" \
    -o $name.elf
```

```c file=wake.c part
#include "FreeRTOS.h"
#include "nvic.h"
#include "say.h"
#include "semphr.h"
#include "task.h"

enum { BUTTON = 8 };                            /* its interrupt number: timer 0 */

static SemaphoreHandle_t pressed;

/* The interrupt handler. We trigger it ourselves. */
void timer0(void);
void timer0(void)
{
    BaseType_t change = pdFALSE;

    say("  handler\n");
    xSemaphoreGiveFromISR(pressed, &change);
    if (USE_YIELD) {
        portYIELD_FROM_ISR(change);
    }
}

static void run_control(void *context)
{
    (void)context;
    for (;;) {
        xSemaphoreTake(pressed, portMAX_DELAY);
        say_number("    control: woken up at", xTaskGetTickCount());
    }
}

static void run_display(void *context)
{
    (void)context;
    vTaskDelay(10);
    say_number("display: draws at", xTaskGetTickCount());
    nvic_trigger(BUTTON);                       /* just now, somebody presses */
    say_number("display: continues at", xTaskGetTickCount());
    vTaskDelay(10);
    stop();
}

int main(void)
{
    pressed = xSemaphoreCreateBinary();
    if (pressed == NULL || xTaskCreate(run_control, "control", 128, NULL, 3, NULL) != pdPASS
        || xTaskCreate(run_display, "display", 128, NULL, 1, NULL) != pdPASS) {
        say("not enough memory\n");
        return 1;
    }
    nvic_priority(BUTTON, PRIORITY);
    nvic_enable(BUTTON);
    vTaskStartScheduler();
    return 1;
}
```

```console needs="qemu-system-arm FreeRTOS" timeout=60 setup="board() { timeout 20 qemu-system-arm -M mps2-an385 -display none -monitor none -serial stdio -semihosting -icount shift=5 $@; }"
$ bash build.sh wake -DPRIORITY=128 -DUSE_YIELD=1
$ board -kernel wake.elf
display: draws at 10
  handler
    control: woken up at 10
display: continues at 10
```

Follow the order. The display is interrupted in the middle. The handler gives the semaphore, and ends. But after the handler, it is not the display that goes on, but the *control*, because it is more important and has just woken up. Only when it sleeps again does the display continue.

Three things in the handler are new:

**`xSemaphoreGiveFromISR`** in place of `xSemaphoreGive`. ISR stands for *interrupt service routine*, another name for a handler. Nearly every function of FreeRTOS that a handler could need exists a second time with this ending:

| In a task | In a handler |
|---|---|
| `xSemaphoreGive(s)` | `xSemaphoreGiveFromISR(s, &change)` |
| `xQueueSend(q, &x, ticks)` | `xQueueSendFromISR(q, &x, &change)` |
| `xEventGroupSetBits(g, bits)` | `xEventGroupSetBitsFromISR(g, bits, &change)` |
| `xTaskNotifyGive(task)` | `vTaskNotifyGiveFromISR(task, &change)` |
| `xTaskGetTickCount()` | `xTaskGetTickCountFromISR()` |
| `xSemaphoreTake(mutex, ...)` | does not exist: a handler cannot wait for a mutex |

The versions for handlers have no parameter for a waiting time, because a handler must never wait. If a queue is full, `xQueueSendFromISR` fails at once.

**`change`.** `BaseType_t` is the usual number type of FreeRTOS, with `pdFALSE` for 0 and `pdTRUE` for 1. The function writes `pdTRUE` into this variable if it has woken up a task that is more important than the interrupted one. At the beginning, you must set it to `pdFALSE` yourself.

**`portYIELD_FROM_ISR(change)`.** If `change` is true, it asks for PendSV. You know the rest: when all handlers are finished, PendSV changes to the most important task.

What happens if you forget the last line?

```console needs="qemu-system-arm FreeRTOS" timeout=60 setup="board() { timeout 20 qemu-system-arm -M mps2-an385 -display none -monitor none -serial stdio -semihosting -icount shift=5 $@; }"
$ bash build.sh wake -DPRIORITY=128 -DUSE_YIELD=0
$ board -kernel wake.elf
display: draws at 10
  handler
display: continues at 10
    control: woken up at 10
```

The control wakes up, but the display goes on first. The change happens only at the next opportunity: at the next tick, or when the display sleeps by itself, as here.

```timeline alt="With portYIELD_FROM_ISR, the control runs directly after the handler, and then the display goes on. Without it, the display goes on after the handler, and the control runs only at the end."
unit: steps
display (with) | 0-2 draws, 5-8 goes on
handler (with) | 2-3 button
control (with) | 3-5 works
display (without) | 0-2 draws, 3-6 goes on
handler (without) | 2-3 button
control (without) | 6-8 works late
```

This is not a crash. It is a delay between nothing and one tick, here one millisecond, and each time a different one. In this way, a fast device becomes a slow one with jitter, and nobody knows why.

::: mental-model The doorbell and the family
Ben is washing the dishes in a small kitchen, which has room for only one person. The doorbell rings. Ben stops, takes the parcel at the door, and puts a note on Anna's door: "there is something for you" (this is the handler, with `GiveFromISR`). If Anna's work with the parcel is more important than the dishes, Ben now leaves the kitchen to her at once (`portYIELD_FROM_ISR`).

If Ben forgets this last step, he simply goes back to his dishes. Anna has read the note and is ready, but she has to wait until Ben takes a break.

**Where this breaks down:** in a family, two people can work at the same time. Here, there is only one processor. As long as Anna is working, the dishes stand still.
:::

## Which interrupts may call FreeRTOS? [Core]

The handler has the priority 128. With 32, so for a *more* important interrupt, this happens:

```console needs="qemu-system-arm FreeRTOS" timeout=60 setup="board() { timeout 20 qemu-system-arm -M mps2-an385 -display none -monitor none -serial stdio -semihosting -icount shift=5 $@; }"
$ bash build.sh wake -DPRIORITY=32 -DUSE_YIELD=1
$ board -kernel wake.elf
display: draws at 10
  handler
FreeRTOS complains: port.c line 803
```

`configASSERT` has reported a mistake, with a file and a line. If you open this file (`portable/GCC/ARM_CM3/port.c` in the folder of the kernel) at this line, you find a long comment above it, which describes exactly this problem.

The reason is in our `FreeRTOSConfig.h`: `configMAX_SYSCALL_INTERRUPT_PRIORITY` is 64. When FreeRTOS changes its own lists, no handler may disturb it. So it locks the interrupts for a moment. But it does not lock all of them. With `BASEPRI`, it locks only those with a number of 64 and more. More important ones, 0 to 63, can come at any moment, even in the middle of a change of the lists. This is good for them, because the RTOS never makes them late. But in return, they must not call FreeRTOS.

| Number in the NVIC | Is it locked by FreeRTOS? | May it call `...FromISR`? | Good for |
|---|---|---|---|
| 0 to 63 | never | **no** | the few very urgent things: motor control, fast sampling |
| 64 to 254 | for short moments | yes | nearly everything: serial port, buttons, sensors |
| 255 | yes | yes | tick and PendSV, they belong to FreeRTOS |

So for each interrupt, there are two decisions: is it so urgent that even a few microseconds are too much? Then it gets a number below 64, and works without FreeRTOS. All others get 64 or more.

After a reset, every interrupt has the priority 0. So if you forget `nvic_priority`, your handler is in the forbidden area. This is the most frequent mistake of all with FreeRTOS on a Cortex-M. Without `configASSERT`, the program runs, and crashes once a week, when the interrupt comes exactly in the middle of a list.

On many chips, there are only 16 levels, in the upper 4 bits. The chip makers often write the priorities in their libraries as 0 to 15, but `configMAX_SYSCALL_INTERRUPT_PRIORITY` needs the whole byte. Then the 5 of the maker is 5 × 16 = 80 in the register. Our `nvic_priority` takes the number for the register, as the configuration does. The function of the makers, `NVIC_SetPriority`, takes the small number.

## Wait for several things [Core]

At the start, the control has to wait until three parts are ready. The order in which they are finished is not known. A binary semaphore for each one would work, but it is awkward. An **event group** is a number whose bits a task can wait for. Each bit means one event, as with flags in C:

```c file=ready.c part
#include "FreeRTOS.h"
#include "event_groups.h"
#include "say.h"
#include "task.h"

enum { SENSOR_READY = 1u << 0, CARD_READY = 1u << 1, RADIO_READY = 1u << 2 };

static EventGroupHandle_t started;

struct part {
    const char *name;
    uint32_t bit;
    uint32_t time;                              /* so long it takes to start, ms */
};

static const struct part parts[] = {
    {"sensor", SENSOR_READY, 20}, {"card", CARD_READY, 150}, {"radio", RADIO_READY, 80}
};

static void run_part(void *context)
{
    const struct part *part = context;

    vTaskDelay(pdMS_TO_TICKS(part->time));      /* plays the starting */
    say(part->name);
    say_number(" is ready at", xTaskGetTickCount());
    xEventGroupSetBits(started, part->bit);
    vTaskDelay(portMAX_DELAY);
}

static void run_control(void *context)
{
    const EventBits_t all = SENSOR_READY | CARD_READY | RADIO_READY;
    EventBits_t bits = 0;

    (void)context;
    /* Leave the bits set afterwards (pdFALSE), and wait for all (pdTRUE). */
    bits = xEventGroupWaitBits(started, all, pdFALSE, pdTRUE, pdMS_TO_TICKS(LIMIT));
    if ((bits & all) == all) {
        say_number("control: begins at", xTaskGetTickCount());
    } else {
        say_hex("control: gives up, bits", bits);
    }
    stop();
}

int main(void)
{
    BaseType_t ok = pdPASS;

    started = xEventGroupCreate();
    if (started == NULL || xTaskCreate(run_control, "control", 128, NULL, 3, NULL) != pdPASS) {
        ok = pdFAIL;
    }
    for (int i = 0; i < 3 && ok == pdPASS; i++) {
        ok = xTaskCreate(run_part, parts[i].name, 128, (void *)&parts[i], 1, NULL);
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
$ bash build.sh ready -DLIMIT=1000
$ board -kernel ready.elf
sensor is ready at 20
radio is ready at 80
card is ready at 150
control: begins at 150
$ bash build.sh ready -DLIMIT=100
$ board -kernel ready.elf
sensor is ready at 20
radio is ready at 80
control: gives up, bits 0x00000005
```

`xEventGroupWaitBits` has five parameters:

| Parameter | Here | Meaning |
|---|---|---|
| group | `started` | the handle |
| bits | `all` | which bits interest us |
| delete them? | `pdFALSE` | after waking up, should the bits be set to 0? |
| all of them? | `pdTRUE` | `pdTRUE`: wait until *all* are set. `pdFALSE`: *one* is enough |
| time | 1000 or 100 ms | the longest waiting time |

The function also returns if the time is over and not all bits are set. How can one tell the two cases apart? It returns the bits as they were when the task woke up. So always check them. In the second run, the memory card needed too long. The bits are 5, in binary `101`. So the sensor (bit 0) and the radio (bit 2) are there, and the card (bit 1) is missing. The device can now say *what* is missing, and perhaps go on without the card.

```bits
prompt: Which bits must be set so that the control begins?
width: 8
value: 0x05
goal: 0x07
names: - - - - - RADIO CARD SENSOR
```

An event group remembers only *that* something has happened, not how many times, as with every flag. If a bit is set twice before somebody looks, it was one event. If the number matters, take a counting semaphore. If a value belongs to it, take a queue.

## Later, please: software timers [Core]

The light of a display should go off 300 milliseconds after the last key. (On a real device, it would be 30 seconds.) For this, one needs no task of its own. A **software timer** calls a function of yours when its time has come:

```c file=light.c part
#include "FreeRTOS.h"
#include "say.h"
#include "task.h"
#include "timers.h"

static TimerHandle_t light;                     /* once: switches the light off */
static TimerHandle_t blink;                     /* again and again */

static void light_off(TimerHandle_t timer)
{
    (void)timer;
    say_number("light off at", xTaskGetTickCount());
}

static void toggle(TimerHandle_t timer)
{
    (void)timer;
    say_number("    LED at", xTaskGetTickCount());
}

static void key(void)
{
    say_number("key at", xTaskGetTickCount());
    xTimerReset(light, 0);                      /* begins again from now on */
}

static void run_user(void *context)
{
    (void)context;
    xTimerStart(blink, 0);
    key();
    vTaskDelay(pdMS_TO_TICKS(200));
    key();
    vTaskDelay(pdMS_TO_TICKS(100));
    key();
    vTaskDelay(pdMS_TO_TICKS(900));
    stop();
}

int main(void)
{
    light = xTimerCreate("light", pdMS_TO_TICKS(300), pdFALSE, NULL, light_off);
    blink = xTimerCreate("blink", pdMS_TO_TICKS(250), pdTRUE, NULL, toggle);
    if (light == NULL || blink == NULL
        || xTaskCreate(run_user, "user", 128, NULL, 1, NULL) != pdPASS) {
        say("not enough memory\n");
        return 1;
    }
    vTaskStartScheduler();
    return 1;
}
```

```console needs="qemu-system-arm FreeRTOS" timeout=60 setup="board() { timeout 20 qemu-system-arm -M mps2-an385 -display none -monitor none -serial stdio -semihosting -icount shift=5 $@; }"
$ bash build.sh light
$ board -kernel light.elf
key at 0
key at 200
    LED at 250
key at 300
    LED at 500
light off at 600
    LED at 750
    LED at 1000
```

`xTimerCreate` gets a name, a time in ticks, the kind, a number that we do not need, and the function. There are two kinds:

- **once** (`pdFALSE`): the function is called one time. `light` is of this kind.
- **again and again** (`pdTRUE`): the timer starts itself anew each time. `blink` is of this kind.

A new timer does not run yet. `xTimerStart` starts it, and `xTimerStop` stops it. `xTimerReset` lets the time begin again, and also starts it if it was not running. What is the `0` at the end of these calls? They only send an order to the task that looks after the timers, through a queue. If this queue is full, one could wait here. With 0, we do not.

Look at the output: the keys came at 0, 200 and 300. Each one has moved the end, so the light went off at 300 + 300 = 600. This is the typical use of a timer that is called once: something should happen if nothing has happened for a certain time. The time limit for an answer on a serial line works in the same way.

A software timer is not a hardware timer. There can be as many of them as you like, but they are not more exact than one tick, and all of their functions are called by *one* task, the **timer task**. FreeRTOS creates it itself, with the priority `configTIMER_TASK_PRIORITY`.

### The timer task has only one pair of hands

::: mistake Work in the function of a timer
Here, a beep comes every 50 milliseconds. At 120, some data are saved once, and this takes about 100 milliseconds:

```c file=busy.c part
#include "FreeRTOS.h"
#include "say.h"
#include "task.h"
#include "timers.h"

/* Busy for about so many milliseconds of its own time. Measured in QEMU. */
static void work(uint32_t ms)
{
    for (volatile uint32_t i = 0; i < ms * 4600; i++) {
        /* busy */
    }
}

static void beep(TimerHandle_t timer)
{
    (void)timer;
    say_number("beep at", xTaskGetTickCount());
}

/* BROKEN - do not copy: a long job in the function of a timer. */
static void save(TimerHandle_t timer)
{
    (void)timer;
    say_number("  saving begins at", xTaskGetTickCount());
    work(100);
    say("  saving ends\n");
}

static void run_end(void *context)
{
    (void)context;
    vTaskDelay(pdMS_TO_TICKS(290));
    stop();
}

int main(void)
{
    TimerHandle_t beeps = xTimerCreate("beep", pdMS_TO_TICKS(50), pdTRUE, NULL, beep);
    TimerHandle_t once = xTimerCreate("save", pdMS_TO_TICKS(120), pdFALSE, NULL, save);

    if (beeps == NULL || once == NULL || xTimerStart(beeps, 0) != pdPASS
        || xTimerStart(once, 0) != pdPASS
        || xTaskCreate(run_end, "end", 128, NULL, 1, NULL) != pdPASS) {
        say("not enough memory\n");
        return 1;
    }
    vTaskStartScheduler();
    return 1;
}
```

```console needs="qemu-system-arm FreeRTOS" timeout=60 setup="board() { timeout 20 qemu-system-arm -M mps2-an385 -display none -monitor none -serial stdio -semihosting -icount shift=5 $@; }"
$ bash build.sh busy
$ board -kernel busy.elf
beep at 50
beep at 100
  saving begins at 120
  saving ends
beep at 223
beep at 223
beep at 250
```

**What you see:** the beep that was due at 150 comes at 223, and the one that was due at 200 directly behind it. (223 and not 220, because our "about 100 milliseconds" are a little longer.)

**Why:** both functions are called by the same task, one after the other. As long as `save` works, no other timer can do anything. With `vTaskDelay` in such a function, it would be the same: the timer task would sleep, and all timers with it.

**How to avoid it:** the function of a timer follows the same rules as a handler: short, and never wait. It gives a semaphore or sends to a queue with a waiting time of 0. The work is done by a task.
:::

::: fun-fact The timer that silenced the sky
On 14 September 2004, the air traffic controllers of Los Angeles suddenly could not talk to any aircraft. In their area, there were about 800 aircraft. The controllers saw on their screens how some of them came too close to each other, and could not warn the pilots. They used their own mobile phones to call other control centres. Nobody was hurt, but there were several dangerous situations.

The radio system contained a counter that counted down in milliseconds, from the largest number with 32 bits. This takes 49.7 days. At 0, the system switched itself off. The mistake was known. Until it was corrected, there was a rule: a technician has to restart the system in good time, so that the counter begins again. This time, the restart had been forgotten.

A timer that runs out must have a meaning that somebody has thought about. And a rule that people must remember is not a repair. Afterwards, the software was changed so that it sets the counter back by itself.
:::

## The cheapest signal: notifications [Core]

A semaphore needs memory of its own, and must be created. But often, there is exactly one task that waits, and this is known. For this case, each task has a small counter built in: the **task notification**. The handler makes it larger by one, and the task sleeps until it is not 0:

```c file=notify.c part
#include "FreeRTOS.h"
#include "nvic.h"
#include "say.h"
#include "task.h"

enum { RECEIVER = 8 };

static TaskHandle_t reader;

void timer0(void);
void timer0(void)                               /* plays a byte that has arrived */
{
    BaseType_t change = pdFALSE;

    vTaskNotifyGiveFromISR(reader, &change);
    portYIELD_FROM_ISR(change);
}

static void run_reader(void *context)
{
    (void)context;
    for (;;) {
        /* Sleeps until the counter is not 0, sets it to 0, returns the old value. */
        uint32_t events = ulTaskNotifyTake(pdTRUE, portMAX_DELAY);

        say_number("reader: events", events);
        vTaskDelay(pdMS_TO_TICKS(20));          /* works for a while */
    }
}

static void run_hardware(void *context)
{
    (void)context;
    for (int i = 0; i < 6; i++) {
        nvic_trigger(RECEIVER);
        vTaskDelay(pdMS_TO_TICKS(8));
    }
    vTaskDelay(pdMS_TO_TICKS(50));
    stop();
}

int main(void)
{
    if (xTaskCreate(run_reader, "reader", 128, NULL, 3, &reader) != pdPASS
        || xTaskCreate(run_hardware, "hardware", 128, NULL, 1, NULL) != pdPASS) {
        say("not enough memory\n");
        return 1;
    }
    nvic_priority(RECEIVER, 128);
    nvic_enable(RECEIVER);
    vTaskStartScheduler();
    return 1;
}
```

```console needs="qemu-system-arm FreeRTOS" timeout=60 setup="board() { timeout 20 qemu-system-arm -M mps2-an385 -display none -monitor none -serial stdio -semihosting -icount shift=5 $@; }"
$ bash build.sh notify
$ board -kernel notify.elf
reader: events 1
reader: events 2
reader: events 2
reader: events 1
```

A byte arrives every 8 milliseconds, at 0, 8, 16, 24, 32 and 40. But the reader is busy for 20 milliseconds each time. (We play this with a `vTaskDelay`.) So it takes the first one at 0. At 20, it finds two, those of 8 and 16. At 40, it finds those of 24 and 32. The last one remains for the next round. `ulTaskNotifyTake(pdTRUE, ...)` returns how many there were, and sets the counter back to 0. So nothing is lost: 1 + 2 + 2 + 1 = 6.

FreeRTOS says that this is clearly faster than a semaphore, and it needs no additional memory. So for "a handler wakes up *one* certain task", it is the first choice. For everything else, the other tools are clearer:

| Question | Tool |
|---|---|
| wake up one certain task from a handler | task notification |
| something has happened, anybody may wait | binary or counting semaphore |
| a value has to be passed on | queue |
| wait for several events, all or one of them | event group |
| several tasks should wake up from the same event | event group |
| do something later, or regularly, and short | software timer |
| protect a common thing | mutex, or better a gatekeeper |

::: tip Draw your tasks
Before you write the first line, draw a picture: a box for each task and each handler, and an arrow for each queue, semaphore or notification between them. Write the priority into each box. If there are more than about eight boxes, or arrows in a circle, think again. This picture belongs into the documentation, because nobody can read it from the source code.
:::

::: in-firmware The serial port, now with a task
In [UART with interrupts](17-09-uart-with-interrupts.md), the handler put each byte into a ring, and `main` looked there from time to time. With an RTOS, the handler puts the byte into a *stream buffer* (`xStreamBufferSendFromISR`), and the task sleeps in `xStreamBufferReceive` until something comes, or until 100 milliseconds have passed without a byte. This last case is useful: it means "the message is finished", or "the cable is broken".
:::

More mistakes, in one line each:

- `xSemaphoreGive` without `FromISR` in a handler. With `configASSERT`, you get a message from `port.c`. Without it, the lists are destroyed at some time.
- `change` is not set to `pdFALSE` at the beginning. Then it contains any value.
- `portYIELD_FROM_ISR` in the middle of the handler. It works on a Cortex-M, but on other processors, the rest of the handler is not executed. Always put it at the very end.
- `xTimerStart` before `vTaskStartScheduler` is allowed. But the time of the timer begins to run only when the scheduler has started.
- Bits 24 to 31 of an event group are used by FreeRTOS itself. So 24 bits are left for you.

::: wondering
**Why are there two versions of each function at all?** The one for tasks may let the task sleep, and asks the scheduler itself for a change. Neither makes sense in a handler. Some other systems have only one version, which checks at each call where it is. This is more convenient, but a little slower.

**Can a handler interrupt the scheduler?** Handlers with a number below 64 can, at any time. The others can do so except in the short locked pieces. This is why these pieces belong to the calculation of the latency in [chapter 18-02](18-02-fast-and-safe-handlers.md).

**Which priority should the timer task have?** Usually a high one, because its functions are short, and nobody wants them to be late. If it is low, all timers wait as long as any more important task is working.
:::

## Work from a handler without a task [Deeper]

Sometimes, a handler has something to do that is too long for it, but it is not worth a task of its own. With `xTimerPendFunctionCallFromISR`, it can hand over a function and two parameters to the timer task. The function is then called there, as if it were the function of a timer. (In `FreeRTOSConfig.h`, `INCLUDE_xTimerPendFunctionCall` must be 1.)

By the way, `xEventGroupSetBitsFromISR` works in this way inside. To set bits, one has to look through the list of all waiting tasks, and nobody knows how long it is. This would be too long for a handler. So the timer task does it, and the same setting is needed for this function. The consequence: if the timer task has a low priority, the bits are set late, although the handler has long finished.

## Exercises [Core]

The exercises run on the PC. Save your answers in `my-work/19-07/`.

::: exercise 1 When does the light go off?
What does this program print? It plays a timer that is called once, in steps of 100 milliseconds. A `k` means that a key is pressed.

```c file=ex1.c std=gnu17
#include <stdbool.h>
#include <stdio.h>

enum { STEP = 100, TIME = 300 };

int main(void)
{
    const char *keys = "k..k.k.....k....";
    bool on = false;
    int off_at = 0;

    for (int i = 0; keys[i] != '\0'; i++) {
        int now = i * STEP;

        if (on && now == off_at) {
            on = false;
            printf("%d off\n", now);
        }
        if (keys[i] == 'k') {
            off_at = now + TIME;
            if (!on) {
                printf("%d on\n", now);
            }
            on = true;
        }
    }
    return 0;
}
```

::: hint
Look closely at what happens at 300. The light goes off, and a key is pressed.
:::

::: solution
```output for=ex1.c
0 on
300 off
300 on
800 off
1100 on
1400 off
```

At 300, the timer has just run out, and the key switches the light on again in the same moment. In a real device, one would see a short flicker. The key at 500 moves the end from 600 to 800.
:::
:::

::: exercise 2 Is it enough?
Complete `is_satisfied`. It decides whether a task that waits for an event group may wake up. `wanted` are the bits it waits for. If `all` is `true`, all of them must be set, otherwise at least one. Other bits do not matter.

```c file=ex2-start.c std=gnu17 starter
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

static bool is_satisfied(uint32_t bits, uint32_t wanted, bool all)
{
    /* TODO */
    (void)bits;
    (void)wanted;
    (void)all;
    return false;
}

int main(void)
{
    const uint32_t bits[] = {0x0, 0x1, 0x5, 0x7, 0xF8};

    for (int i = 0; i < 5; i++) {
        printf("%02x: all %d, one %d\n", (unsigned int)bits[i], is_satisfied(bits[i], 0x7, true),
               is_satisfied(bits[i], 0x7, false));
    }
    return 0;
}
```

::: hint
`bits & wanted` leaves only the bits that are both set and wanted.
:::

::: solution
```c file=ex2.c std=gnu17
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

static bool is_satisfied(uint32_t bits, uint32_t wanted, bool all)
{
    uint32_t found = bits & wanted;

    return all ? found == wanted : found != 0;
}

int main(void)
{
    const uint32_t bits[] = {0x0, 0x1, 0x5, 0x7, 0xF8};

    for (int i = 0; i < 5; i++) {
        printf("%02x: all %d, one %d\n", (unsigned int)bits[i], is_satisfied(bits[i], 0x7, true),
               is_satisfied(bits[i], 0x7, false));
    }
    return 0;
}
```

```output for=ex2.c
00: all 0, one 0
01: all 0, one 1
05: all 0, one 1
07: all 1, one 1
f8: all 0, one 0
```

`0xF8` contains many bits, but none of the wanted ones.
:::
:::

::: exercise 3 Who may call FreeRTOS?
This program checks a list of interrupts. An interrupt that calls FreeRTOS must have a number of `LIMIT` or more, but less than 256. An interrupt that does not call it may have any number from 0 to 255. The author has mixed up what "more important" means, and has forgotten the limits 0 and 255. Correct `is_right`.

```c file=ex3-start.c std=gnu17 starter
#include <stdbool.h>
#include <stdio.h>

enum { LIMIT = 64 };                    /* configMAX_SYSCALL_INTERRUPT_PRIORITY */

struct interrupt {
    const char *name;
    int priority;
    bool calls_rtos;
};

static bool is_right(const struct interrupt *n)
{
    return !n->calls_rtos || n->priority <= LIMIT;
}

int main(void)
{
    const struct interrupt list[] = {
        {"motor", 0, false}, {"button", 0, true}, {"serial", 64, true}, {"sensor", 128, true},
        {"radio", 63, true}, {"clock", 300, false}
    };

    for (int i = 0; i < 6; i++) {
        printf("%s: %s\n", list[i].name, is_right(&list[i]) ? "ok" : "WRONG");
    }
    return 0;
}
```

::: hint
First check the range that is valid for all. Then check the additional condition.
:::

::: solution
```c file=ex3.c std=gnu17
#include <stdbool.h>
#include <stdio.h>

enum { LIMIT = 64 };                    /* configMAX_SYSCALL_INTERRUPT_PRIORITY */

struct interrupt {
    const char *name;
    int priority;
    bool calls_rtos;
};

static bool is_right(const struct interrupt *n)
{
    return n->priority >= 0 && n->priority <= 255 && (!n->calls_rtos || n->priority >= LIMIT);
}

int main(void)
{
    const struct interrupt list[] = {
        {"motor", 0, false}, {"button", 0, true}, {"serial", 64, true}, {"sensor", 128, true},
        {"radio", 63, true}, {"clock", 300, false}
    };

    for (int i = 0; i < 6; i++) {
        printf("%s: %s\n", list[i].name, is_right(&list[i]) ? "ok" : "WRONG");
    }
    return 0;
}
```

```output for=ex3.c
motor: ok
button: WRONG
serial: ok
sensor: ok
radio: WRONG
clock: WRONG
```

The button has the priority 0, probably because somebody has forgotten to set it. This is exactly the mistake that the wrong version of the check would have approved.
:::
:::

::: exercise 4 Your own timers
Write `ex4.c`, which plays the timer task. `./ex4 END` reads one timer per line from standard input: `NAME once MS` or `NAME every MS`. All of them are started at time 0. The program prints each call until the time END (inclusive), in the order of the time. For `./ex4 600` and

```text
blink every 250
light once 300
beep every 200
```

it prints

```text
200 beep
250 blink
300 light
400 beep
500 blink
600 beep
```

If several are due at the same time, they come in the order of the input. NAME has at most 15 characters, MS is from 1 to 1,000,000, END from 0 to 1,000,000. There are from 0 to 20 timers. A wrong line, or too many: `line N: wrong` on stderr and exit status 2. A wrong END: `Usage: ex4 END` on stderr and 2. Otherwise, the exit status is 0.

::: hint
Note for each timer when it is due next. Again and again, look for the one with the smallest time.
:::

::: hint
After the call, a timer of the kind `once` is due "never". Use a very large number for this, such as `LONG_MAX`.
:::

::: solution
```c file=ex4.c std=gnu17 args="600" input="blink every 250\nlight once 300\nbeep every 200\n"
#include <limits.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { MOST = 20, LARGEST = 1000000 };

struct timer {
    char name[17];
    long period;
    long due;
    bool again;
};

static bool parse(const char *line, struct timer *t)
{
    char kind[7] = "";
    char rest[2] = "";

    if (sscanf(line, "%16s %6s %ld %1s", t->name, kind, &t->period, rest) != 3
        || strlen(t->name) > 15) {
        return false;
    }
    t->again = strcmp(kind, "every") == 0;
    t->due = t->period;
    return (t->again || strcmp(kind, "once") == 0) && t->period >= 1 && t->period <= LARGEST;
}

int main(int argc, char *argv[])
{
    struct timer timers[MOST] = {0};
    char line[100];
    char *end = NULL;
    long last = argc == 2 ? strtol(argv[1], &end, 10) : -1;
    int count = 0;

    if (argc != 2 || end == argv[1] || *end != '\0' || last < 0 || last > LARGEST) {
        fprintf(stderr, "Usage: ex4 END\n");
        return 2;
    }
    while (fgets(line, sizeof line, stdin) != NULL) {
        if (count == MOST || !parse(line, &timers[count])) {
            fprintf(stderr, "line %d: wrong\n", count + 1);
            return 2;
        }
        count++;
    }
    for (;;) {
        struct timer *next = NULL;

        for (int i = 0; i < count; i++) {
            if (next == NULL || timers[i].due < next->due) {
                next = &timers[i];
            }
        }
        if (next == NULL || next->due > last) {
            return 0;
        }
        printf("%ld %s\n", next->due, next->name);
        next->due = next->again ? next->due + next->period : LONG_MAX;
    }
}
```

```output for=ex4.c stream=stdout
200 beep
250 blink
300 light
400 beep
500 blink
600 beep
```

```output for=ex4.c stream=stdout args="10" input="a every 5\nb once 5\nc every 10\n" exit=0
5 a
5 b
10 a
10 c
```

```output for=ex4.c args="10" input="a often 5\n" exit=2
a often 5
line 1: wrong
```

```output for=ex4.c args="-1" input="" exit=2
Usage: ex4 END
```

FreeRTOS keeps the timers in a list that is sorted by time. So it only has to look at the first one. If it is not due yet, the timer task sleeps until exactly then.
:::
:::

::: challenge 5 Who wakes up?
Write `ex5.c`. It plays an event group with 8 bits and up to 10 waiting tasks. At the beginning, all bits are 0. The commands on standard input, one per line:

- `wait NAME all BITS` or `wait NAME one BITS`: the task waits. BITS is a hexadecimal number from 1 to ff. If the condition is already true, it goes on at once.
- `take NAME all BITS` or `take NAME one BITS`: the same, but when the task wakes up, the bits it has waited for are deleted.
- `set BITS`: sets these bits.
- `clear BITS`: deletes these bits.

When a task goes on, print its name and the bits as they were at this moment, before anything is deleted: `NAME xx`. If one `set` wakes up several tasks, *all* of them see the same bits, and only then are the bits deleted that anybody wants to have deleted. The tasks are printed in the order in which they began to wait. For

```text
wait control all 7
take button one 8
set 1
set e
set 8
clear 1
wait late one 1
```

it prints

```text
control 0f
button 0f
end: bits 0e, waiting: late
```

The last line always shows the bits and the names of all that still wait, separated by one blank, or `nobody`. A task that is already waiting cannot wait again. NAME has at most 15 characters. A wrong line, or an 11th waiting task: `line N: wrong` on stderr and exit status 2. Otherwise, the exit status is 0.

::: hint
Read hexadecimal numbers with `%x` into an `unsigned int`. After `set`, go through all waiting tasks, and collect in a variable which bits are to be deleted.
:::

::: hint
Handle `wait` and `take` in the same way: put the task into the list, and then call the function that wakes up everybody whose condition is true.
:::

::: solution
```c file=ex5.c std=gnu17 input="wait control all 7\ntake button one 8\nset 1\nset e\nset 8\nclear 1\nwait late one 1\n"
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

enum { MOST = 10 };

struct waiting {
    char name[17];
    unsigned int wanted;
    bool all;
    bool take;
};

static struct waiting list[MOST];
static int count;
static unsigned int bits;

/* Wakes up everybody whose condition is true. */
static void wake(void)
{
    unsigned int taken = 0;
    int left = 0;

    for (int i = 0; i < count; i++) {
        unsigned int found = bits & list[i].wanted;

        if (list[i].all ? found == list[i].wanted : found != 0) {
            printf("%s %02x\n", list[i].name, bits);
            taken |= list[i].take ? list[i].wanted : 0;
        } else {
            list[left] = list[i];               /* close the gap */
            left++;
        }
    }
    count = left;
    bits &= ~taken;
}

static bool begin_waiting(const char *command, const char *name, const char *how, unsigned int n)
{
    struct waiting *w = &list[count];

    if (count == MOST || strlen(name) > 15 || (strcmp(how, "all") != 0 && strcmp(how, "one") != 0)) {
        return false;
    }
    for (int i = 0; i < count; i++) {
        if (strcmp(list[i].name, name) == 0) {
            return false;
        }
    }
    snprintf(w->name, sizeof w->name, "%s", name);
    w->wanted = n;
    w->all = how[0] == 'a';
    w->take = command[0] == 't';
    count++;
    return true;
}

static bool execute(const char *line)
{
    char command[6] = "";
    char name[17] = "";
    char how[4] = "";
    char rest[2] = "";
    unsigned int n = 0;

    if (sscanf(line, "%5s %x %1s", command, &n, rest) == 2 && n >= 1 && n <= 0xff) {
        if (strcmp(command, "set") == 0) {
            bits |= n;
            wake();
            return true;
        }
        if (strcmp(command, "clear") == 0) {
            bits &= ~n;
            return true;
        }
    }
    if (sscanf(line, "%5s %16s %3s %x %1s", command, name, how, &n, rest) != 4 || n < 1 || n > 0xff
        || (strcmp(command, "wait") != 0 && strcmp(command, "take") != 0)
        || !begin_waiting(command, name, how, n)) {
        return false;
    }
    wake();
    return true;
}

int main(void)
{
    char line[100];

    for (int number = 1; fgets(line, sizeof line, stdin) != NULL; number++) {
        if (!execute(line)) {
            fprintf(stderr, "line %d: wrong\n", number);
            return 2;
        }
    }
    printf("end: bits %02x, waiting:", bits);
    for (int i = 0; i < count; i++) {
        printf(" %s", list[i].name);
    }
    printf("%s\n", count == 0 ? " nobody" : "");
    return 0;
}
```

```output for=ex5.c stream=stdout
control 0f
button 0f
end: bits 0e, waiting: late
```

```output for=ex5.c stream=stdout input="set 3\ntake a one 1\ntake b one 1\n" exit=0
a 03
end: bits 02, waiting: b
```

```output for=ex5.c stream=stdout input="" exit=0
end: bits 00, waiting: nobody
```

```output for=ex5.c input="wait a all 0\n" exit=2
wait a all 0
line 1: wrong
```

```output for=ex5.c input="wait a all 1\nwait a one 2\n" exit=2
wait a all 1
wait a one 2
line 2: wrong
```

`set e` sets three bits at once, and both tasks have their condition with it. That everybody sees the same bits before something is deleted is also what FreeRTOS promises. Otherwise, it would depend on the order whether a task wakes up.
:::
:::

## Quiz [Core]

```quiz
Q: A handler has the NVIC priority 0 and calls `xQueueSendFromISR`. `configMAX_SYSCALL_INTERRUPT_PRIORITY` is 64. What is right?
- [ ] This is good, because it is the most important interrupt. :: Exactly for this reason, it must not call FreeRTOS.
- [x] This is a mistake: only interrupts with a number of 64 or more may do so. :: Yes. FreeRTOS does not lock the others.
- [ ] It does not matter, because the function ends with `FromISR`. :: The name alone is not enough.
why: After a reset, all priorities are 0. Always set them.

Q: What does `portYIELD_FROM_ISR(change)` do?
- [x] It makes sure that a more important task that has just woken up runs directly after the handler. :: Yes. Without it, this happens only at some later time.
- [ ] It ends the handler at once. :: The handler should be finished anyway at this point.
- [ ] It gives the semaphore to the task. :: This has already been done by `...GiveFromISR`.
why: It asks for PendSV if `change` is true.

Q: A task should begin only when the card *and* the radio are ready. What fits best?
- [ ] a queue :: No values are passed on here.
- [ ] a mutex :: Nothing has to be protected.
- [x] an event group with two bits :: Yes, with "all of them" as the condition.
why: One bit per event, and one can wait for all or for one of them.

Q: The function of a software timer writes to a memory card and needs 50 ms. What happens?
- [ ] Nothing special, each timer has a task of its own. :: All of them share a single one.
- [x] All other timers are up to 50 ms late. :: Yes. The function should only wake up a task.
- [ ] The tick stops for 50 ms. :: The tick is an interrupt and goes on.
why: One timer task for all timers.

Q: `xTimerReset` is called for a timer of 300 ms after 200 ms. When does its function run?
- [ ] after 300 ms :: This was the old end.
- [x] after 500 ms :: Yes, 200 + 300. The time begins again.
- [ ] at once :: Resetting does not call the function.
why: In this way, one says "after 300 ms of quiet".
```

::: summary
- Handler: `...FromISR`, then `portYIELD_FROM_ISR(change)` at the very end. `change` begins with `pdFALSE`.
- Only interrupts with a number of `configMAX_SYSCALL_INTERRUPT_PRIORITY` or more may call FreeRTOS. Priority 0 may not.
- Event group: one bit per event. Wait for all or for one, and check the returned bits.
- Software timer: once or again and again. All functions run in one timer task, so they must be short.
- `xTimerReset`: "after so much time of quiet".
- Task notification: the cheapest way to wake up one certain task.

| You see | Think of |
|---|---|
| "FreeRTOS complains", `port.c`, in a handler | priority below 64, or `FromISR` is missing |
| reacts sometimes a millisecond late | `portYIELD_FROM_ISR` is missing |
| all timers are late together | a long function in the timer task |
| waits forever at the start | one bit is never set, and there is no time limit |
:::

You can now build a complete device with tasks. But one number was always only a guess: `128`, the size of the stacks. If it is too large, the RAM is soon full. If it is too small, something much worse happens. How to find the right size, and how FreeRTOS notices a stack that is too small, is in the next chapter.
