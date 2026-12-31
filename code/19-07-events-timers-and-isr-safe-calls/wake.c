#include "FreeRTOS.h"
#include "nvic.h"
#include "say.h"
#include "semphr.h"
#include "task.h"

enum { BUTTON = 8 };                            /* its interrupt number: timer 0 */

static SemaphoreHandle_t pressed;

/* The interrupt handler. We trigger it ourselves. */
void timer0(void);
void timer0(void)
{
    BaseType_t change = pdFALSE;

    say("  handler\n");
    xSemaphoreGiveFromISR(pressed, &change);
    if (USE_YIELD) {
        portYIELD_FROM_ISR(change);
    }
}

static void run_control(void *context)
{
    (void)context;
    for (;;) {
        xSemaphoreTake(pressed, portMAX_DELAY);
        say_number("    control: woken up at", xTaskGetTickCount());
    }
}

static void run_display(void *context)
{
    (void)context;
    vTaskDelay(10);
    say_number("display: draws at", xTaskGetTickCount());
    nvic_trigger(BUTTON);                       /* just now, somebody presses */
    say_number("display: continues at", xTaskGetTickCount());
    vTaskDelay(10);
    stop();
}

int main(void)
{
    pressed = xSemaphoreCreateBinary();
    if (pressed == NULL || xTaskCreate(run_control, "control", 128, NULL, 3, NULL) != pdPASS
        || xTaskCreate(run_display, "display", 128, NULL, 1, NULL) != pdPASS) {
        say("not enough memory\n");
        return 1;
    }
    nvic_priority(BUTTON, PRIORITY);
    nvic_enable(BUTTON);
    vTaskStartScheduler();
    return 1;
}
