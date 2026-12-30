#include "log.h"

#include <assert.h>
#include <stdarg.h>
#include <string.h>

static enum log_level current = LOG_INFO;
static FILE *output = NULL;             /* NULL: stderr */

void log_set_level(enum log_level level)
{
    assert(level < LOG_LEVELS);
    current = level;
}

void log_set_output(FILE *out)
{
    output = out;
}

void log_write(enum log_level level, const char *file, int line,
               const char *format, ...)
{
    static const char *const names[] = {"ERROR", "WARN ", "INFO ", "DEBUG"};
    _Static_assert(sizeof names / sizeof names[0] == LOG_LEVELS,
                   "each level needs a name");

    if (level > current) {
        return;
    }

    FILE *out = output == NULL ? stderr : output;
    const char *slash = strrchr(file, '/');
    va_list args;

    fprintf(out, "%s %s:%d: ", names[level], slash == NULL ? file : slash + 1, line);
    va_start(args, format);
    vfprintf(out, format, args);
    va_end(args);
    fputc('\n', out);
    fflush(out);
}
