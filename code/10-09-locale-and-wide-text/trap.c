#include <locale.h>
#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    char *end = NULL;

    if (setlocale(LC_ALL, "") == NULL) {
        return 1;
    }
    printf("target = %.1f\n", 21.5);

    double x = strtod("21.5", &end);

    printf("read: %g, left over [%s]\n", x, end);
    return 0;
}
