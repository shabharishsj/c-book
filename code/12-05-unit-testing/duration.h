#ifndef DURATION_H
#define DURATION_H

#include <stdbool.h>

/* Reads "H:MM" or "M", as in "1:30" or "90". At most 24 hours in total.
   false if the text is anything else. Then, *minutes stays as it is. */
bool duration_parse(const char *text, int *minutes);

#endif
