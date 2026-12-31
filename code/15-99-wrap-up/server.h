#ifndef SERVER_H
#define SERVER_H

#include <stdbool.h>
#include <stdint.h>
#include "commands.h"

/* Offers the thermostat on this port of this computer, until SIGTERM or
   SIGINT comes. Every minute_ms milliseconds, a simulated minute passes.
   false with errno set if it could not begin. */
bool server_run(struct session *s, uint16_t port, int minute_ms);

#endif
