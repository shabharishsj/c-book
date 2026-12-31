#ifndef ERROR_H
#define ERROR_H

#include "status.h"

struct error {
    enum status status;
    char text[160];
};

/* The error happens here: store the status and a new text. */
__attribute__((format(printf, 3, 4)))
enum status error_set(struct error *e, enum status status, const char *format, ...);

/* On the way up: put a text and ": " in front of the old one. */
__attribute__((format(printf, 2, 3)))
enum status error_add(struct error *e, const char *format, ...);

#endif
