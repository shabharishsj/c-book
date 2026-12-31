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
