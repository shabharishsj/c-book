#include <math.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

enum { BEATS = 1000, STEP = 100 };

static bool parse(const char *text, long least, long most, long *n)
{
    char *end = NULL;

    *n = strtol(text, &end, 10);
    return end != text && *end == '\0' && *n >= least && *n <= most;
}

static void show(long from, long to, long duration, long t)
{
    double brightness = (double)from + (double)((to - from) * t) / (double)duration;

    printf("%ld ms: %.0f %%, compare %ld\n", t, brightness,
           lround(BEATS * pow(brightness / 100, 2.2)));
}

int main(int argc, char *argv[])
{
    long from = 0;
    long to = 0;
    long duration = 0;

    if (argc != 4 || !parse(argv[1], 0, 100, &from) || !parse(argv[2], 0, 100, &to)
        || !parse(argv[3], 1, 10000, &duration)) {
        fprintf(stderr, "Usage: ex4 FROM TO MILLISECONDS\n");
        return 2;
    }
    for (long t = 0; t < duration; t += STEP) {
        show(from, to, duration, t);
    }
    show(from, to, duration, duration);
    return 0;
}
