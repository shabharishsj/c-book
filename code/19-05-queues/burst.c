#include "FreeRTOS.h"
#include "queue.h"
#include "say.h"
#include "task.h"

static QueueHandle_t numbers;

static void run_fast(void *context)
{
    (void)context;
    for (uint32_t i = 1; i <= 6; i++) {
        if (xQueueSend(numbers, &i, pdMS_TO_TICKS(25)) == pdPASS) {
            say_number("sent", i);
        } else {
            say_number("LOST", i);
        }
    }
    vTaskDelay(pdMS_TO_TICKS(500));
    stop();
}

static void run_slow(void *context)
{
    uint32_t n = 0;

    (void)context;
    for (;;) {
        vTaskDelay(pdMS_TO_TICKS(40));          /* works for a long time */
        while (xQueueReceive(numbers, &n, 0) == pdPASS) {
            say_number("    received", n);
            vTaskDelay(pdMS_TO_TICKS(40));
        }
    }
}

int main(void)
{
    numbers = xQueueCreate(3, sizeof(uint32_t));
    if (numbers == NULL || xTaskCreate(run_fast, "fast", 128, NULL, 2, NULL) != pdPASS
        || xTaskCreate(run_slow, "slow", 128, NULL, 1, NULL) != pdPASS) {
        say("not enough memory\n");
        return 1;
    }
    vTaskStartScheduler();
    return 1;
}
