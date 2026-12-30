#include <math.h>
#include <stdio.h>
#include <stdlib.h>

enum { PER_LINE = 8 };

int main(int argc, char *argv[])
{
    const double pi = 3.14159265358979323846;
    char *end = NULL;
    long n = argc == 2 ? strtol(argv[1], &end, 10) : 0;

    if (n < 4 || n > 256 || *end != '\0') {
        fprintf(stderr, "Usage: ex5 COUNT (4 to 256)\n");
        return 2;
    }
    printf("#include <stdint.h>\n\nconst uint8_t wave[%ld] = {\n", n);
    for (long i = 0; i < n; i++) {
        double angle = 2.0 * pi * (double)i / (double)n;
        long value = lround(128.0 + 127.0 * sin(angle));
        int last = i == n - 1;

        printf("%s%ld%s", i % PER_LINE == 0 ? "    " : " ", value,
               last ? "" : ",");
        if (last || i % PER_LINE == PER_LINE - 1) {
            printf("\n");
        }
    }
    printf("};\n");
    return 0;
}
