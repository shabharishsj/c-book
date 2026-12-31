#include "FreeRTOS.h"
#include "say.h"
#include "task.h"
#include "timers.h"

static TimerHandle_t light;                     /* once: switches the light off */
static TimerHandle_t blink;                     /* again and again */

static void light_off(TimerHandle_t timer)
{
    (void)timer;
    say_number("light off at", xTaskGetTickCount());
}

static void toggle(TimerHandle_t timer)
{
    (void)timer;
    say_number("    LED at", xTaskGetTickCount());
}

static void key(void)
{
    say_number("key at", xTaskGetTickCount());
    xTimerReset(light, 0);                      /* begins again from now on */
}

static void run_user(void *context)
{
    (void)context;
    xTimerStart(blink, 0);
    key();
    vTaskDelay(pdMS_TO_TICKS(200));
    key();
    vTaskDelay(pdMS_TO_TICKS(100));
    key();
    vTaskDelay(pdMS_TO_TICKS(900));
    stop();
}

int main(void)
{
    light = xTimerCreate("light", pdMS_TO_TICKS(300), pdFALSE, NULL, light_off);
    blink = xTimerCreate("blink", pdMS_TO_TICKS(250), pdTRUE, NULL, toggle);
    if (light == NULL || blink == NULL
        || xTaskCreate(run_user, "user", 128, NULL, 1, NULL) != pdPASS) {
        say("not enough memory\n");
        return 1;
    }
    vTaskStartScheduler();
    return 1;
}
