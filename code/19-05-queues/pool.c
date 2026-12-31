#include <string.h>

#include "FreeRTOS.h"
#include "queue.h"
#include "say.h"
#include "task.h"

enum { BLOCKS = 3, SIZE = 200 };

static char blocks[BLOCKS][SIZE];
static QueueHandle_t empty;                     /* addresses of blocks that nobody uses */
static QueueHandle_t full;                      /* addresses of blocks with a text */

static void run_sender(void *context)
{
    (void)context;
    for (char c = 'A'; c <= 'E'; c++) {
        char *block = NULL;

        xQueueReceive(empty, &block, portMAX_DELAY);    /* now it is ours */
        memset(block, c, 5);
        block[5] = '\n';
        block[6] = '\0';
        xQueueSend(full, &block, portMAX_DELAY);        /* now no longer */
    }
    vTaskDelay(portMAX_DELAY);
}

static void run_receiver(void *context)
{
    char *block = NULL;

    (void)context;
    while (xQueueReceive(full, &block, pdMS_TO_TICKS(10)) == pdPASS) {
        say(block);
        xQueueSend(empty, &block, portMAX_DELAY);       /* give it back */
    }
    stop();
}

int main(void)
{
    empty = xQueueCreate(BLOCKS, sizeof(char *));
    full = xQueueCreate(BLOCKS, sizeof(char *));
    if (empty == NULL || full == NULL
        || xTaskCreate(run_sender, "sender", 128, NULL, 2, NULL) != pdPASS
        || xTaskCreate(run_receiver, "receiver", 128, NULL, 1, NULL) != pdPASS) {
        say("not enough memory\n");
        return 1;
    }
    for (int i = 0; i < BLOCKS; i++) {
        char *block = blocks[i];

        xQueueSend(empty, &block, 0);
    }
    vTaskStartScheduler();
    return 1;
}
