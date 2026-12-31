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
