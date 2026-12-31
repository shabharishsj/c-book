#include "post-rtos.h"
#include "queue.h"

static QueueHandle_t queues[BOXES];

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
    return xQueueSend(queues[box], m, 0) == pdPASS;
}

void post_send_from_handler(enum box box, const struct message *m, BaseType_t *change)
{
    xQueueSendFromISR(queues[box], m, change);  /* full: the character is lost */
}

bool post_receive(enum box box, struct message *m, uint32_t wait_ms)
{
    return xQueueReceive(queues[box], m, pdMS_TO_TICKS(wait_ms)) == pdPASS;
}
