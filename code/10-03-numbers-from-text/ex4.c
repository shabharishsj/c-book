#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int usage(void)
{
    fprintf(stderr, "Usage: ex4 NUMBER(C or F), for example 21.5C\n");
    return 2;
}

int main(int argc, char *argv[])
{
    if (argc != 2) {
        return usage();
    }

    char *end = NULL;
    double value = strtod(argv[1], &end);

    if (end == argv[1] || !(value >= -1000.0 && value <= 1000.0)) {
        return usage();
    }
    end += strspn(end, " ");

    int unit = toupper((unsigned char)*end);

    if ((unit != 'C' && unit != 'F') || end[1] != '\0') {
        return usage();
    }
    if (unit == 'C') {
        printf("%.1f C = %.1f F\n", value, value * 9.0 / 5.0 + 32.0);
    } else {
        printf("%.1f F = %.1f C\n", value, (value - 32.0) * 5.0 / 9.0);
    }
    return 0;
}
