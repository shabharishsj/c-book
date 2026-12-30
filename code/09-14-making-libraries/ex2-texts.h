#ifndef TEXTS_H
#define TEXTS_H

#include <stddef.h>

/* Removes spaces, tabs and line ends at both ends, in place. Returns text. */
char *texts_trim(char *text);

/* How many times does c appear in text? */
size_t texts_count(const char *text, char c);

#endif
