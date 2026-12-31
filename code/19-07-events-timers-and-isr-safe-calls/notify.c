#include "FreeRTOS.h"
#include "nvic.h"
#include "say.h"
#include "task.h"

enum { RECEIVER = 8 };

static TaskHandle_t reader;

void timer0(void);
void timer0(void)                               /* plays a byte that has arrived */
{
    BaseType_t change = pdFALSE;

    vTaskNotifyGiveFromISR(reader, &change);
    portYIELD_FROM_ISR(change);
}

static void run_reader(void *context)
{
    (void)context;
    for (;;) {
        /* Sleeps until the counter is not 0, sets it to 0, returns the old value. */
        uint32_t events = ulTaskNotifyTake(pdTRUE, portMAX_DELAY);

        say_number("reader: events", events);
        vTaskDelay(pdMS_TO_TICKS(20));          /* works for a while */
    }
}

static void run_hardware(void *context)
{
    (void)context;
    for (int i = 0; i < 6; i++) {
        nvic_trigger(RECEIVER);
        vTaskDelay(pdMS_TO_TICKS(8));
    }
    vTaskDelay(pdMS_TO_TICKS(50));
    stop();
}

int main(void)
{
    if (xTaskCreate(run_reader, "reader", 128, NULL, 3, &reader) != pdPASS
        || xTaskCreate(run_hardware, "hardware", 128, NULL, 1, NULL) != pdPASS) {
        say("not enough memory\n");
        return 1;
    }
    nvic_priority(RECEIVER, 128);
    nvic_enable(RECEIVER);
    vTaskStartScheduler();
    return 1;
}
