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
