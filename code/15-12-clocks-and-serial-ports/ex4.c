#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include "ns.h"

static long parse(const char *text, long smallest, long largest)
{
    char *end = NULL;
    long n = strtol(text, &end, 10);

    return end != text && *end == '\0' && n >= smallest && n <= largest ? n : -1;
}

int main(int argc, char *argv[])
{
    long bpm = argc == 3 ? parse(argv[1], 30, 6000) : -1;
    long beats = argc == 3 ? parse(argv[2], 1, 1000) : -1;

    if (bpm == -1 || beats == -1) {
        fprintf(stderr, "Usage: ex4 BPM BEATS\n");
        return 2;
    }

    int64_t start = now_ns(CLOCK_MONOTONIC);

    for (long i = 0; i < beats; i++) {
        /* always calculated from the start: no rounding error adds up */
        struct timespec until = to_timespec(start + i * 60 * NS_PER_S / bpm);

        clock_nanosleep(CLOCK_MONOTONIC, TIMER_ABSTIME, &until, NULL);
        printf("%s\n", i % 4 == 0 ? "TOCK" : "tick");
        fflush(stdout);
    }

    double seconds = (double)(now_ns(CLOCK_MONOTONIC) - start) / NS_PER_S;

    printf("%ld beats in %.1f s\n", beats, seconds);
    return 0;
}
