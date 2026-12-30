#ifndef JOURNAL_H
#define JOURNAL_H

#include <stdbool.h>
#include <stdio.h>
#include <time.h>

/* One line of the journal. */
struct reading {
    time_t when;
    int room;                   /* tenths of a degree */
    int minutes_on;             /* heating, since the reading before */
};

/* Start with {0}. */
struct journal {
    struct reading *list;
    size_t count;
    size_t capacity;
    int skipped;                /* lines that were not usable */
};

/* false if it did not work. See errno. */
bool journal_append(const char *name, const struct reading *r);
bool journal_read(FILE *in, struct journal *j);

/* A file that does not exist yet is an empty journal. */
bool journal_load(const char *name, struct journal *j);

void journal_free(struct journal *j);

#endif
