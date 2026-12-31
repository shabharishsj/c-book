#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { MOST = 100000, STOP = 9 };

int main(int argc, char *argv[])
{
    static char wire[MOST + 2];
    char *end = NULL;
    long samples = argc == 2 ? strtol(argv[1], &end, 10) : 0;
    int frames = 0;
    int errors = 0;

    if (argc != 2 || end == argv[1] || *end != '\0' || samples < 3 || samples > 1000) {
        fprintf(stderr, "Usage: ex4 SAMPLES\n");
        return 2;
    }
    if (fgets(wire, sizeof wire, stdin) != NULL) {
        wire[strcspn(wire, "\n")] = '\0';
    }

    long length = (long)strspn(wire, "01");

    if (wire[length] != '\0') {
        fprintf(stderr, "wrong\n");
        return 2;
    }

    long place = 0;
    char before = '1';

    while (place < length) {
        if (!(before == '1' && wire[place] == '0')) {
            before = wire[place];
            place++;
            continue;
        }

        long middle = place + samples / 2;
        long stop = middle + STOP * samples;
        unsigned int c = 0;

        if (stop >= length) {
            break;                              /* not complete */
        }
        if (wire[middle] != '0') {
            before = '0';                       /* only a disturbance */
            place++;
            continue;
        }
        for (int i = 0; i < 8; i++) {
            c |= (unsigned)(wire[middle + (i + 1) * samples] - '0') << i;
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
        before = wire[stop];
        place = stop + 1;
    }
    printf("\nframes %d, errors %d\n", frames, errors);
    return 0;
}
