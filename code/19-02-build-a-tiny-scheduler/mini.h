#ifndef MINI_H
#define MINI_H

#include <stdbool.h>
#include <stdint.h>

struct task {
    uint32_t *sp;                       /* where its registers are, while it waits */
    uint32_t priority;                  /* a larger number is more important */
    uint32_t wake;                      /* until when it sleeps */
    bool asleep;
};

/* The stack must be aligned to 8 bytes. priority: 1 or more. Call it before
   tasks_start. false: too many tasks. */
bool task_create(struct task *t, void (*function)(void), uint32_t *stack, uint32_t words,
                 uint32_t priority);

/* Starts SysTick and the most important task. Never returns. */
void tasks_start(void);

uint32_t ticks_now(void);               /* milliseconds since the start */

/* Only for tasks: sleep until this time, or for so long. */
void task_sleep_until(uint32_t wake);
void task_sleep(uint32_t ms);

#endif
