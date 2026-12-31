#include "garden.h"

#include "parts.h"

enum status garden_start(struct garden *g)
{
    enum status status = STATUS_OK;
    int *history = NULL;
    FILE *log = NULL;

    *g = (struct garden){0};

    history = part_memory(24);
    if (history == NULL) {
        return STATUS_NO_MEMORY;
    }
    log = part_log_open();
    if (log == NULL) {
        status = STATUS_NO_FILE;
        goto free_memory;
    }
    if (!part_pump_on()) {
        status = STATUS_HARDWARE;
        goto close_log;
    }

    g->history = history;               /* only now, everything is certain */
    g->log = log;
    return STATUS_OK;

close_log:
    part_log_close(log);
free_memory:
    part_free(history);
    return status;
}

void garden_stop(struct garden *g)
{
    part_pump_off();                    /* the last one first */
    part_log_close(g->log);
    part_free(g->history);
    *g = (struct garden){0};
}
