#ifndef POST_RTOS_H
#define POST_RTOS_H

#include "FreeRTOS.h"
#include "post.h"

/* Creates the boxes. Before the scheduler and before the first interrupt.
   false: not enough memory. */
bool post_start(void);

/* For interrupt handlers. */
void post_send_from_handler(enum box box, const struct message *m, BaseType_t *change);

#endif
