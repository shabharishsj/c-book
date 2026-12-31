#include "FreeRTOS.h"
#include "say.h"
#include "semphr.h"
#include "task.h"

enum { CARS = 4, PLACES = 2 };

static SemaphoreHandle_t free_places;
static SemaphoreHandle_t port;
static uint32_t finished;                       /* only while holding port */

static void report(uint32_t car, const char *what)
{
    xSemaphoreTake(port, portMAX_DELAY);
    say_number(what, car);
    xSemaphoreGive(port);
}

static void run_car(void *context)
{
    const uint32_t *number = context;

    xSemaphoreTake(free_places, portMAX_DELAY);         /* one place less */
    report(*number, "charging begins, car");
    vTaskDelay(pdMS_TO_TICKS(100 + 10 * *number));
    report(*number, "  charging ends, car");
    xSemaphoreGive(free_places);                        /* one place more */
    xSemaphoreTake(port, portMAX_DELAY);
    finished++;
    if (finished == CARS) {
        stop();
    }
    xSemaphoreGive(port);
    vTaskDelay(portMAX_DELAY);
}

int main(void)
{
    static const uint32_t numbers[CARS] = {1, 2, 3, 4};

    free_places = xSemaphoreCreateCounting(PLACES, PLACES);
    port = xSemaphoreCreateMutex();
    if (free_places == NULL || port == NULL) {
        return 1;
    }
    for (int i = 0; i < CARS; i++) {
        if (xTaskCreate(run_car, "car", 128, (void *)&numbers[i],
                        (UBaseType_t)(CARS - i), NULL) != pdPASS) {
            say("not enough memory\n");
            return 1;
        }
    }
    vTaskStartScheduler();
    return 1;
}
