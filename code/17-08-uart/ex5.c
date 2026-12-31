#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { MOST = 100000, STOP = 9, EDGES = 5 };

/* The place of the next falling edge from here on, or -1. */
static long next_edge(const char *wire, long place)
{
    for (; wire[place] != '\0'; place++) {
        if (wire[place] == '0' && (place == 0 || wire[place - 1] == '1')) {
            return place;
        }
    }
    return -1;
}

static void decode(const char *wire, double bit)
{
    long length = (long)strlen(wire);
    long edge = next_edge(wire, 0);
    int frames = 0;
    int errors = 0;

    while (edge != -1) {
        long stop = edge + (long)((STOP + 0.5) * bit);
        unsigned int c = 0;

        if (stop >= length) {
            break;
        }
        if (wire[edge + (long)(0.5 * bit)] != '0') {
            edge = next_edge(wire, edge + 1);
            continue;
        }
        for (int i = 0; i < 8; i++) {
            c |= (unsigned)(wire[edge + (long)((i + 1.5) * bit)] - '0') << i;
        }
        frames++;
        if (wire[stop] != '1') {
            errors++;
            printf("<?>");
        } else if (c >= 32 && c <= 126) {
            printf("%c", (int)c);
        } else {
            printf("<%02X>", c);
        }
        edge = next_edge(wire, stop + 1);
    }
    printf("\nframes %d, errors %d\n", frames, errors);
}

int main(int argc, char *argv[])
{
    static char wire[MOST + 2];
    char *end = NULL;
    long rate = argc == 2 ? strtol(argv[1], &end, 10) : 0;

    if (argc != 2 || end == argv[1] || *end != '\0' || rate < 1 || rate > 1000000000) {
        fprintf(stderr, "Usage: ex5 RATE\n");
        return 2;
    }
    if (fgets(wire, sizeof wire, stdin) != NULL) {
        wire[strcspn(wire, "\n")] = '\0';
    }
    if (wire[strspn(wire, "01")] != '\0') {
        fprintf(stderr, "wrong\n");
        return 2;
    }

    long first = next_edge(wire, 0);
    long last = first;

    for (int i = 1; i < EDGES && last != -1; i++) {
        last = next_edge(wire, last + 1);
    }
    if (last == -1) {
        fprintf(stderr, "no U found\n");
        return 1;
    }

    double bit = (double)(last - first) / 8;

    printf("bit: %.2f samples, about %.0f baud\n", bit, (double)rate / bit);
    decode(wire, bit);
    return 0;
}
