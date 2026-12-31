#include <stdbool.h>

#include "FreeRTOS.h"
#include "queue.h"
#include "say.h"
#include "task.h"

struct sample {
    TickType_t time;
    int32_t tenths;                             /* 215 is 21.5 degrees */
};

static QueueHandle_t samples;

static void run_sensor(void *context)
{
    TickType_t due = 0;
    int32_t tenths = 210;

    (void)context;
    for (;;) {
        struct sample s = {.time = due, .tenths = tenths};

        if (xQueueSend(samples, &s, 0) != pdPASS) {
            say("queue full\n");
        }
        tenths += 5;                            /* plays a warmer room */
        xTaskDelayUntil(&due, pdMS_TO_TICKS(100));
    }
}

static void run_display(void *context)
{
    struct sample s;

    (void)context;
    for (int i = 0; i < 4; i++) {
        if (xQueueReceive(samples, &s, portMAX_DELAY) == pdPASS) {
            say_number("time", s.time);
            say_number("  tenths", (uint32_t)s.tenths);
        }
    }
    stop();
}

int main(void)
{
    samples = xQueueCreate(8, sizeof(struct sample));

    if (samples == NULL || xTaskCreate(run_sensor, "sensor", 128, NULL, 2, NULL) != pdPASS
        || xTaskCreate(run_display, "display", 128, NULL, 1, NULL) != pdPASS) {
        say("not enough memory\n");
        return 1;
    }
    vTaskStartScheduler();
    return 1;
}
