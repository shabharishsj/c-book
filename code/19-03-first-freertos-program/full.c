#include "FreeRTOS.h"
#include "say.h"
#include "task.h"

static void run_nothing(void *context)
{
    (void)context;
    for (;;) {
        vTaskDelay(1000);
    }
}

int main(void)
{
    uint32_t tasks = 0;

    while (xTaskCreate(run_nothing, "nothing", 256, NULL, 1, NULL) == pdPASS) {
        tasks++;
        say_number("free", xPortGetFreeHeapSize());
    }
    say_number("tasks created", tasks);
    return 0;
}
