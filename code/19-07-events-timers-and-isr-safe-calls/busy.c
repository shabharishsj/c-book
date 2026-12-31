#include "FreeRTOS.h"
#include "say.h"
#include "task.h"
#include "timers.h"

/* Busy for about so many milliseconds of its own time. Measured in QEMU. */
static void work(uint32_t ms)
{
    for (volatile uint32_t i = 0; i < ms * 4600; i++) {
        /* busy */
    }
}

static void beep(TimerHandle_t timer)
{
    (void)timer;
    say_number("beep at", xTaskGetTickCount());
}

/* BROKEN - do not copy: a long job in the function of a timer. */
static void save(TimerHandle_t timer)
{
    (void)timer;
    say_number("  saving begins at", xTaskGetTickCount());
    work(100);
    say("  saving ends\n");
}

static void run_end(void *context)
{
    (void)context;
    vTaskDelay(pdMS_TO_TICKS(290));
    stop();
}

int main(void)
{
    TimerHandle_t beeps = xTimerCreate("beep", pdMS_TO_TICKS(50), pdTRUE, NULL, beep);
    TimerHandle_t once = xTimerCreate("save", pdMS_TO_TICKS(120), pdFALSE, NULL, save);

    if (beeps == NULL || once == NULL || xTimerStart(beeps, 0) != pdPASS
        || xTimerStart(once, 0) != pdPASS
        || xTaskCreate(run_end, "end", 128, NULL, 1, NULL) != pdPASS) {
        say("not enough memory\n");
        return 1;
    }
    vTaskStartScheduler();
    return 1;
}
