#include "FreeRTOS.h"
#include "queue.h"
#include "say.h"
#include "task.h"

static QueueHandle_t latest;                    /* one place: only the newest value */

static void run_sensor(void *context)
{
    (void)context;
    for (uint32_t value = 1;; value++) {
        xQueueOverwrite(latest, &value);
        vTaskDelay(pdMS_TO_TICKS(10));
    }
}

static void run_display(void *context)
{
    uint32_t value = 0;

    (void)context;
    for (int i = 0; i < 3; i++) {
        vTaskDelay(pdMS_TO_TICKS(95));
        xQueuePeek(latest, &value, portMAX_DELAY);      /* look, but leave it there */
        say_number("newest value", value);
    }
    stop();
}

int main(void)
{
    latest = xQueueCreate(1, sizeof(uint32_t));
    if (latest == NULL || xTaskCreate(run_sensor, "sensor", 128, NULL, 2, NULL) != pdPASS
        || xTaskCreate(run_display, "display", 128, NULL, 1, NULL) != pdPASS) {
        say("not enough memory\n");
        return 1;
    }
    vTaskStartScheduler();
    return 1;
}
