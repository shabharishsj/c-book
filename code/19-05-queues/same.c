#include "FreeRTOS.h"
#include "queue.h"
#include "say.h"
#include "task.h"

static QueueHandle_t messages;

/* BROKEN - do not copy: sends the address of a buffer, and uses it again. */
static void run_sender(void *context)
{
    static char text[8];
    const char *address = text;

    (void)context;
    for (char c = 'A'; c <= 'C'; c++) {
        text[0] = c;
        text[1] = '\n';
        xQueueSend(messages, &address, 0);
    }
    vTaskDelay(portMAX_DELAY);
}

static void run_receiver(void *context)
{
    const char *address = NULL;

    (void)context;
    while (xQueueReceive(messages, &address, pdMS_TO_TICKS(10)) == pdPASS) {
        say(address);
    }
    stop();
}

int main(void)
{
    messages = xQueueCreate(4, sizeof(const char *));
    if (messages == NULL || xTaskCreate(run_sender, "sender", 128, NULL, 2, NULL) != pdPASS
        || xTaskCreate(run_receiver, "receiver", 128, NULL, 1, NULL) != pdPASS) {
        say("not enough memory\n");
        return 1;
    }
    vTaskStartScheduler();
    return 1;
}
