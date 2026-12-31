#include <math.h>
#include <stdio.h>
#include <stdlib.h>

int main(int argc, char *argv[])
{
    char *end = NULL;
    char *end2 = NULL;
    long bits = argc == 3 ? strtol(argv[1], &end, 10) : 0;
    double reference = argc == 3 ? strtod(argv[2], &end2) : 0;
    char line[100];
    int number = 0;
    double worst = 0;

    if (argc != 3 || end == argv[1] || *end != '\0' || bits < 1 || bits > 16
        || end2 == argv[2] || *end2 != '\0' || !(reference >= 1 && reference <= 100000)) {
        fprintf(stderr, "Usage: ex5 BITS REFERENCE\n");
        return 2;
    }
    while (fgets(line, sizeof line, stdin) != NULL) {
        double voltage = 0;
        char rest[2] = "";
        unsigned int result = 0;
        double steps = (double)(1u << bits);

        number++;
        if (sscanf(line, "%lf %1s", &voltage, rest) != 1
            || !(voltage >= 0 && voltage <= 1000000)) {
            fprintf(stderr, "line %d: wrong\n", number);
            return 2;
        }
        printf("%.1f mV: ", voltage);
        for (long bit = bits - 1; bit >= 0; bit--) {
            unsigned int trial = result | 1u << bit;

            if (voltage >= trial * reference / steps) {
                result = trial;
                putchar('1');
            } else {
                putchar('0');
            }
        }

        double error = voltage - result * reference / steps;

        printf(" = %u, error %.2f mV", result, error);
        if (voltage >= reference) {
            printf(" (too large)");
        } else if (error > worst) {
            worst = error;
        }
        printf("\n");
    }
    printf("worst error %.2f mV\n", worst);
    return 0;
}
