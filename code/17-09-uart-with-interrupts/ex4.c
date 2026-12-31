#include <math.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

struct line_state {
    double byte_time;
    double free_at;                             /* when the wire is free again */
    double next;                                /* when the next byte is complete */
    long coming;
    long size;
    long in_ring;
    long most;
    long lost;
};

/* All bytes arrive that are complete up to this time. */
static void advance(struct line_state *s, double time)
{
    while (s->coming > 0 && s->next <= time + 1e-6) {
        if (s->in_ring == s->size) {
            s->lost++;
        } else {
            s->in_ring++;
        }
        if (s->in_ring > s->most) {
            s->most = s->in_ring;
        }
        s->coming--;
        s->next += s->byte_time;
    }
}

static bool parse(const char *text, long least, long most, long *n)
{
    char *end = NULL;

    *n = strtol(text, &end, 10);
    return end != text && *end == '\0' && *n >= least && *n <= most;
}

int main(int argc, char *argv[])
{
    struct line_state s = {0};
    long baud = 0;
    char line[100];
    long before = 0;
    int number = 0;

    if (argc != 3 || !parse(argv[1], 300, 10000000, &baud)
        || !parse(argv[2], 1, 65536, &s.size)) {
        fprintf(stderr, "Usage: ex4 BAUD SIZE\n");
        return 2;
    }
    s.byte_time = 1e7 / (double)baud;
    while (fgets(line, sizeof line, stdin) != NULL) {
        char word[8] = "";
        char rest[2] = "";
        long time = 0;
        long n = 0;
        int count = sscanf(line, "%ld %7s %ld %1s", &time, word, &n, rest);
        bool burst = count == 3 && strcmp(word, "burst") == 0 && n >= 1 && n <= 100000;
        bool take = count == 2 && strcmp(word, "read") == 0;

        number++;
        if ((!burst && !take) || time < before || time > 1000000000) {
            fprintf(stderr, "line %d: wrong\n", number);
            return 2;
        }
        before = time;
        advance(&s, (double)time);
        if (take) {
            printf("%ld: %ld bytes\n", time, s.in_ring);
            s.in_ring = 0;
        } else {
            if (s.coming == 0) {
                s.next = fmax((double)time, s.free_at) + s.byte_time;
            }
            s.coming += n;
            s.free_at = s.next + (double)(s.coming - 1) * s.byte_time;
        }
    }
    advance(&s, INFINITY);
    printf("most %ld, lost %ld\n", s.most, s.lost);
    return 0;
}
