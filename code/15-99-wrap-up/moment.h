#ifndef MOMENT_H
#define MOMENT_H

#include <stdbool.h>
#include <stddef.h>
#include <time.h>

/* Reads "2027-01-15 06:00" as local time. false if there is no such moment. */
bool moment_parse(const char *text, time_t *result);

/* Writes a moment as local time, with a format as for strftime. */
void moment_format(char *out, size_t size, const char *format, time_t when);

/* 0 to 23, local time. */
int moment_hour(time_t when);

#endif
