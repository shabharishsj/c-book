#include <errno.h>
#include <math.h>
#include <stdio.h>

static void show(const char *what, double result)
{
    int error = errno;

    printf("%-12s %s, errno: %s\n", what,
           isnan(result) ? "NaN      " : isinf(result) ? "infinite " : "a number ",
           error == EDOM ? "EDOM" : error == ERANGE ? "ERANGE" : "-");
    errno = 0;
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
