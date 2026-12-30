#include <errno.h>
#include <math.h>
#include <stdio.h>

static void show(const char *what, double result)
{
    const char *kind = "a number";
    const char *error = "-";

    if (errno == EDOM) {
        error = "EDOM";
    } else if (errno == ERANGE) {
        error = "ERANGE";
    }
    if (isnan(result)) {
        kind = "NaN";
    } else if (isinf(result)) {
        kind = "infinite";
    }
    printf("%-10s %-9s errno: %s\n", what, kind, error);
    errno = 0;                          /* ready for the next call */
}

int main(void)
{
    errno = 0;
    show("sqrt(4)", sqrt(4.0));
    show("sqrt(-1)", sqrt(-1.0));
    show("acos(2)", acos(2.0));
    show("log(0)", log(0.0));
    show("exp(1000)", exp(1000.0));
    return 0;
}
