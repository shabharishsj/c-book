#include <stdbool.h>

#include "FreeRTOS.h"
#include "say.h"
#include "semphr.h"
#include "task.h"

#ifndef CREATE
#define CREATE xSemaphoreCreateBinary           /* BROKEN - do not copy */
#endif

static SemaphoreHandle_t bus;

/* Busy for about so many milliseconds of its own time. Measured in QEMU. */
static void work(uint32_t ms)
{
    for (volatile uint32_t i = 0; i < ms * 4600; i++) {
        /* busy */
    }
}

/* The weather station: not important. Uses the bus for 5 ms. */
static void run_low(void *context)
{
    (void)context;
    xSemaphoreTake(bus, portMAX_DELAY);
    say_number("low:    has the bus at", xTaskGetTickCount());
    work(5);
    say_number("low:    gives it back at", xTaskGetTickCount());
    xSemaphoreGive(bus);
    vTaskDelay(portMAX_DELAY);
}

/* The communication: works for a long time, and does not need the bus. */
static void run_middle(void *context)
{
    (void)context;
    vTaskDelay(pdMS_TO_TICKS(3));
    say_number("middle: begins at", xTaskGetTickCount());
    work(100);
    say_number("middle: ends at", xTaskGetTickCount());
    vTaskDelay(portMAX_DELAY);
}

/* The distribution of data: important. Needs the bus for a moment. */
static void run_high(void *context)
{
    (void)context;
    vTaskDelay(pdMS_TO_TICKS(2));
    say_number("high:   wants the bus at", xTaskGetTickCount());
    xSemaphoreTake(bus, portMAX_DELAY);
    say_number("high:   has it at", xTaskGetTickCount());
    xSemaphoreGive(bus);
    vTaskDelay(pdMS_TO_TICKS(200));
    stop();
}

int main(void)
{
    bus = CREATE();
    if (bus == NULL || xTaskCreate(run_low, "low", 128, NULL, 1, NULL) != pdPASS
        || xTaskCreate(run_middle, "middle", 128, NULL, 2, NULL) != pdPASS
        || xTaskCreate(run_high, "high", 128, NULL, 3, NULL) != pdPASS) {
        say("not enough memory\n");
        return 1;
    }
    xSemaphoreGive(bus);                        /* free. (A mutex already is.) */
    vTaskStartScheduler();
    return 1;
}
