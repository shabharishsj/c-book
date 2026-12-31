#include <math.h>
#include <stdio.h>
#include <stdlib.h>

enum { LARGEST = 65536 };

int main(int argc, char *argv[])
{
    char *end = NULL;
    double clock = argc == 2 ? strtod(argv[1], &end) : 0;
    char line[100];
    int number = 0;
    double worst = 0;

    if (argc != 2 || end == argv[1] || *end != '\0' || !(clock >= 1000 && clock <= 200e6)) {
        fprintf(stderr, "Usage: ex4 CLOCK\n");
        return 2;
    }
    while (fgets(line, sizeof line, stdin) != NULL) {
        char name[8] = "";
        char rest[2] = "";
        double hz = 0;

        number++;
        if (sscanf(line, "%7s %lf %1s", name, &hz, rest) != 2 || !(hz >= 1 && hz <= 100000)) {
            fprintf(stderr, "line %d: wrong\n", number);
            return 2;
        }

        double beats = clock / (2 * hz);
        double prescaler = ceil(beats / LARGEST);
        double count = round(beats / prescaler);

        if (count < 1) {
            printf("%s: impossible\n", name);
            continue;
        }

        double real = clock / prescaler / count / 2;
        double cent = 1200 * log2(real / hz);

        printf("%s: prescaler %.0f, reload %.0f, %.2f Hz, %.1f cent\n", name, prescaler,
               count - 1, real, cent);
        worst = fmax(worst, fabs(cent));
    }
    printf("worst %.1f cent\n", worst);
    return 0;
}
