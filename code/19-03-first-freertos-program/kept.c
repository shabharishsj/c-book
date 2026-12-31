#include "FreeRTOS.h"
#include "say.h"
#include "task.h"

static void run_counter(void *context)
{
    const uint32_t *number = context;

    say_number("my number is", *number);
    vTaskDelay(pdMS_TO_TICKS(10));
    stop();
}

/* number is static, so it lives as long as the program. */
static void create(void)
{
    static uint32_t number = 7;

    if (xTaskCreate(run_counter, "counter", 128, &number, 1, NULL) != pdPASS) {
        say("not enough memory\n");
    }
}

int main(void)
{
    create();
    vTaskStartScheduler();
    return 1;
}
