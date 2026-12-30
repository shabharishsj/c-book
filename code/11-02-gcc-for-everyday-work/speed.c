#include <stdio.h>
#include <stdlib.h>
#include <time.h>

enum { SIZE = 4096 };

int main(int argc, char *argv[])
{
    static unsigned list[SIZE];
    long rounds = argc == 2 ? strtol(argv[1], NULL, 10) : 1000;
    unsigned long total = 0;

    for (unsigned i = 0; i < SIZE; i++) {
        list[i] = i % 100;
    }

    clock_t start = clock();

    for (long r = 0; r < rounds; r++) {
        for (int i = 0; i < SIZE; i++) {
            total += list[i];
        }
        list[r % SIZE]++;
    }

    double seconds = (double)(clock() - start) / CLOCKS_PER_SEC;

    printf("total %lu, %.2f seconds\n", total, seconds);
    return 0;
}
