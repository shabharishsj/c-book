#ifndef TALK_H
#define TALK_H

#include <stdbool.h>
#include "board.h"
#include "device.h"

/* The command line. The only part that prints. */

enum { TALK_LINE = 40 };

struct talk {
    char line[TALK_LINE + 1];
    int length;
    bool too_long;
};

/* saved: the settings that were found, or NULL. */
void talk_start(struct talk *t, struct board_past past, const struct settings *saved,
                bool safe_mode);

/* Waits for a message and works on it. false: nothing has come in this time. */
bool talk_round(struct talk *t, uint32_t wait_ms);

#endif
