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
