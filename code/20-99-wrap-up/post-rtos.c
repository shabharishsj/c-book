#include "post-rtos.h"
#include "queue.h"
#include "task.h"

static QueueHandle_t queues[BOXES];
static volatile unsigned int lost;          /* several tasks and a handler count here */

bool post_start(void)
{
    /* The command line gets the characters, too, so its box is the largest. */
    static const UBaseType_t places[BOXES] = {
        [BOX_CONTROL] = 8, [BOX_TALK] = 48, [BOX_SAVER] = 2
    };

    for (int i = 0; i < BOXES; i++) {
        queues[i] = xQueueCreate(places[i], sizeof(struct message));
        if (queues[i] == NULL) {
            return false;
        }
    }
    return true;
}

bool post_send(enum box box, const struct message *m)
{
    if (xQueueSend(queues[box], m, 0) == pdPASS) {
        return true;
    }
    taskENTER_CRITICAL();
    lost++;
    taskEXIT_CRITICAL();
    return false;
}

void post_send_from_handler(enum box box, const struct message *m, BaseType_t *change)
{
    if (xQueueSendFromISR(queues[box], m, change) != pdPASS) {
        UBaseType_t before = taskENTER_CRITICAL_FROM_ISR();

        lost++;
        taskEXIT_CRITICAL_FROM_ISR(before);
    }
}

unsigned int post_lost(void)
{
    return lost;
}

bool post_receive(enum box box, struct message *m, uint32_t wait_ms)
{
    return xQueueReceive(queues[box], m, pdMS_TO_TICKS(wait_ms)) == pdPASS;
}
