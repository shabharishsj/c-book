#ifndef COMMANDS_H
#define COMMANDS_H

#include <stdbool.h>
#include <time.h>
#include "device.h"
#include "recorder.h"

/* What every command gets. The last four members begin with 0. */
struct session {
    struct thermostat *thermostat;
    const char *settings_file;
    const char *journal_file;
    time_t start;                       /* when the simulated clock began */
    int minutes_written;                /* minutes of heating in the journal */
    bool journal_failed;                /* the user already knows */
    struct recorder recorder;
    bool quiet;                         /* nothing on the screen */
};

void commands_print_time(const struct session *s);

/* Deals with everything that the control has reported: screen, journal, log,
   recorder. */
void commands_handle_events(struct session *s);

/* Reads commands from stdin until "quit" or the end of the input. */
void commands_run(struct session *s);

#endif
