#include "error.h"

#include <stdarg.h>
#include <stdio.h>
#include <string.h>

enum status error_set(struct error *e, enum status status, const char *format, ...)
{
    va_list args;

    e->status = status;
    va_start(args, format);
    vsnprintf(e->text, sizeof e->text, format, args);
    va_end(args);
    return status;
}

enum status error_add(struct error *e, const char *format, ...)
{
    char old[sizeof e->text];
    va_list args;

    memcpy(old, e->text, sizeof old);
    va_start(args, format);
    vsnprintf(e->text, sizeof e->text, format, args);
    va_end(args);

    size_t used = strlen(e->text);
    size_t space = sizeof e->text - used;       /* at least 1, for the '\0' */

    if ((size_t)snprintf(e->text + used, space, ": %s", old) >= space) {
        /* too long: the end is cut off. The beginning is still useful. */
    }
    return e->status;
}
