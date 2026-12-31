#include "critical.h"
#include "mini.h"
#include "say.h"
#include "systick.h"

#define ICSR (*(volatile uint32_t *)0xE000ED04)
#define PENDSV_PRIORITY (*(volatile uint8_t *)0xE000ED22)
#define SYSTICK_PRIORITY (*(volatile uint8_t *)0xE000ED23)

enum { MOST = 8, IDLE_WORDS = 64, PENDSV_SET = 1u << 28, THUMB = 1u << 24 };

static struct task *tasks[MOST];
static uint32_t count;
static uint32_t current;                /* index in tasks */
static bool running;                    /* false until the first task runs */
static volatile uint32_t ticks;

static struct task idle_task;
__attribute__((aligned(8))) static uint32_t idle_stack[IDLE_WORDS];

static void ended(void)
{
    say("a task has ended\n");
    stop();
}

static void idle(void)
{
    for (;;) {
        __asm__ volatile ("wfi");       /* sleep until the next interrupt */
    }
}

static void add(struct task *t, void (*function)(void), uint32_t *stack, uint32_t words,
                uint32_t priority)
{
    uint32_t *sp = stack + words;

    *--sp = THUMB;                              /* xpsr */
    *--sp = (uint32_t)function;                 /* pc */
    *--sp = (uint32_t)ended;                    /* lr */
    for (int i = 0; i < 13; i++) {
        *--sp = 0;
    }
    t->sp = sp;
    t->priority = priority;
    t->asleep = false;
    tasks[count] = t;
    count++;
}

bool task_create(struct task *t, void (*function)(void), uint32_t *stack, uint32_t words,
                 uint32_t priority)
{
    if (count == 0) {                           /* place 0 is for the idle task */
        add(&idle_task, idle, idle_stack, IDLE_WORDS, 0);
    }
    if (count == MOST) {
        return false;
    }
    add(t, function, stack, words, priority);
    return true;
}

/* The most important task that is awake. With equal priorities, take turns:
   the search begins behind the current one. */
static uint32_t choose(void)
{
    uint32_t best = 0;                          /* the idle task, always awake */

    for (uint32_t i = 1; i <= count; i++) {
        uint32_t k = (current + i) % count;

        if (!tasks[k]->asleep && tasks[k]->priority > tasks[best]->priority) {
            best = k;
        }
    }
    return best;
}

__attribute__((used)) static uint32_t *next_stack(uint32_t *old)
{
    uint32_t state = critical_begin();

    if (running) {
        tasks[current]->sp = old;
    }
    running = true;
    current = choose();
    critical_end(state);
    return tasks[current]->sp;
}

void pendsv(void);
__attribute__((naked)) void pendsv(void)
{
    __asm__ volatile ("mrs r0, psp\n\t"
                      "stmdb r0!, {r4-r11}\n\t"
                      "bl next_stack\n\t"
                      "ldmia r0!, {r4-r11}\n\t"
                      "msr psp, r0\n\t"
                      "mvn lr, #2\n\t"
                      "bx lr");
}

void systick(void);
void systick(void)
{
    ticks++;
    for (uint32_t i = 0; i < count; i++) {
        if (tasks[i]->asleep && ticks - tasks[i]->wake < 0x80000000u) {
            tasks[i]->asleep = false;
        }
    }
    ICSR = PENDSV_SET;                          /* perhaps somebody else's turn */
}

uint32_t ticks_now(void)
{
    return ticks;
}

void task_sleep_until(uint32_t wake)
{
    uint32_t state = critical_begin();

    if (ticks - wake >= 0x80000000u) {          /* still in the future */
        tasks[current]->wake = wake;
        tasks[current]->asleep = true;
        ICSR = PENDSV_SET;
    }
    critical_end(state);                        /* here, pendsv takes over */
    __asm__ volatile ("isb");
}

void task_sleep(uint32_t ms)
{
    task_sleep_until(ticks + ms);
}

void tasks_start(void)
{
    static uint32_t nowhere[8];

    PENDSV_PRIORITY = 255;
    SYSTICK_PRIORITY = 255;
    __asm__ volatile ("msr psp, %0" : : "r" (nowhere + 8));
    systick_start(1000);
    ICSR = PENDSV_SET;
    for (;;) {
        /* never reached again after the first change */
    }
}
