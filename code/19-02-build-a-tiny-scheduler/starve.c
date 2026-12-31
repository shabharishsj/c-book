#include "mini.h"
#include "say.h"

enum { WORDS = 128 };

__attribute__((aligned(8))) static uint32_t waiter_stack[WORDS];
__attribute__((aligned(8))) static uint32_t sensor_stack[WORDS];
static struct task waiter_task;
static struct task sensor_task;
static volatile bool ready;

/* BROKEN - do not copy: waits without sleeping. */
static void run_waiter(void)
{
    uint32_t start = ticks_now();

    while (!ready && ticks_now() - start < 500) {
        /* look again and again */
    }
    say(ready ? "waiter: here it is\n" : "waiter: nothing after 500 ms\n");
    stop();
}

static void run_sensor(void)
{
    task_sleep(10);
    ready = true;
    task_sleep(1000);
}

int main(void)
{
    if (!task_create(&waiter_task, run_waiter, waiter_stack, WORDS, 2)
        || !task_create(&sensor_task, run_sensor, sensor_stack, WORDS, 1)) {
        return 1;
    }
    tasks_start();
    return 0;
}
