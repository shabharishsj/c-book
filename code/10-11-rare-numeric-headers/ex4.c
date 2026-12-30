#include <complex.h>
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

static void print_solution(double complex x)
{
    printf("x = %.4f %+.4fi\n", creal(x) + 0.0, cimag(x) + 0.0);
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

    double complex root = csqrt(b * b - 4.0 * a * c);

    print_solution((-b + root) / (2.0 * a));
    print_solution((-b - root) / (2.0 * a));
    return 0;
}
