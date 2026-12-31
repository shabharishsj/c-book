#include <string.h>

#include "FreeRTOS.h"
#include "say.h"
#include "task.h"

enum { STACK_WORDS = 128 };

/* Works with so many bytes on the stack. */
static __attribute__((noinline)) char use(uint32_t bytes)
{
    volatile char buffer[bytes];                /* only for this test */

    for (uint32_t i = 0; i < bytes; i++) {
        buffer[i] = 1;
    }
    return buffer[0];
}

static void run_worker(void *context)
{
    const uint32_t *bytes = context;

    for (;;) {
        (void)use(*bytes);
        vTaskDelay(pdMS_TO_TICKS(10));
    }
}

static TaskHandle_t workers[3];

static void run_report(void *context)
{
    (void)context;
    vTaskDelay(pdMS_TO_TICKS(100));
    for (int i = 0; i < 3; i++) {
        uint32_t left = uxTaskGetStackHighWaterMark(workers[i]);

        say(pcTaskGetName(workers[i]));
        say_number(": words never used", left);
    }
    stop();
}

int main(void)
{
    static const uint32_t bytes[3] = {8, 100, 300};
    static const char *const names[3] = {"small", "middle", "large"};
    BaseType_t ok = xTaskCreate(run_report, "report", STACK_WORDS, NULL, 1, NULL);

    for (int i = 0; i < 3 && ok == pdPASS; i++) {
        ok = xTaskCreate(run_worker, names[i], STACK_WORDS, (void *)&bytes[i], 2, &workers[i]);
    }
    if (ok != pdPASS) {
        say("not enough memory\n");
        return 1;
    }
    vTaskStartScheduler();
    return 1;
}
