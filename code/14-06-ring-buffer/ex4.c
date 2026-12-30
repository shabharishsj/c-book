#include <stdio.h>
#include <stdlib.h>

enum { LARGEST = 1024, PER_MS = 12 };

int main(int argc, char **argv)
{
    char *end = NULL;
    long size = argc == 2 ? strtol(argv[1], &end, 10) : 0;

    if (size < 1 || size > LARGEST || *end != '\0' || (size & (size - 1)) != 0) {
        printf("size?\n");
        return 2;
    }

    unsigned int in = 0;
    unsigned int out = 0;
    unsigned int most = 0;
    unsigned int lost = 0;
    int ms = 0;
    int arriving = 0;
    int more = scanf("%d", &arriving) == 1;

    while (more || in != out) {
        for (int i = 0; more && i < arriving; i++) {
            if (in - out == (unsigned int)size) {
                lost++;
            } else {
                in++;
            }
        }
        if (in - out > most) {
            most = in - out;
        }
        for (int i = 0; i < PER_MS && in != out; i++) {
            out++;
        }
        ms++;
        if (more) {
            more = scanf("%d", &arriving) == 1;
        }
    }
    printf("at most %u in the ring, %u lost, %d ms\n", most, lost, ms);
    return 0;
}
