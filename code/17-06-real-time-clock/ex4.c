#include <math.h>
#include <stdio.h>
#include <stdlib.h>

enum { DAY = 86400, YEAR = 365, LEAST = -511, MOST = 512 };

int main(int argc, char *argv[])
{
    char *end = NULL;
    char *end2 = NULL;
    long days = argc == 3 ? strtol(argv[1], &end, 10) : 0;
    double deviation = argc == 3 ? strtod(argv[2], &end2) : 0;

    if (argc != 3 || end == argv[1] || *end != '\0' || days < 1 || days > 1000
        || end2 == argv[2] || *end2 != '\0' || !(fabs(deviation) <= 3600)) {
        fprintf(stderr, "Usage: ex4 DAYS DEVIATION\n");
        return 2;
    }

    double error = deviation / ((double)days * DAY);
    long steps = lround(-error * 1048576);
    long limited = steps < LEAST ? LEAST : steps > MOST ? MOST : steps;

    printf("error %.1f ppm\n", error * 1e6);
    printf("in one year %.0f s\n", error * DAY * YEAR);
    printf("correction %ld\n", limited);
    if (limited != steps) {
        printf("not enough\n");
    }
    return 0;
}
