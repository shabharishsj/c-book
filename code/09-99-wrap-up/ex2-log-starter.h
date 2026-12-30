#ifndef LOG_H
#define LOGH

#define LIMIT 20 + 1            /* degrees */

struct log {
    int count;
    int above;                  /* more than LIMIT degrees */
    int highest;                /* tenths of a degree */
};

int lines_skipped = 0;          /* lines without a number */

int log_read(const char *name, struct log *log);

#endif
