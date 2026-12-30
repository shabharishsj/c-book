#ifndef COMMANDS_H
#define COMMANDS_H

#include <stdbool.h>
#include <time.h>
#include "device.h"
#include "recorder.h"

/* What every command gets. The last three members begin with 0. */
struct session {
    struct thermostat *thermostat;
    const char *settings_file;
    const char *journal_file;
    time_t start;                       /* when the simulated clock began */
    int minutes_written;                /* minutes of heating in the journal */
    bool journal_failed;                /* the user already knows */
    struct recorder recorder;
};

void commands_print_time(const struct session *s);

/* Reads commands from stdin until "quit" or the end of the input. */
void commands_run(struct session *s);

#endif
