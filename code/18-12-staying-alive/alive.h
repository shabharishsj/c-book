#ifndef ALIVE_H
#define ALIVE_H

#include <stdbool.h>

/* The jobs that must show signs of life. */
enum alive_job { ALIVE_CONTROL, ALIVE_SENSOR, ALIVE_RADIO, ALIVE_JOBS };

/* The job calls this when it has really done something useful. */
void alive_report(enum alive_job job);

/* true if all have reported since the last time that it was true. */
bool alive_all(void);

/* For the message after a restart: one bit for each job that is missing. */
unsigned int alive_missing(void);

#endif
