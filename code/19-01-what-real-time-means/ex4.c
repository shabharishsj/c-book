#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

enum { DISTANCE, SPEED, SENSOR, STOP, PERIOD, COUNT };

static bool parse(const char *text, long *value)
{
    char *end = NULL;

    *value = strtol(text, &end, 10);
    return end != text && *end == '\0' && *value >= 1 && *value <= 100000;
}

int main(int argc, char *argv[])
{
    long n[COUNT] = {0};
    bool ok = argc == COUNT + 1;

    for (int i = 0; ok && i < COUNT; i++) {
        ok = parse(argv[i + 1], &n[i]);
    }
    if (!ok) {
        fprintf(stderr, "Usage: ex4 DISTANCE SPEED SENSOR STOP PERIOD\n");
        return 2;
    }

    long hand = n[DISTANCE] * 1000 / n[SPEED];
    long program = hand - n[SENSOR] - n[STOP];
    long response = program - n[PERIOD];

    printf("hand %ld ms\n", hand);
    printf("program %ld ms\n", program);
    if (response < 1) {
        printf("too slow\n");
        return 1;
    }
    printf("response at most %ld ms\n", response);
    return 0;
}
