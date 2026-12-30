#ifndef COMMAND_H
#define COMMAND_H

#include <stddef.h>

/* Reads "set NAME=NUMBER". Hands back the number, 0 to 99999, or -1 if
   the text is anything else. It need not end with an end mark. */
int command_parse(const char *text, size_t length);

#endif
