#include <stdio.h>
#include <stdlib.h>

enum { LARGEST = 100000, VALUES = 12 };

/* A whole number from 1 to LARGEST, or 0. */
static long parse(const char *text)
{
    char *end = NULL;
    long n = strtol(text, &end, 10);

    return end != text && *end == '\0' && n >= 1 && n <= LARGEST ? n : 0;
}

/* The smallest value of the series that is not below this one. */
static long next_e12(long ohms)
{
    static const long series[VALUES] = {10, 12, 15, 18, 22, 27, 33, 39, 47, 56, 68, 82};

    for (long factor = 1; ; factor *= 10) {
        for (int i = 0; i < VALUES; i++) {
            if (series[i] * factor >= ohms) {
                return series[i] * factor;
            }
        }
    }
}

int main(int argc, char *argv[])
{
    long supply = argc == 4 ? parse(argv[1]) : 0;
    long led = argc == 4 ? parse(argv[2]) : 0;
    long current = argc == 4 ? parse(argv[3]) : 0;

    if (supply == 0 || led == 0 || current == 0) {
        fprintf(stderr, "Usage: ex4 SUPPLY LED CURRENT\n");
        return 2;
    }

    long rest = supply - led;                   /* mV at the resistor */

    if (rest <= 0) {
        printf("the LED stays dark\n");
        return 1;
    }

    long ohms = (rest + current - 1) / current;
    long usual = next_e12(ohms);

    printf("%ld ohms, take %ld: %ld uA\n", ohms, usual, rest * 1000 / usual);
    return 0;
}
