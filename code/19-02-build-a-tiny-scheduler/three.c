#include "deadline.h"
#include "mini.h"
#include "say.h"

enum { WORDS = 128 };

__attribute__((aligned(8))) static uint32_t valve_stack[WORDS];
__attribute__((aligned(8))) static uint32_t buttons_stack[WORDS];
__attribute__((aligned(8))) static uint32_t display_stack[WORDS];
static struct task valve_task;
static struct task buttons_task;
static struct task display_task;

static struct deadline valve = {.limit = 5};
static struct deadline buttons = {.limit = 50};
static struct deadline display = {.limit = 200};

/* Busy for about so many milliseconds of its own time. Measured in QEMU. */
static void work(uint32_t ms)
{
    for (volatile uint32_t i = 0; i < ms * 4600; i++) {
        /* busy */
    }
}

static void run_valve(void)
{
    for (uint32_t due = 10;; due += 10) {
        task_sleep_until(due);
        work(1);
        deadline_done(&valve, due, ticks_now());
    }
}

static void run_buttons(void)
{
    for (uint32_t due = 50;; due += 50) {
        task_sleep_until(due);
        work(2);
        deadline_done(&buttons, due, ticks_now());
    }
}

static void run_display(void)
{
    for (uint32_t due = 200; due <= 1000; due += 200) {
        task_sleep_until(due);
        work(30);                            /* in one piece */
        deadline_done(&display, due, ticks_now());
    }
    say_number("valve: worst", valve.worst);
    say_number("       late", valve.late);
    say_number("buttons: worst", buttons.worst);
    say_number("         late", buttons.late);
    say_number("display: worst", display.worst);
    say_number("         late", display.late);
    stop();
}

int main(void)
{
    if (!task_create(&valve_task, run_valve, valve_stack, WORDS, 3)
        || !task_create(&buttons_task, run_buttons, buttons_stack, WORDS, 2)
        || !task_create(&display_task, run_display, display_stack, WORDS, 1)) {
        say("too many tasks\n");
        return 1;
    }
    tasks_start();
    return 0;
}
