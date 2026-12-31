#include <stdio.h>
#include <stdlib.h>

/* A whole number from 1 to 1000, or 0. */
static int parse(const char *text)
{
    char *end = NULL;
    long n = strtol(text, &end, 10);

    return end != text && *end == '\0' && n >= 1 && n <= 1000 ? (int)n : 0;
}

int main(int argc, char *argv[])
{
    int crystal = argc == 3 ? parse(argv[1]) : 0;
    int target = argc == 3 ? parse(argv[2]) : 0;
    int found = 0;

    if (crystal == 0 || target == 0) {
        fprintf(stderr, "Usage: ex4 CRYSTAL TARGET\n");
        return 2;
    }
    for (int divider = 1; divider <= 2; divider++) {
        for (int factor = 2; factor <= 16; factor++) {
            if (crystal * factor == target * divider) {
                printf("%d / %d * %d = %d\n", crystal, divider, factor, target);
                found++;
            }
        }
    }
    if (found == 0) {
        printf("not possible\n");
        return 1;
    }
    return 0;
}
