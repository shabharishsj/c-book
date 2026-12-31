#include "FreeRTOS.h"
#include "say.h"
#include "semphr.h"
#include "task.h"

static SemaphoreHandle_t bus;
static SemaphoreHandle_t card;

/* BROKEN - do not copy: the two tasks take the locks in a different order. */
static void run_logger(void *context)
{
    (void)context;
    xSemaphoreTake(bus, portMAX_DELAY);
    say("logger: has the bus\n");
    vTaskDelay(1);
    xSemaphoreTake(card, portMAX_DELAY);
    say("logger: has both\n");
    vTaskDelay(portMAX_DELAY);
}

static void run_updater(void *context)
{
    (void)context;
    xSemaphoreTake(card, portMAX_DELAY);
    say("updater: has the card\n");
    vTaskDelay(1);
    xSemaphoreTake(bus, portMAX_DELAY);
    say("updater: has both\n");
    vTaskDelay(portMAX_DELAY);
}

static void run_watcher(void *context)
{
    (void)context;
    vTaskDelay(pdMS_TO_TICKS(1000));
    say("a second later: nothing\n");
    stop();
}

int main(void)
{
    bus = xSemaphoreCreateMutex();
    card = xSemaphoreCreateMutex();
    if (bus == NULL || card == NULL
        || xTaskCreate(run_logger, "logger", 128, NULL, 1, NULL) != pdPASS
        || xTaskCreate(run_updater, "updater", 128, NULL, 1, NULL) != pdPASS
        || xTaskCreate(run_watcher, "watcher", 128, NULL, 2, NULL) != pdPASS) {
        say("not enough memory\n");
        return 1;
    }
    vTaskStartScheduler();
    return 1;
}
