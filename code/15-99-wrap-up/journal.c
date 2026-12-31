#include <errno.h>
#include <stdlib.h>
#include <string.h>
#include "device.h"
#include "journal.h"

enum { LINE_SIZE = 80, FIRST_CAPACITY = 64, ROOM_MIN = -500, ROOM_MAX = 1000 };

static const long long last_moment = 253402300799;      /* end of the year 9999 */

/* Reads one number, and moves *text behind it. */
static bool next_number(const char **text, long long low, long long high,
                        long long *result)
{
    char *end = NULL;

    errno = 0;
    long long n = strtoll(*text, &end, 10);

    if (end == *text || errno == ERANGE || n < low || n > high) {
        return false;
    }
    *text = end;
    *result = n;
    return true;
}

static bool parse_reading(const char *line, struct reading *r)
{
    long long when = 0;
    long long room = 0;
    long long on = 0;

    if (!next_number(&line, 0, last_moment, &when)
        || !next_number(&line, ROOM_MIN, ROOM_MAX, &room)
        || !next_number(&line, 0, INTERVAL, &on)
        || line[strspn(line, " \r\n")] != '\0') {
        return false;
    }
    *r = (struct reading){.when = (time_t)when, .room = (int)room, .minutes_on = (int)on};
    return true;
}

static bool add(struct journal *j, const struct reading *r)
{
    if (j->count == j->capacity) {
        size_t capacity = j->capacity == 0 ? FIRST_CAPACITY : j->capacity * 2;
        struct reading *larger = realloc(j->list, capacity * sizeof *larger);

        if (larger == NULL) {
            return false;
        }
        j->list = larger;
        j->capacity = capacity;
    }
    j->list[j->count] = *r;
    j->count++;
    return true;
}

bool journal_append(const char *name, const struct reading *r)
{
    FILE *file = fopen(name, "a");

    if (file == NULL) {
        return false;
    }

    bool ok = fprintf(file, "%lld %d %d\n", (long long)r->when, r->room,
                      r->minutes_on) > 0;

    return fclose(file) == 0 && ok;
}

bool journal_read(FILE *in, struct journal *j)
{
    char line[LINE_SIZE] = "";

    while (fgets(line, sizeof line, in) != NULL) {
        struct reading r = {0};

        if (!parse_reading(line, &r)) {
            j->skipped++;
        } else if (!add(j, &r)) {
            return false;
        }
    }
    return !ferror(in);
}

bool journal_load(const char *name, struct journal *j)
{
    FILE *file = fopen(name, "r");

    if (file == NULL) {
        return errno == ENOENT;
    }

    bool ok = journal_read(file, j);
    int error = errno;

    fclose(file);
    errno = error;
    return ok;
}

void journal_free(struct journal *j)
{
    free(j->list);
    *j = (struct journal){0};
}
