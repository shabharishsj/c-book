#include <string.h>

#include "FreeRTOS.h"
#include "say.h"
#include "task.h"

void rtos_failed(const char *file, int line)
{
    const char *slash = strrchr(file, '/');     /* only the name, without the folders */

    say("FreeRTOS complains: ");
    say(slash == NULL ? file : slash + 1);
    say_number(" line", (uint32_t)line);
    stop();
}

/* FreeRTOS calls this if the stack of a task was not large enough. */
void vApplicationStackOverflowHook(TaskHandle_t task, char *name);
void vApplicationStackOverflowHook(TaskHandle_t task, char *name)
{
    (void)task;
    say("stack too small: ");
    say(name);
    say("\n");
    stop();
}
