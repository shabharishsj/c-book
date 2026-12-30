#include <math.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

static const double limit = 1e6;

static bool parse_double(const char *text, double *result)
{
    char *end = NULL;
    double x = strtod(text, &end);

    if (end == text || *end != '\0' || !(x >= -limit && x <= limit)) {
        return false;
    }
    *result = x;
    return true;
}

int main(int argc, char *argv[])
{
    double a = 0.0;
    double b = 0.0;
    double c = 0.0;

    if (argc != 4 || !parse_double(argv[1], &a) || !parse_double(argv[2], &b)
        || !parse_double(argv[3], &c) || a == 0.0) {
        fprintf(stderr, "Usage: ex4 A B C (A must not be 0)\n");
        return 2;
    }

    double d = b * b - 4.0 * a * c;

    if (d < 0.0) {
        printf("no solution\n");
    } else if (d == 0.0) {
        printf("x = %.4f\n", -b / (2.0 * a));
    } else {
        printf("x = %.4f\n", (-b + sqrt(d)) / (2.0 * a));
        printf("x = %.4f\n", (-b - sqrt(d)) / (2.0 * a));
    }
    return 0;
}
