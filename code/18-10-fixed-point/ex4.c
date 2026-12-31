#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

int main(int argc, char *argv[])
{
    char *end = NULL;
    long bits = argc == 2 ? strtol(argv[1], &end, 10) : -1;
    char line[100];
    int number = 0;
    double worst = 0;
    int saturated = 0;

    if (argc != 2 || end == argv[1] || *end != '\0' || bits < 0 || bits > 15) {
        fprintf(stderr, "Usage: ex4 BITS\n");
        return 2;
    }

    const double scale = 1 << bits;

    while (fgets(line, sizeof line, stdin) != NULL) {
        char word[16] = "";
        char rest[2] = "";
        double value = 0;

        number++;
        if (sscanf(line, "%15s %1s", word, rest) != 1 || (value = strtod(word, &end), end == word)
            || *end != '\0' || !(value >= -1e6 && value <= 1e6)) {
            fprintf(stderr, "line %d: wrong\n", number);
            return 2;
        }

        /* lround returns a long, and it has at least 32 bits */
        long wanted = lround(value * scale > 1e9 ? 1e9 : value * scale < -1e9 ? -1e9
                                                                              : value * scale);
        long raw = wanted > INT16_MAX ? INT16_MAX : wanted < INT16_MIN ? INT16_MIN : wanted;
        double error = fabs((double)raw / scale - value);

        printf("%s: raw %ld, %.4f, error %.4f%s\n", word, raw, (double)raw / scale, error,
               raw != wanted ? " SATURATED" : "");
        worst = fmax(worst, error);
        saturated += raw != wanted;
    }
    printf("largest error %.4f\n", worst);
    return saturated > 0;
}
