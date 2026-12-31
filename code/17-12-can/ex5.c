#include <math.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

enum { MOST = 200, LARGEST_ID = 0x7FF, LARGEST_TIME = 1000000000 };

struct message {
    double time;
    unsigned int id;
    int bytes;
    bool sent;
};

static int bits_of(int bytes)
{
    return 47 + 8 * bytes + (34 + 8 * bytes - 1) / 4;
}

/* Does a win against b? The input order decides if both are equal. */
static bool wins(const struct message *a, const struct message *b)
{
    return a->id != b->id ? a->id < b->id : a->time < b->time;
}

/* The winner of the arbitration at this time, or NULL. */
static struct message *choose(struct message *all, int count, double now)
{
    struct message *best = NULL;

    for (int i = 0; i < count; i++) {
        if (!all[i].sent && all[i].time <= now && (best == NULL || wins(&all[i], best))) {
            best = &all[i];
        }
    }
    return best;
}

static double next_time(const struct message *all, int count)
{
    double earliest = INFINITY;

    for (int i = 0; i < count; i++) {
        if (!all[i].sent) {
            earliest = fmin(earliest, all[i].time);
        }
    }
    return earliest;
}

int main(int argc, char *argv[])
{
    static struct message all[MOST];
    char line[100];
    char *end = NULL;
    long speed = argc == 2 ? strtol(argv[1], &end, 10) : 0;
    int count = 0;
    double now = 0;
    double longest = -1;
    unsigned int longest_id = 0;

    if (argc != 2 || end == argv[1] || *end != '\0' || speed < 10000 || speed > 1000000) {
        fprintf(stderr, "Usage: ex5 SPEED\n");
        return 2;
    }
    while (fgets(line, sizeof line, stdin) != NULL) {
        long time = 0;
        unsigned int id = 0;
        int bytes = 0;
        char rest[2] = "";

        if (count == MOST || sscanf(line, "%ld %x %d %1s", &time, &id, &bytes, rest) != 3
            || time < 0 || time > LARGEST_TIME || id > LARGEST_ID || bytes < 0 || bytes > 8) {
            fprintf(stderr, "line %d: wrong\n", count + 1);
            return 2;
        }
        all[count] = (struct message){.time = (double)time, .id = id, .bytes = bytes};
        count++;
    }
    if (count == 0) {
        printf("nothing to do\n");
        return 0;
    }
    for (int i = 0; i < count; i++) {
        struct message *m = choose(all, count, now);

        if (m == NULL) {
            now = next_time(all, count);
            m = choose(all, count, now);
        }

        double begin = now;
        double waited = begin - m->time;

        now += bits_of(m->bytes) * 1e6 / (double)speed;
        m->sent = true;
        printf("%03X: %.0f to %.0f, waited %.0f\n", m->id, begin, now, waited);
        if (waited > longest) {
            longest = waited;
            longest_id = m->id;
        }
    }
    printf("longest wait: %03X with %.0f\n", longest_id, longest);
    return 0;
}
