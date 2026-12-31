#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

enum { MODES = 10, NAME = 16 };

struct mode {
    char name[NAME];
    long ua;
    long wake_us;
};

int main(int argc, char *argv[])
{
    struct mode modes[MODES];
    char *end = NULL;
    long run = argc == 2 ? strtol(argv[1], &end, 10) : 0;
    char line[100];
    int count = 0;
    int number = 0;
    bool pauses = false;

    if (argc != 2 || end == argv[1] || *end != '\0' || run < 1 || run > 1000000) {
        fprintf(stderr, "Usage: ex5 RUN_UA\n");
        return 2;
    }
    while (fgets(line, sizeof line, stdin) != NULL) {
        struct mode m = {0};
        char rest[2] = "";
        long us = 0;

        number++;
        if (sscanf(line, "mode %15s %ld %ld %1s", m.name, &m.ua, &m.wake_us, rest) == 3
            && !pauses && count < MODES && m.ua >= 0 && m.ua <= 1000000 && m.wake_us >= 0
            && m.wake_us <= 1000000) {
            modes[count] = m;
            count++;
            continue;
        }
        if (sscanf(line, "pause %ld %1s", &us, rest) != 1 || us < 1 || us > 1000000000) {
            fprintf(stderr, "line %d: wrong\n", number);
            return 2;
        }
        pauses = true;

        const char *best = "run";
        double running = (double)us * (double)run;
        double least = running;

        for (int i = 0; i < count; i++) {
            double charge = (double)(us - modes[i].wake_us) * (double)modes[i].ua
                            + (double)modes[i].wake_us * (double)run;

            if (modes[i].wake_us <= us && charge < least) {
                least = charge;
                best = modes[i].name;
            }
        }
        printf("pause %ld: %s, %.0f%% of running\n", us, best, least / running * 100);
    }
    return 0;
}
