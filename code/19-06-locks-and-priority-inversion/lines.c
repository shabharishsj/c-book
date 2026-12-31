#include "FreeRTOS.h"
#include "say.h"
#include "semphr.h"
#include "task.h"

static SemaphoreHandle_t port;                  /* whoever has it may print */

static void say_line(const char *text)
{
    if (USE_LOCK) {
        xSemaphoreTake(port, portMAX_DELAY);
    }
    for (const char *p = text; *p != '\0'; p++) {
        const char one[2] = {*p, '\0'};

        say(one);
        if (*p == ' ') {
            vTaskDelay(1);                      /* a slow port */
        }
    }
    if (USE_LOCK) {
        xSemaphoreGive(port);
    }
}

static void run_talker(void *context)
{
    say_line(context);
    vTaskDelay(portMAX_DELAY);                  /* sleeps forever */
}

static void run_end(void *context)
{
    (void)context;
    vTaskDelay(pdMS_TO_TICKS(100));             /* by then, both are finished */
    stop();
}

int main(void)
{
    static char first[] = "the door is open\n";
    static char second[] = "21 degrees outside\n";

    port = xSemaphoreCreateMutex();
    if (port == NULL || xTaskCreate(run_talker, "first", 128, first, 1, NULL) != pdPASS
        || xTaskCreate(run_talker, "second", 128, second, 1, NULL) != pdPASS
        || xTaskCreate(run_end, "end", 128, NULL, 1, NULL) != pdPASS) {
        say("not enough memory\n");
        return 1;
    }
    vTaskStartScheduler();
    return 1;
}
