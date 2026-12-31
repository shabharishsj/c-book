#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

enum { MOST = 10000000, RESERVE = 25 };

int main(int argc, char *argv[])
{
    char *end = NULL;
    long ram = argc == 2 ? strtol(argv[1], &end, 10) : 0;
    char line[100];
    int number = 0;
    long long total = 0;
    bool ok = true;

    if (argc != 2 || end == argv[1] || *end != '\0' || ram < 1 || ram > MOST) {
        fprintf(stderr, "Usage: ex4 RAM\n");
        return 2;
    }
    while (fgets(line, sizeof line, stdin) != NULL) {
        char name[16] = "";
        char rest[2] = "";
        long size = 0;
        long used = 0;

        number++;
        if (sscanf(line, "static %15s %ld %1s", name, &size, rest) == 2 && size >= 0
            && size <= MOST) {
            total += size;
        } else if (sscanf(line, "stack %15s %ld %ld %1s", name, &size, &used, rest) == 3
                   && size >= 1 && size <= MOST && used >= 0 && used <= size) {
            long long percent = (long long)(size - used) * 100 / size;

            printf("stack %s: %lld%% never used%s\n", name, percent,
                   percent < RESERVE ? " TOO TIGHT" : "");
            ok = ok && percent >= RESERVE;
            total += size;
        } else {
            fprintf(stderr, "line %d: wrong\n", number);
            return 2;
        }
    }
    if (total <= ram) {
        printf("used %lld of %ld, %lld left\n", total, ram, ram - total);
    } else {
        printf("used %lld of %ld, %lld TOO MUCH\n", total, ram, total - ram);
        ok = false;
    }
    return ok ? 0 : 1;
}
