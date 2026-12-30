#ifndef LOG_H
#define LOG_H

#include <stdbool.h>

#define LIMIT (20 + 1)          /* degrees */

struct log {
    int count;
    int above;                  /* more than LIMIT degrees */
    int highest;                /* tenths of a degree */
};

extern int lines_skipped;       /* lines without a number */

/* false if the file cannot be opened. See errno. */
bool log_read(const char *name, struct log *log);

#endif
