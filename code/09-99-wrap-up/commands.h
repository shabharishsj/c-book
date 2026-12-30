#ifndef COMMANDS_H
#define COMMANDS_H

#include "device.h"

/* Reads commands from stdin until "quit" or the end of the input.
   Changed settings are stored in the file with this name at once. */
void commands_run(struct thermostat *t, const char *file_name);

#endif
