#include <string.h>

#include "FreeRTOS.h"
#include "say.h"
#include "task.h"

enum { VALUES = 50 };

static uint32_t *history;                       /* the last temperatures, on the heap */

/* BROKEN - do not copy: 600 bytes on a stack that has 512. */
static void run_logger(void *context)
{
    char line[600];

    (void)context;
    memset(line, '#', sizeof line);
    line[10] = '\n';
    line[11] = '\0';
    say(line);
    vTaskDelay(portMAX_DELAY);
}

static void run_control(void *context)
{
    (void)context;
    say_number("newest value", history[VALUES - 1]);
    vTaskDelay(10);
    say_number("newest value", history[VALUES - 1]);
    stop();
}

int main(void)
{
    history = pvPortMalloc(VALUES * sizeof *history);
    if (history == NULL || xTaskCreate(run_logger, "logger", 128, NULL, 1, NULL) != pdPASS
        || xTaskCreate(run_control, "control", 128, NULL, 2, NULL) != pdPASS) {
        say("not enough memory\n");
        return 1;
    }
    for (int i = 0; i < VALUES; i++) {
        history[i] = 215;
    }
    vTaskStartScheduler();
    return 1;
}
